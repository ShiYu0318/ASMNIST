; Reentrant x86 kernels. A patch is packed as fan-in consecutive floats.
; Each row of the weight matrix contains four consecutive output channels.
PUBLIC _linear4, _reverse4, _update4, _cpuCaps, _dot8, _linear8, _probability
_cpuCaps PROC
    push ebx
    mov eax,1
    cpuid
    mov eax,ecx
    shr eax,9
    and eax,1
    push eax
    and ecx,18000000h
    cmp ecx,18000000h
    jne capsDone
    xor ecx,ecx
    xgetbv
    and eax,6
    cmp eax,6
    jne capsDone
    or DWORD PTR [esp],2
    mov eax,7
    xor ecx,ecx
    cpuid
    test ebx,20h
    jz capsDone
    or DWORD PTR [esp],4
capsDone:
    pop eax
    pop ebx
    ret
_cpuCaps ENDP

; linear4(x,w,output,fan,strideBytes), output initialized with bias.
_linear4 PROC
    push esi
    push edi
    mov esi,[esp+12]
    mov edi,[esp+16]
    mov edx,[esp+20]
    mov ecx,[esp+24]
    mov eax,[esp+28]
    movups xmm0,[edx]
    xorps xmm3,xmm3
    cmp ecx,2
    jb singleTap
pairTap:
    movss xmm1,DWORD PTR [esi]
    movss xmm2,DWORD PTR [esi+4]
    shufps xmm1,xmm1,0
    shufps xmm2,xmm2,0
    mulps xmm1,[edi]
    mulps xmm2,[edi+eax]
    addps xmm0,xmm1
    addps xmm3,xmm2
    lea edi,[edi+eax*2]
    add esi,8
    sub ecx,2
    cmp ecx,2
    jae pairTap
    test ecx,ecx
    jz sumPair
singleTap:
    movss xmm1,DWORD PTR [esi]
    shufps xmm1,xmm1,0
    mulps xmm1,[edi]
    addps xmm0,xmm1
sumPair:
    addps xmm0,xmm3
    movups [edx],xmm0
    pop edi
    pop esi
    ret
_linear4 ENDP

_linear8 PROC
    push esi
    push edi
    mov esi,[esp+12]
    mov edi,[esp+16]
    mov edx,[esp+20]
    mov ecx,[esp+24]
    mov eax,[esp+28]
    vmovups ymm0,YMMWORD PTR [edx]
wideLoop:
    vbroadcastss ymm1,DWORD PTR [esi]
    vmulps ymm1,ymm1,YMMWORD PTR [edi]
    vaddps ymm0,ymm0,ymm1
    add edi,eax
    add esi,4
    dec ecx
    jnz wideLoop
    vmovups YMMWORD PTR [edx],ymm0
    vzeroupper
    pop edi
    pop esi
    ret
_linear8 ENDP

; reverse4(x,w,dy,dw,dx,fan,strideBytes)
_reverse4 PROC
    push ebp
    push ebx
    push esi
    push edi
    mov esi,[esp+20]
    mov edi,[esp+24]
    mov edx,[esp+28]
    movups xmm0,[edx]
    mov ebx,[esp+32]
    mov edx,[esp+36]
    mov ecx,[esp+40]
    mov eax,[esp+44]
    ; Four input gradients per pass. Preserve (0+2)+(1+3) for each lane.
    test edx,edx
    jz revTap
    test ecx,3
    jnz revTap
revGroup:
    IRP laneReg,<xmm2,xmm3,xmm4,xmm5>
    movss xmm1,DWORD PTR [esi]
    shufps xmm1,xmm1,0
    movaps laneReg,[edi]
    mulps xmm1,xmm0
    mulps laneReg,xmm0
    addps xmm1,[ebx]
    movaps [ebx],xmm1
    add edi,eax
    add ebx,eax
    add esi,4
    ENDM
    movaps xmm6,xmm2
    movaps xmm7,xmm4
    shufps xmm2,xmm3,88h
    shufps xmm6,xmm3,0DDh
    shufps xmm4,xmm5,88h
    shufps xmm7,xmm5,0DDh
    movaps xmm1,xmm2
    movaps xmm3,xmm6
    shufps xmm2,xmm4,88h
    shufps xmm1,xmm4,0DDh
    shufps xmm6,xmm7,88h
    shufps xmm3,xmm7,0DDh
    addps xmm2,xmm1
    addps xmm6,xmm3
    addps xmm2,xmm6
    movups xmm1,[edx]
    addps xmm2,xmm1
    movups [edx],xmm2
    add edx,16
    sub ecx,4
    jnz revGroup
    jmp reverseDone
