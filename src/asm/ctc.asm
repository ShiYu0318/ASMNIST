; Sequence recognition: fully convolutional multi-digit model with CTC loss. IA-32 cdecl, SSE + x87.
; Tensors are HWC float32; weights [kh][kw][C][K] with K a multiple of 4.
; ConvShape: H W C K kh kw ph pw Ho Wo (byte offsets 0..36).
; PoolShape: H W C sh sw Ho Wo (byte offsets 0..24). ReLU is fused into pooling.
; Every routine is reentrant: all scratch lives on the caller's stack.
PUBLIC _ctcConvF,_ctcConvB,_ctcPoolF,_ctcPoolB,_ctcLoss,_ctcAdam,_ctcAdd
.data
ctcNegBig REAL8 -1.0E30
ctcMinus50 REAL8 -50.0
ctcMinus80 REAL8 -80.0
ctcCutoff REAL8 -1.0E29
.code

; ctcConvF(shape,in,w,b,out): out = b + sum over taps and input channels.
_ctcConvF PROC
    push ebp
    mov ebp,esp
    push ebx
    push esi
    push edi
    sub esp,64
    mov eax,[ebp+8]
    mov ecx,[eax+12]
    shl ecx,2
    mov [ebp-40],ecx
    mov edx,[ebp+24]
    mov [ebp-36],edx
    mov DWORD PTR [ebp-16],0
cfOy:
    mov DWORD PTR [ebp-20],0
cfOx:
    mov DWORD PTR [ebp-24],0
cfKc:
    mov eax,[ebp+20]
    add eax,[ebp-24]
    movups xmm0,[eax]
    xorps xmm3,xmm3
    mov DWORD PTR [ebp-28],0
cfDy:
    mov eax,[ebp+8]
    mov ecx,[ebp-16]
    add ecx,[ebp-28]
    sub ecx,[eax+24]
    cmp ecx,0
    jl cfDyNext
    cmp ecx,[eax]
    jge cfDyNext
    mov [ebp-44],ecx
    mov DWORD PTR [ebp-32],0
cfDx:
    mov eax,[ebp+8]
    mov ecx,[ebp-20]
    add ecx,[ebp-32]
    sub ecx,[eax+28]
    cmp ecx,0
    jl cfDxNext
    cmp ecx,[eax+4]
    jge cfDxNext
    mov edx,[ebp-44]
    imul edx,[eax+4]
    add edx,ecx
    imul edx,[eax+8]
    shl edx,2
    add edx,[ebp+12]
    mov esi,edx
    mov edx,[ebp-28]
    imul edx,[eax+20]
    add edx,[ebp-32]
    imul edx,[eax+8]
    imul edx,[ebp-40]
    add edx,[ebp+16]
    add edx,[ebp-24]
    mov edi,edx
    mov ecx,[eax+8]
    mov ebx,[ebp-40]
    cmp ecx,2
    jb cfOne
cfPair:
    movss xmm1,DWORD PTR [esi]
    movss xmm2,DWORD PTR [esi+4]
    shufps xmm1,xmm1,0
    shufps xmm2,xmm2,0
    movups xmm4,[edi]
    movups xmm5,[edi+ebx]
    mulps xmm1,xmm4
    mulps xmm2,xmm5
    addps xmm0,xmm1
    addps xmm3,xmm2
    lea edi,[edi+ebx*2]
    add esi,8
    sub ecx,2
    cmp ecx,2
    jae cfPair
    test ecx,ecx
    jz cfDxNext
cfOne:
    movss xmm1,DWORD PTR [esi]
    shufps xmm1,xmm1,0
    movups xmm4,[edi]
    mulps xmm1,xmm4
    addps xmm0,xmm1
cfDxNext:
    inc DWORD PTR [ebp-32]
    mov eax,[ebp+8]
    mov ecx,[ebp-32]
    cmp ecx,[eax+20]
    jl cfDx
cfDyNext:
    inc DWORD PTR [ebp-28]
    mov eax,[ebp+8]
    mov ecx,[ebp-28]
    cmp ecx,[eax+16]
    jl cfDy
    addps xmm0,xmm3
    mov edx,[ebp-36]
    add edx,[ebp-24]
    movups [edx],xmm0
    add DWORD PTR [ebp-24],16
    mov ecx,[ebp-24]
    cmp ecx,[ebp-40]
    jl cfKc
    mov ecx,[ebp-40]
    add [ebp-36],ecx
    inc DWORD PTR [ebp-20]
    mov eax,[ebp+8]
    mov ecx,[ebp-20]
    cmp ecx,[eax+36]
    jl cfOx
    inc DWORD PTR [ebp-16]
    mov ecx,[ebp-16]
    cmp ecx,[eax+32]
    jl cfOy
    add esp,64
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
_ctcConvF ENDP

; ctcConvB(shape,in,w,dout,din,dw,db): dw and db accumulate, din (optional) is overwritten.
_ctcConvB PROC
    push ebp
    mov ebp,esp
    push ebx
    push esi
    push edi
    sub esp,80
    mov eax,[ebp+8]
    mov ecx,[eax+12]
    shl ecx,2
    mov [ebp-40],ecx
    mov edi,[ebp+24]
    test edi,edi
    jz cbNoClear
    mov ecx,[eax]
    imul ecx,[eax+4]
    imul ecx,[eax+8]
    xor eax,eax
    cld
    rep stosd
cbNoClear:
    mov edx,[ebp+20]
    mov [ebp-48],edx
    mov DWORD PTR [ebp-16],0
cbOy:
    mov DWORD PTR [ebp-20],0
cbOx:
    mov esi,[ebp-48]
    mov edi,[ebp+32]
    xor edx,edx
cbBias:
    movups xmm0,[edi+edx]
    movups xmm1,[esi+edx]
    addps xmm0,xmm1
    movups [edi+edx],xmm0
    add edx,16
    cmp edx,[ebp-40]
    jl cbBias
    mov DWORD PTR [ebp-28],0
cbDy:
    mov eax,[ebp+8]
    mov ecx,[ebp-16]
    add ecx,[ebp-28]
    sub ecx,[eax+24]
    cmp ecx,0
    jl cbDyNext
    cmp ecx,[eax]
    jge cbDyNext
    mov [ebp-44],ecx
    mov DWORD PTR [ebp-32],0
cbDx:
    mov eax,[ebp+8]
    mov ecx,[ebp-20]
    add ecx,[ebp-32]
    sub ecx,[eax+28]
    cmp ecx,0
    jl cbDxNext
    cmp ecx,[eax+4]
    jge cbDxNext
    mov edx,[ebp-44]
    imul edx,[eax+4]
    add edx,ecx
    imul edx,[eax+8]
    shl edx,2
    mov ecx,[ebp+12]
    add ecx,edx
    mov [ebp-52],ecx
    mov ecx,[ebp+24]
    test ecx,ecx
    jz cbNoDin
    add ecx,edx
cbNoDin:
    mov [ebp-56],ecx
    mov edx,[ebp-28]
    imul edx,[eax+20]
    add edx,[ebp-32]
    imul edx,[eax+8]
    imul edx,[ebp-40]
    mov ecx,[ebp+16]
    add ecx,edx
    mov [ebp-64],ecx
    mov ecx,[ebp+28]
    add ecx,edx
    mov [ebp-68],ecx
    mov ecx,[eax+8]
    mov [ebp-60],ecx
cbC:
    mov edx,[ebp-52]
    movss xmm1,DWORD PTR [edx]
    shufps xmm1,xmm1,0
    xorps xmm2,xmm2
    mov esi,[ebp-64]
    mov edi,[ebp-68]
    mov eax,[ebp-48]
    mov ecx,[ebp-40]
    xor edx,edx
cbK:
    movups xmm3,[eax+edx]
    movaps xmm4,xmm3
    mulps xmm4,xmm1
    movups xmm5,[edi+edx]
    addps xmm5,xmm4
    movups [edi+edx],xmm5
    movups xmm6,[esi+edx]
    mulps xmm6,xmm3
    addps xmm2,xmm6
    add edx,16
    cmp edx,ecx
    jl cbK
    mov edx,[ebp-56]
    test edx,edx
    jz cbNoSum
    movhlps xmm3,xmm2
    addps xmm2,xmm3
    movaps xmm3,xmm2
    shufps xmm3,xmm3,1
    addss xmm2,xmm3
    addss xmm2,DWORD PTR [edx]
    movss DWORD PTR [edx],xmm2
    add DWORD PTR [ebp-56],4
cbNoSum:
    add DWORD PTR [ebp-52],4
    mov ecx,[ebp-40]
    add [ebp-64],ecx
    add [ebp-68],ecx
    dec DWORD PTR [ebp-60]
    jnz cbC