revTap:
    movss xmm1,DWORD PTR [esi]
    shufps xmm1,xmm1,0
    mulps xmm1,xmm0
    addps xmm1,[ebx]
    movaps [ebx],xmm1
    test edx,edx
    jz skipDX
    movaps xmm2,[edi]
    mulps xmm2,xmm0
    movhlps xmm3,xmm2
    addps xmm2,xmm3
    movaps xmm3,xmm2
    shufps xmm3,xmm3,55h
    addss xmm2,xmm3
    addss xmm2,DWORD PTR [edx]
    movss DWORD PTR [edx],xmm2
    add edx,4
skipDX:
    add esi,4
    add edi,eax
    add ebx,eax
    dec ecx
    jnz revTap
reverseDone:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
_reverse4 ENDP

; update4(weights,gradient,velocity,variance,count,method,constants)
; constants: 1/batch, lr, momentum, 1-beta1, beta2, 1-beta2,
; Adam first and second bias corrections, epsilon, decay, clip.
broadcast MACRO dest, position
    movss dest,DWORD PTR [ebp+position]
    shufps dest,dest,0
ENDM
_update4 PROC
    push ebp
    push ebx
    push esi
    push edi
    mov edi,[esp+20]
    mov esi,[esp+24]
    mov ebx,[esp+28]
    mov edx,[esp+32]
    mov ecx,[esp+36]
    mov eax,[esp+40]
    mov ebp,[esp+44]
optLoop:
    movaps xmm0,[esi]
    broadcast xmm1,0
    mulps xmm0,xmm1
    broadcast xmm1,40
    minps xmm0,xmm1
    xorps xmm2,xmm2
    subps xmm2,xmm1
    maxps xmm0,xmm2
    movaps xmm7,[edi]
    broadcast xmm1,36
    mulps xmm1,xmm7
    addps xmm0,xmm1
    test eax,eax
    jz doUpdate
    broadcast xmm1,8
    mulps xmm1,[ebx]
    broadcast xmm2,12
    mulps xmm2,xmm0
    addps xmm1,xmm2
    movaps [ebx],xmm1
    cmp eax,2
    je adamSecond
    movaps xmm0,xmm1
    jmp doUpdate
adamSecond:
    broadcast xmm2,16
    mulps xmm2,[edx]
    mulps xmm0,xmm0
    broadcast xmm3,20
    mulps xmm0,xmm3
    addps xmm2,xmm0
    movaps [edx],xmm2
    broadcast xmm3,28
    mulps xmm2,xmm3
    sqrtps xmm2,xmm2
    broadcast xmm3,32
    addps xmm2,xmm3
    broadcast xmm3,24
    mulps xmm1,xmm3
    divps xmm1,xmm2
    movaps xmm0,xmm1
doUpdate:
    broadcast xmm1,4
    mulps xmm0,xmm1
    subps xmm7,xmm0
    movaps [edi],xmm7
    add edi,16
    add esi,16
    add ebx,16
    add edx,16
    sub ecx,4
    jnz optLoop
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
_update4 ENDP

; dot8(unsigned activations, signed weights, count). 127*127*2 < 32767.
_dot8 PROC
    push esi
    push edi
    mov esi,[esp+12]
    mov edi,[esp+16]
    mov ecx,[esp+20]
    pxor xmm0,xmm0
    pcmpeqw xmm3,xmm3
    psrlw xmm3,15
dotPacked:
    movdqu xmm1,[esi]
    movdqu xmm2,[edi]
    pmaddubsw xmm1,xmm2
    pmaddwd xmm1,xmm3
    paddd xmm0,xmm1
    add esi,16
    add edi,16
    sub ecx,16
    cmp ecx,16
    jae dotPacked
    phaddd xmm0,xmm0
    phaddd xmm0,xmm0
    movd eax,xmm0
    test ecx,ecx
    jz packedDone
tailPacked:
    movzx edx,BYTE PTR [esi]
    push ecx
    movsx ecx,BYTE PTR [edi]
    imul edx,ecx
    add eax,edx
    pop ecx
    inc esi
    inc edi
    dec ecx
    jnz tailPacked
packedDone:
    pop edi
    pop esi
    ret