cbDxNext:
    inc DWORD PTR [ebp-32]
    mov eax,[ebp+8]
    mov ecx,[ebp-32]
    cmp ecx,[eax+20]
    jl cbDx
cbDyNext:
    inc DWORD PTR [ebp-28]
    mov eax,[ebp+8]
    mov ecx,[ebp-28]
    cmp ecx,[eax+16]
    jl cbDy
    mov ecx,[ebp-40]
    add [ebp-48],ecx
    inc DWORD PTR [ebp-20]
    mov eax,[ebp+8]
    mov ecx,[ebp-20]
    cmp ecx,[eax+36]
    jl cbOx
    inc DWORD PTR [ebp-16]
    mov ecx,[ebp-16]
    cmp ecx,[eax+32]
    jl cbOy
    add esp,80
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
_ctcConvB ENDP

; ctcPoolF(shape,x,out,arg): out = max(0, window max), arg = flat index of the window max.
_ctcPoolF PROC
    push ebp
    mov ebp,esp
    push ebx
    push esi
    push edi
    sub esp,48
    mov esi,[ebp+12]
    mov DWORD PTR [ebp-28],0
    mov DWORD PTR [ebp-16],0
pfOy:
    mov DWORD PTR [ebp-20],0
pfOx:
    mov DWORD PTR [ebp-24],0
pfC:
    mov eax,[ebp+8]
    mov ecx,[ebp-16]
    imul ecx,[eax+12]
    imul ecx,[eax+4]
    mov edx,[ebp-20]
    imul edx,[eax+16]
    add ecx,edx
    imul ecx,[eax+8]
    add ecx,[ebp-24]
    mov [ebp-44],ecx
    mov ebx,ecx
    movss xmm0,DWORD PTR [esi+ecx*4]
    mov DWORD PTR [ebp-32],0
pfA:
    mov DWORD PTR [ebp-36],0
pfB:
    mov eax,[ebp+8]
    mov ecx,[ebp-32]
    imul ecx,[eax+4]
    add ecx,[ebp-36]
    imul ecx,[eax+8]
    add ecx,[ebp-44]
    movss xmm1,DWORD PTR [esi+ecx*4]
    comiss xmm1,xmm0
    jbe pfKeep
    movaps xmm0,xmm1
    mov ebx,ecx
pfKeep:
    inc DWORD PTR [ebp-36]
    mov ecx,[ebp-36]
    cmp ecx,[eax+16]
    jl pfB
    inc DWORD PTR [ebp-32]
    mov ecx,[ebp-32]
    cmp ecx,[eax+12]
    jl pfA
    xorps xmm2,xmm2
    maxss xmm0,xmm2
    mov ecx,[ebp-28]
    mov edi,[ebp+16]
    movss DWORD PTR [edi+ecx*4],xmm0
    mov edi,[ebp+20]
    mov [edi+ecx*4],ebx
    inc DWORD PTR [ebp-28]
    inc DWORD PTR [ebp-24]
    mov ecx,[ebp-24]
    cmp ecx,[eax+8]
    jl pfC
    inc DWORD PTR [ebp-20]
    mov ecx,[ebp-20]
    cmp ecx,[eax+24]
    jl pfOx
    inc DWORD PTR [ebp-16]
    mov ecx,[ebp-16]
    cmp ecx,[eax+20]
    jl pfOy
    add esp,48
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
_ctcPoolF ENDP

; ctcPoolB(shape,out,dout,arg,dx): dx is overwritten; gradient flows only through positive outputs.
_ctcPoolB PROC
    push ebp
    mov ebp,esp
    push ebx
    push esi
    push edi
    mov eax,[ebp+8]
    mov ecx,[eax]
    imul ecx,[eax+4]
    imul ecx,[eax+8]
    mov edi,[ebp+24]
    xor eax,eax
    cld
    rep stosd
    mov eax,[ebp+8]
    mov ecx,[eax+20]
    imul ecx,[eax+24]
    imul ecx,[eax+8]
    mov esi,[ebp+12]
    mov ebx,[ebp+16]
    mov eax,[ebp+20]
    mov edi,[ebp+24]
    xorps xmm2,xmm2
    xor edx,edx
    test ecx,ecx
    jz pbDone