_dot8 ENDP

; Stable softmax for an independent per-thread array, returns argmax.
_probability PROC
    mov edx,[esp+4]
    xor eax,eax
    mov ecx,1
    movss xmm0,DWORD PTR [edx]
argLoop:
    movss xmm1,DWORD PTR [edx+ecx*4]
    comiss xmm1,xmm0
    cmova eax,ecx
    maxss xmm0,xmm1
    inc ecx
    cmp ecx,10
    jb argLoop
    sub esp,4
    movss DWORD PTR [esp],xmm0
    fldz
    xor ecx,ecx
expLocal:
    fld DWORD PTR [edx+ecx*4]
    fsub DWORD PTR [esp]
    fldl2e
    fmulp st(1),st(0)
    fld st(0)
    frndint
    fxch st(1)
    fsub st(0),st(1)
    f2xm1
    fld1
    faddp st(1),st(0)
    fscale
    fstp st(1)
    fst DWORD PTR [edx+ecx*4]
    faddp st(1),st(0)
    inc ecx
    cmp ecx,10
    jb expLocal
    fstp DWORD PTR [esp]
    movss xmm0,DWORD PTR [esp]
    add esp,4
normLocal:
    dec ecx
    movss xmm1,DWORD PTR [edx+ecx*4]
    divss xmm1,xmm0
    movss DWORD PTR [edx+ecx*4],xmm1
    test ecx,ecx
    jnz normLocal
    ret
_probability ENDP

; reluBlock(z,a,derivative,count) and gateBlock(d,derivative,count)
PUBLIC _reluBlock, _gateBlock, _poolBlock
_reluBlock PROC
    push edi
    mov eax,[esp+8]
    mov edx,[esp+12]
    mov edi,[esp+16]
    mov ecx,[esp+20]
    xorps xmm3,xmm3
    movss xmm2,one
    shufps xmm2,xmm2,0
reluNext:
    sub ecx,4
    movups xmm0,[eax+ecx*4]
    movaps xmm1,xmm3
    cmpltps xmm1,xmm0
    andps xmm1,xmm2
    maxps xmm0,xmm3
    movups [edx+ecx*4],xmm0
    movups [edi+ecx*4],xmm1
    jnz reluNext
    pop edi
    ret
_reluBlock ENDP
_gateBlock PROC
    mov eax,[esp+4]
    mov edx,[esp+8]
    mov ecx,[esp+12]
gateNext:
    sub ecx,4
    movups xmm0,[eax+ecx*4]
    movups xmm1,[edx+ecx*4]
    mulps xmm0,xmm1
    movups [eax+ecx*4],xmm0
    jnz gateNext
    ret
_gateBlock ENDP

; poolBlock(topLeft,dst,index,channels,rowBytes,topLeftIndex,maxMode)
_poolBlock PROC
    push esi
    push edi
    push ebx
    push ebp
    mov esi,[esp+20]
    mov edi,[esp+24]
    mov ebx,[esp+28]
    mov ecx,[esp+32]
    mov edx,[esp+36]
    lea ebp,[ecx*4]
    cmp DWORD PTR [esp+44],0
    jne poolMaxNext
    movss xmm4,quarter
    shufps xmm4,xmm4,0
    lea eax,[esi+edx]
poolMeanNext:
    movups xmm0,[esi]
    movups xmm1,[esi+ebp]
    movups xmm2,[eax]
    movups xmm3,[eax+ebp]
    addps xmm0,xmm1
    addps xmm0,xmm2
    addps xmm0,xmm3
    mulps xmm0,xmm4
    movups [edi],xmm0
    add esi,16
    add edi,16
    add eax,16
    sub ecx,4
    jnz poolMeanNext
    jmp blockEnd
poolMaxNext:
    xor eax,eax
    movss xmm0,DWORD PTR [esi]
    movss xmm1,DWORD PTR [esi+ebp]
    comiss xmm0,xmm1
    cmovbe eax,ebp
    maxss xmm0,xmm1
    movss xmm1,DWORD PTR [esi+edx]
    comiss xmm0,xmm1
    cmovbe eax,edx
    maxss xmm0,xmm1
    add edx,ebp
    movss xmm1,DWORD PTR [esi+edx]
    comiss xmm0,xmm1
    cmovbe eax,edx
    maxss xmm0,xmm1
    sub edx,ebp
    shr eax,2
    add eax,[esp+40]
    inc DWORD PTR [esp+40]
    mov [ebx],eax
    movss DWORD PTR [edi],xmm0
    add esi,4
    add edi,4
    add ebx,4
    dec ecx
    jnz poolMaxNext