pbLoop:
    movss xmm0,DWORD PTR [esi+edx*4]
    comiss xmm0,xmm2
    jbe pbSkip
    push ecx
    mov ecx,[eax+edx*4]
    movss xmm1,DWORD PTR [edi+ecx*4]
    addss xmm1,DWORD PTR [ebx+edx*4]
    movss DWORD PTR [edi+ecx*4],xmm1
    pop ecx
pbSkip:
    inc edx
    cmp edx,ecx
    jl pbLoop
pbDone:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
_ctcPoolB ENDP

; ctcAdd(dst,src,n): dst += src, n a multiple of 4.
_ctcAdd PROC
    mov eax,[esp+4]
    mov edx,[esp+8]
    mov ecx,[esp+12]
    shr ecx,2
    jz adDone
adLoop:
    movups xmm0,[eax]
    movups xmm1,[edx]
    addps xmm0,xmm1
    movups [eax],xmm0
    add eax,16
    add edx,16
    dec ecx
    jnz adLoop
adDone:
    ret
_ctcAdd ENDP

; ctcAdam(w,g,m,v,n,c), c = lr, beta1, 1-beta1, beta2, 1-beta2, eps, gradient scale, clip.
_ctcAdam PROC
    push ebp
    mov ebp,esp
    push ebx
    push esi
    push edi
    sub esp,160
    lea ebx,[esp+15]
    and ebx,-16
    mov eax,[ebp+28]
    xor ecx,ecx
amConst:
    movss xmm0,DWORD PTR [eax+ecx*4]
    shufps xmm0,xmm0,0
    mov edx,ecx
    shl edx,4
    movaps [ebx+edx],xmm0
    inc ecx
    cmp ecx,8
    jl amConst
    xorps xmm0,xmm0
    subps xmm0,[ebx+112]
    movaps [ebx+128],xmm0
    mov esi,[ebp+12]
    mov edi,[ebp+8]
    mov eax,[ebp+16]
    mov edx,[ebp+20]
    mov ecx,[ebp+24]
    shr ecx,2
    jz amDone
amLoop:
    movups xmm0,[esi]
    mulps xmm0,[ebx+96]
    minps xmm0,[ebx+112]
    maxps xmm0,[ebx+128]
    movups xmm1,[eax]
    mulps xmm1,[ebx+16]
    movaps xmm3,xmm0
    mulps xmm3,[ebx+32]
    addps xmm1,xmm3
    movups [eax],xmm1
    movups xmm2,[edx]
    mulps xmm2,[ebx+48]
    mulps xmm0,xmm0
    mulps xmm0,[ebx+64]
    addps xmm2,xmm0
    movups [edx],xmm2
    sqrtps xmm2,xmm2
    addps xmm2,[ebx+80]
    mulps xmm1,[ebx]
    divps xmm1,xmm2
    movups xmm3,[edi]
    subps xmm3,xmm1
    movups [edi],xmm3
    add esi,16
    add edi,16
    add eax,16
    add edx,16
    dec ecx
    jnz amLoop
amDone:
    add esp,160
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
_ctcAdam ENDP

; x87 helpers. ctcLse: st0=a, st1=b -> st0=log(exp a + exp b), one slot popped.
ctcLse PROC
    fcomi st(0),st(1)
    jae lseOrdered
    fxch st(1)
lseOrdered:
    fxch st(1)
    fsub st(0),st(1)
    fld QWORD PTR ctcMinus50
    fcomip st(0),st(1)
    ja lseFar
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
    fld1
    faddp st(1),st(0)
    fldln2
    fxch st(1)
    fyl2x
    faddp st(1),st(0)
    ret
lseFar:
    fstp st(0)
    ret
ctcLse ENDP

; ctcExp: st0=x -> st0=exp(x).
ctcExp PROC
    fld QWORD PTR ctcMinus80
    fcomip st(0),st(1)
    ja expZero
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
    ret
expZero:
    fstp st(0)
    fldz
    ret
ctcExp ENDP

; ctcLoss(logits,T,label,L,grad): returns -log p(label | logits) and writes dloss/dlogits.
; logits and grad are [T][12]; classes 0-9 are digits, 10 is blank, 11 is unused.
; Scratch (12 KB, probed page by page): log-probabilities, alpha and beta in float64.
CTC_LP = 0
CTC_AL = 2816
CTC_BE = 7168
CTC_EXT = 11520
CTC_GK = 11600
CTC_TMP = 11696
_ctcLoss PROC
    push ebp
    mov ebp,esp
    push ebx
    push esi
    push edi
    sub esp,4096
    mov DWORD PTR [esp],0
    sub esp,4096
    mov DWORD PTR [esp],0
    sub esp,4096
    mov DWORD PTR [esp],0
    mov ebx,esp
    mov ecx,[ebp+12]
    cmp ecx,1
    jl lsInvalid
    cmp ecx,32
    jg lsInvalid
    imul ecx,12
    mov edi,[ebp+24]
    xor eax,eax
    cld
    rep stosd
    mov ecx,[ebp+20]
    cmp ecx,1
    jl lsInvalid
    cmp ecx,8
    jg lsInvalid
; log-softmax over the 11 classes of each frame
    xor edi,edi
lsFrame:
    mov esi,edi
    imul esi,48
    add esi,[ebp+8]
    movss xmm0,DWORD PTR [esi]
    mov ecx,1
lsMax:
    maxss xmm0,DWORD PTR [esi+ecx*4]
    inc ecx
    cmp ecx,11
    jl lsMax
    movss DWORD PTR [ebx+CTC_TMP],xmm0
    fldz
    xor ecx,ecx
lsSum:
    fld DWORD PTR [esi+ecx*4]
    fsub DWORD PTR [ebx+CTC_TMP]
    call ctcExp
    faddp st(1),st(0)
    inc ecx
    cmp ecx,11
    jl lsSum
    fldln2
    fxch st(1)
    fyl2x
    fadd DWORD PTR [ebx+CTC_TMP]
    fstp QWORD PTR [ebx+CTC_TMP+8]
    mov edx,edi
    imul edx,88
    lea edx,[ebx+edx+CTC_LP]
    xor ecx,ecx
lsWrite:
    fld DWORD PTR [esi+ecx*4]
    fsub QWORD PTR [ebx+CTC_TMP+8]
    fstp QWORD PTR [edx+ecx*8]
    inc ecx
    cmp ecx,11
    jl lsWrite
    inc edi
    cmp edi,[ebp+12]
    jl lsFrame
; extended label: blank, l1, blank, l2, ..., blank
    mov ecx,[ebp+20]
    lea ecx,[ecx*2+1]
    mov [ebx+CTC_TMP+16],ecx
    xor ecx,ecx
    mov esi,[ebp+16]
lsExt:
    mov eax,10
    test ecx,1
    jz lsExtSet
    mov eax,ecx
    shr eax,1
    mov eax,[esi+eax*4]
lsExtSet:
    mov [ebx+CTC_EXT+ecx*4],eax
    inc ecx
    cmp ecx,[ebx+CTC_TMP+16]
    jl lsExt
; alpha and beta start at log 0
    fld QWORD PTR ctcNegBig
    xor ecx,ecx
lsFill:
    fst QWORD PTR [ebx+CTC_AL+ecx*8]
    fst QWORD PTR [ebx+CTC_BE+ecx*8]
    inc ecx
    cmp ecx,544
    jl lsFill
    fstp st(0)
    mov eax,[ebx+CTC_EXT]
    fld QWORD PTR [ebx+CTC_LP+eax*8]
    fstp QWORD PTR [ebx+CTC_AL]
    mov eax,[ebx+CTC_EXT+4]
    fld QWORD PTR [ebx+CTC_LP+eax*8]
    fstp QWORD PTR [ebx+CTC_AL+8]
; forward recursion
    mov edi,1
lsAlT:
    cmp edi,[ebp+12]
    jge lsAlDone
    mov esi,edi
    imul esi,136
    lea esi,[ebx+esi+CTC_AL]
    xor ecx,ecx
lsAlS:
    fld QWORD PTR [esi+ecx*8-136]
    test ecx,ecx
    jz lsAlEmit
    fld QWORD PTR [esi+ecx*8-144]
    call ctcLse
    cmp ecx,2
    jl lsAlEmit
    mov eax,[ebx+CTC_EXT+ecx*4]
    cmp eax,10
    je lsAlEmit
    cmp eax,[ebx+CTC_EXT+ecx*4-8]
    je lsAlEmit
    fld QWORD PTR [esi+ecx*8-152]
    call ctcLse
lsAlEmit:
    mov eax,[ebx+CTC_EXT+ecx*4]
    mov edx,edi
    imul edx,11
    add eax,edx
    fadd QWORD PTR [ebx+CTC_LP+eax*8]
    fstp QWORD PTR [esi+ecx*8]
    inc ecx
    cmp ecx,[ebx+CTC_TMP+16]
    jl lsAlS
    inc edi
    jmp lsAlT