blockEnd:
    pop ebp
    pop ebx
    pop edi
    pop esi
    ret
_poolBlock ENDP

; Accumulate a row (including bias, patch scatter and worker reduction).
PUBLIC _addRow, _unpoolBlock, _targetDelta
_addRow PROC
    mov eax,[esp+4]
    mov edx,[esp+8]
    mov ecx,[esp+12]
rowNext:
    sub ecx,4
    movups xmm0,[eax+ecx*4]
    movups xmm1,[edx+ecx*4]
    addps xmm0,xmm1
    movups [eax+ecx*4],xmm0
    jnz rowNext
    ret
_addRow ENDP

; unpoolBlock(dx,dy,index,channels,rowBytes,topLeftIndex,maxMode)
_unpoolBlock PROC
    push edi
    push esi
    push ebx
    mov edi,[esp+16]
    mov esi,[esp+20]
    mov ecx,[esp+28]
    cmp DWORD PTR [esp+40],0
    jne winnerGrad
    mov eax,[esp+36]
    lea edi,[edi+eax*4]
    mov ebx,[esp+32]
    add ebx,edi
    lea edx,[ecx*4]
    movss xmm1,quarter
    shufps xmm1,xmm1,0
meanGrad:
    movups xmm0,[esi]
    mulps xmm0,xmm1
    movups [edi],xmm0
    movups [edi+edx],xmm0
    movups [ebx],xmm0
    movups [ebx+edx],xmm0
    add edi,16
    add ebx,16
    add esi,16
    sub ecx,4
    jnz meanGrad
    jmp unpoolDone
winnerGrad:
    mov ebx,[esp+24]
winnerNext:
    dec ecx
    mov eax,[ebx+ecx*4]
    mov edx,[esi+ecx*4]
    mov [edi+eax*4],edx
    jnz winnerNext
unpoolDone:
    pop ebx
    pop esi
    pop edi
    ret
_unpoolBlock ENDP

; targetDelta(p,gradient,label,smoothing)
_targetDelta PROC
    mov edx,[esp+4]
    mov eax,[esp+8]
    movss xmm1,DWORD PTR [esp+16]
    movss xmm2,one
    subss xmm2,xmm1
    mov ecx,10
    cvtsi2ss xmm3,ecx
    divss xmm1,xmm3
    mov DWORD PTR [eax+40],0
    mov DWORD PTR [eax+44],0
deltaNext:
    dec ecx
    movss xmm0,DWORD PTR [edx+ecx*4]
    subss xmm0,xmm1
    movss DWORD PTR [eax+ecx*4],xmm0
    jnz deltaNext
    mov ecx,[esp+12]
    movss xmm0,DWORD PTR [eax+ecx*4]
    subss xmm0,xmm2
    movss DWORD PTR [eax+ecx*4],xmm0
    ret
_targetDelta ENDP

; Two SSE output groups share each patch read and broadcast.
linearPair PROC
 push esi
 push edi
 mov esi,[esp+12]
 mov edi,[esp+16]
 mov edx,[esp+20]
 mov ecx,[esp+24]
 mov eax,[esp+28]
 movups xmm0,[edx]
 movups xmm1,[edx+16]
 xorps xmm2,xmm2
 xorps xmm3,xmm3
pairNext:
 movss xmm4,DWORD PTR [esi]
 shufps xmm4,xmm4,0
 movaps xmm5,xmm4
 mulps xmm4,[edi]
 mulps xmm5,[edi+16]
 addps xmm0,xmm4
 addps xmm1,xmm5
 dec ecx
 jz pairEnd
 movss xmm6,DWORD PTR [esi+4]
 shufps xmm6,xmm6,0
 movaps xmm7,xmm6
 mulps xmm6,[edi+eax]
 mulps xmm7,[edi+eax+16]
 addps xmm2,xmm6
 addps xmm3,xmm7
 lea edi,[edi+eax*2]
 add esi,8
 dec ecx
 jnz pairNext
pairEnd:
 addps xmm0,xmm2
 addps xmm1,xmm3
 movups [edx],xmm0
 movups [edx+16],xmm1
 pop edi
 pop esi
 ret
linearPair ENDP