lsAlDone:
; backward recursion
    mov edi,[ebp+12]
    dec edi
    mov esi,edi
    imul esi,136
    lea esi,[ebx+esi+CTC_BE]
    mov ecx,[ebx+CTC_TMP+16]
    fldz
    fst QWORD PTR [esi+ecx*8-8]
    fstp QWORD PTR [esi+ecx*8-16]
lsBeT:
    dec edi
    js lsBeDone
    mov esi,edi
    imul esi,136
    lea esi,[ebx+esi+CTC_BE]
    mov edx,edi
    inc edx
    imul edx,88
    lea edx,[ebx+edx+CTC_LP]
    xor ecx,ecx
lsBeS:
    fld QWORD PTR [esi+ecx*8+136]
    mov eax,[ebx+CTC_EXT+ecx*4]
    fadd QWORD PTR [edx+eax*8]
    mov eax,ecx
    inc eax
    cmp eax,[ebx+CTC_TMP+16]
    jge lsBeStore
    fld QWORD PTR [esi+ecx*8+144]
    mov eax,[ebx+CTC_EXT+ecx*4+4]
    fadd QWORD PTR [edx+eax*8]
    call ctcLse
    mov eax,ecx
    add eax,2
    cmp eax,[ebx+CTC_TMP+16]
    jge lsBeStore
    mov eax,[ebx+CTC_EXT+ecx*4+8]
    cmp eax,10
    je lsBeStore
    cmp eax,[ebx+CTC_EXT+ecx*4]
    je lsBeStore
    fld QWORD PTR [esi+ecx*8+152]
    fadd QWORD PTR [edx+eax*8]
    call ctcLse
lsBeStore:
    fstp QWORD PTR [esi+ecx*8]
    inc ecx
    cmp ecx,[ebx+CTC_TMP+16]
    jl lsBeS
    jmp lsBeT
lsBeDone:
; log p = lse of the last two alpha states
    mov edi,[ebp+12]
    dec edi
    imul edi,136
    lea esi,[ebx+edi+CTC_AL]
    mov ecx,[ebx+CTC_TMP+16]
    fld QWORD PTR [esi+ecx*8-8]
    fld QWORD PTR [esi+ecx*8-16]
    call ctcLse
    fst QWORD PTR [ebx+CTC_TMP+24]
    fld QWORD PTR ctcCutoff
    fcomip st(0),st(1)
    fstp st(0)
    ja lsInvalid
; gradient: softmax minus the posterior of each class
    xor edi,edi
lsGradT:
    fld QWORD PTR ctcNegBig
    xor ecx,ecx
lsGkInit:
    fst QWORD PTR [ebx+CTC_GK+ecx*8]
    inc ecx
    cmp ecx,11
    jl lsGkInit
    fstp st(0)
    mov esi,edi
    imul esi,136
    xor ecx,ecx
lsGk:
    mov eax,[ebx+CTC_EXT+ecx*4]
    fld QWORD PTR [ebx+CTC_GK+eax*8]
    lea edx,[ebx+esi]
    fld QWORD PTR [edx+ecx*8+CTC_AL]
    fadd QWORD PTR [edx+ecx*8+CTC_BE]
    call ctcLse
    fstp QWORD PTR [ebx+CTC_GK+eax*8]
    inc ecx
    cmp ecx,[ebx+CTC_TMP+16]
    jl lsGk
    mov edx,edi
    imul edx,88
    lea edx,[ebx+edx+CTC_LP]
    mov esi,edi
    imul esi,48
    add esi,[ebp+24]
    xor ecx,ecx
lsGrad:
    fld QWORD PTR [edx+ecx*8]
    call ctcExp
    fstp QWORD PTR [ebx+CTC_TMP+32]
    fld QWORD PTR [ebx+CTC_GK+ecx*8]
    fsub QWORD PTR [ebx+CTC_TMP+24]
    call ctcExp
    fsubr QWORD PTR [ebx+CTC_TMP+32]
    fstp DWORD PTR [esi+ecx*4]
    inc ecx
    cmp ecx,11
    jl lsGrad
    inc edi
    cmp edi,[ebp+12]
    jl lsGradT
    fld QWORD PTR [ebx+CTC_TMP+24]
    fchs
    jmp lsExit
lsInvalid:
    fldz
lsExit:
    add esp,12288
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
_ctcLoss ENDP
