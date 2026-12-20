; Studio, IA-32 cdecl. Byte offsets checked by the host's static assertions.
OPTION CASEMAP:NONE
EXTERN _cfg:DWORD,_layers:DWORD,_depth:DWORD,_total:DWORD,_caps:DWORD
EXTERN _theta:DWORD,_mom:DWORD,_var2:DWORD,_bestW:DWORD
EXTERN _workers:DWORD,_preview:DWORD,_images:BYTE,_labels:BYTE
EXTERN _testImages:BYTE,_testLabels:BYTE
EXTERN _epochN:DWORD,_seen:DWORD,_hitN:DWORD,_bestN:DWORD,_waitN:DWORD
EXTERN _sumCE:REAL8,_elapsed:REAL8,_eta:REAL4
EXTERN _SetEvent@4:PROC,_WaitForSingleObject@8:PROC
PUBLIC _layout,_resetNet,_forwardNet,_backwardNet,_transform,_uni,_part
PUBLIC _batchNet,_classifyNet,_scoreNet,_validation
; cdecl calls, operands in source order
ccall MACRO fn,a,b,c,d,e,f,g
 LOCAL bytes
 bytes = 0
 IRP arg,<g,f,e,d,c,b,a>
 IFNB <arg>
 push arg
 bytes = bytes+4
 ENDIF
 ENDM
 call fn
 IF bytes
 add esp,bytes
 ENDIF
ENDM
zeroBuf MACRO ptrReg,num
 push edi
 mov edi,ptrReg
 mov ecx,num
 xor eax,eax
 rep stosd
 pop edi
ENDM
LS equ 36
SIDE0 equ 0
NIN equ 4
KS equ 8
NC equ 12
OW equ 16
PL equ 20
FAN equ 24
BASE0 equ 28
ALPH equ 32
STRD equ 65536
WA equ 512
WD equ WA+5*STRD
WZ equ WD+5*STRD
WS equ WZ+4*STRD
WP equ WS+4*STRD
WG equ WP+4*STRD
WR equ WG+1600000
WC equ WR+8
WH equ WC+8
WB equ WH+4
WE equ WB+4
WGO equ WE+4
WDONE equ WGO+4
WBUF equ WDONE+4
WX equ WBUF+2048
WY equ WX+STRD
WSTEP equ WY+STRD+28
.data
twoF REAL4 2.0
threeF REAL4 3.0
fourF REAL4 4.0
halfF REAL4 0.5
smallF REAL4 0.01
tenth REAL4 0.1
root3 REAL4 1.7320508
inv24 REAL4 0.000000059604644775390625
tauF REAL4 6.283185
gelF REAL4 1.702
hundred REAL4 100.0
minP REAL4 1.0e-30
.data?
PUBLIC _batchState
_batchState LABEL DWORD
shState DWORD ?
nUpdates DWORD ?
bestHits DWORD ?
lrFactor REAL4 ?
indices DWORD 60000 DUP(?)
.code
EXTERN _labScalar:DWORD,_firstOnly:DWORD,_netSeed:DWORD
INCLUDE lab_scalar.asm
random32 PROC
 mov eax,[edx]
 mov ecx,eax
 shl ecx,13
 xor eax,ecx
 mov ecx,eax
 shr ecx,17
 xor eax,ecx
 mov ecx,eax
 shl ecx,5
 xor eax,ecx
 mov [edx],eax
 ret
random32 ENDP
uniform32 PROC
 call random32
 shr eax,8
 cvtsi2ss xmm0,eax
 mulss xmm0,inv24
 ret
uniform32 ENDP
_uni PROC
 mov edx,[esp+4]
 call uniform32
 movss DWORD PTR [esp+4],xmm0
 fld DWORD PTR [esp+4]
 ret
_uni ENDP
EXTERN _specs:DWORD,_specCount:DWORD,_plane:DWORD,_fused:DWORD,_intMode:DWORD,_qDirty:DWORD,_qBytes:DWORD
_layout PROC uses esi edi ebx
 local width0:DWORD,channels:DWORD,lastSpec:DWORD,cursor0:DWORD
 mov width0,28
 mov channels,1
 mov _depth,0
 mov _total,0
 xor ebx,ebx
 lea edi,_layers
 mov lastSpec,3
 mov cursor0,0
 mov _plane,0
 mov _qDirty,1
 .if _specCount
  mov eax,_specCount
  mov lastSpec,eax
 .endif
 .while ebx<=lastSpec
  mov eax,width0
  mov [edi],eax
  mov ecx,channels
  mov [edi+NIN],ecx
  xor edx,edx
  .if ebx==lastSpec
   mov esi,12
  .elseif _specCount
   imul ecx,ebx,12
   mov esi,_specs[ecx]
   mov edx,_specs[ecx+8]
   .if _specs[ecx+4]
    mov eax,_specs[ecx+4]
   .endif
  .elseif ebx<2
   mov esi,_cfg[ebx*4]
   mov eax,_cfg[ebx*4+8]
   mov edx,_cfg[ebx*4+16]
  .elseif ebx==2
   mov esi,_cfg[24]
  .else
   mov esi,12
  .endif
  .if esi
   cmp eax,width0
   ja rejectLayout
   mov [edi+KS],eax
   mov [edi+NC],esi
   mov [edi+PL],edx
   mov ecx,width0
   sub ecx,eax
   inc ecx
   mov [edi+OW],ecx
   .if edx
    shr ecx,1
   .endif
   test ecx,ecx
   jz rejectLayout
   mov width0,ecx
   mov ecx,[edi+OW]
   imul ecx,ecx
   imul ecx,esi
   cmp ecx,16384
   ja rejectLayout
   push eax
   mov eax,cursor0
   add eax,784*4
   mov edx,_depth
   mov _plane[edx*4+4],eax
   pop eax
   shl ecx,2
   add cursor0,ecx
   cmp cursor0,4*STRD
   ja rejectLayout
   imul eax,eax
   imul eax,channels
   .if DWORD PTR [edi+OW]>1 && eax>512
    jmp rejectLayout
   .endif
   mov channels,esi
   mov [edi+FAN],eax
   inc eax
   imul eax,esi
   mov edx,_total
   mov [edi+BASE0],edx
   add eax,edx
   mov [edi+ALPH],eax
   .if _cfg[28]==2 && ebx<lastSpec
    add eax,esi
   .endif
   cmp eax,400000
   ja rejectLayout
   mov _total,eax
   inc _depth
   add edi,LS
  .endif
  inc ebx
 .endw
 mov eax,1
 ret
rejectLayout:
 xor eax,eax
 ret
_layout ENDP
_resetNet PROC uses esi edi ebx
 local sd0:REAL4,tmp:REAL4,randSeed:DWORD
 call _layout
 zeroBuf OFFSET _theta,_total
 zeroBuf OFFSET _mom,_total
 zeroBuf OFFSET _var2,_total
 mov eax,_netSeed
 mov randSeed,eax
 lea edx,randSeed
 lea esi,_layers
 xor ebx,ebx
 .while ebx<_depth
  mov eax,[esi+FAN]
  test _cfg[52],1
  jz heInit
  add eax,[esi+NC]
heInit:
  cvtsi2ss xmm0,eax
  movss xmm1,twoF
  divss xmm1,xmm0
  sqrtss xmm1,xmm1
  movss sd0,xmm1
  mov edi,[esi+BASE0]
  lea edi,_theta[edi*4]
  mov eax,[esi+FAN]
  imul eax,[esi+NC]
  push ebx
  mov ebx,eax
initRow:
  call uniform32
  .if _cfg[52]<2
   addss xmm0,xmm0
   subss xmm0,one
   mulss xmm0,root3
  .else
   movss tmp,xmm0
   fldln2
   fld1
   fsub tmp
   fyl2x
   fadd st(0),st(0)
   fchs
   fsqrt
   call uniform32
   mulss xmm0,tauF
   movss tmp,xmm0
   fld tmp
   fcos
   fmulp st(1),st(0)
   fstp tmp
   movss xmm0,tmp
  .endif
  mulss xmm0,sd0
  movss DWORD PTR [edi],xmm0
  add edi,4
  dec ebx
  jnz initRow
  pop ebx
  inc ebx
  .if _cfg[28]==2 && ebx<_depth
   mov ecx,[esi+NC]
   lea edi,[edi+ecx*4]
   mov eax,DWORD PTR tenth
   rep stosd
  .endif
  add esi,LS
 .endw
 mov eax,_netSeed
 mov shState,eax
 mov bestHits,-1
 mov eax,DWORD PTR one
 mov DWORD PTR lrFactor,eax
 xor eax,eax
 mov nUpdates,eax
 mov _epochN,eax
 mov _seen,eax
 mov _hitN,eax
 mov _waitN,eax
 mov _bestN,eax
 fldz
 fst _elapsed
 fstp _sumCE
 lea edi,_workers
 mov ecx,1234
 .while ecx<1238
  mov [edi+WR],ecx
  add edi,WSTEP
  inc ecx
 .endw
 ret
_resetNet ENDP
_validation PROC uses esi edi
 local htemp:DWORD
 mov eax,[ebp+8]
 .if SDWORD PTR eax>bestHits
  mov bestHits,eax
  mov eax,_epochN
  inc eax
  mov _bestN,eax
  mov _waitN,0
  lea esi,_theta
  lea edi,_bestW
  mov ecx,_total
  rep movsd
 .else
  inc _waitN
  fld lrFactor
  fmul halfF
  fstp lrFactor
 .endif
 ret
_validation ENDP

; Shared forward/reverse layer walk. ESI worker, EBX layer descriptor.
_forwardNet PROC
 xor eax,eax
 jmp walkLayers
_forwardNet ENDP
_backwardNet PROC
 mov eax,1
 jmp walkLayers
_backwardNet ENDP
INCLUDE fusion.asm
INCLUDE studio_int8.asm
walkLayers PROC uses esi edi ebx
 local useQ:DWORD
 local useFusion:DWORD,patchX:DWORD,patchY:DWORD,tileId:DWORD,tapePtr:DWORD,winnerPtr:DWORD
 local rev:DWORD,idx:DWORD,src0:DWORD,dst0:DWORD,z0:DWORD,delta:DWORD,din:DWORD
 local slope0:DWORD,picks:DWORD,mat:DWORD,gm:DWORD,num:DWORD,rowB:DWORD
 local pos0:DWORD,patch:DWORD,bias0:DWORD,vec0:DWORD,dx0:DWORD,lane:DWORD
 local cnt:DWORD,span0:DWORD,py0:DWORD,px0:DWORD,skip0:DWORD
 mov rev,eax
 mov esi,[ebp+8]
 mov idx,0
 mov useQ,0
 .if !rev && !DWORD PTR [ebp+12] && _intMode && esi==OFFSET _preview
  mov useQ,1
  .if _qDirty
   call packStudio
  .endif
 .endif
 .if rev
  mov eax,_depth
  dec eax
  mov idx,eax
  inc eax
  mov eax,_plane[eax*4]
  lea edx,[esi+eax+WA]
  lea ecx,[esi+eax+WD]
  cvtsi2ss xmm0,_cfg[64]
  mulss xmm0,smallF
  movd eax,xmm0
  ccall _targetDelta,edx,ecx,DWORD PTR [ebp+12],eax
 .endif
layerNext:
 mov eax,idx
 imul ebx,eax,LS
 add ebx,OFFSET _layers
 mov edx,_plane[eax*4]
 add edx,esi
 lea ecx,[edx+WA]
 mov src0,ecx
 lea ecx,[edx+WD]
 mov din,ecx
 mov eax,_plane[eax*4+4]
 add eax,esi
 lea edx,[eax+WA]
 mov dst0,edx
 lea edx,[eax+WD]
 mov delta,edx
 sub eax,784*4
 lea edx,[eax+WZ]
 mov z0,edx
 lea edx,[eax+WS]
 mov slope0,edx
 lea edx,[eax+WP]
 mov picks,edx
 mov eax,[ebx+BASE0]
 lea edx,_theta[eax*4]
 mov mat,edx
 lea edx,[esi+WG+eax*4]
 mov gm,edx
 mov eax,[ebx+NC]
 mov num,eax
 shl eax,2
 mov rowB,eax
 imul eax,[ebx+FAN]
 mov edx,mat
 .if rev
  mov edx,gm
 .endif
 add eax,edx
 mov bias0,eax
 mov eax,[ebx+OW]
 imul eax,eax
 imul eax,num
 mov cnt,eax
 mov eax,[ebx]
 sub eax,[ebx+KS]
 imul eax,[ebx+NIN]
 shl eax,2
 mov skip0,eax
 .if rev
  .if idx
   mov ecx,[ebx]
   imul ecx,ecx
   imul ecx,[ebx+NIN]
   zeroBuf din,ecx
  .endif
  jmp poolStage
 .endif
 .if useQ
  mov ecx,[ebx]
  imul ecx,ecx
  imul ecx,[ebx+NIN]
  ccall quantSource,src0,ecx
  mov src0,OFFSET qInput
 .endif
patchStage:
 mov useFusion,0
 .if !rev && _fused && DWORD PTR [ebx+PL]
  mov useFusion,1
 .endif
 mov pos0,0
 mov edi,z0
 .if rev
  mov edi,delta
 .endif
 mov vec0,edi
patchNext:
 mov eax,pos0
 xor edx,edx
 div DWORD PTR [ebx+OW]
 .if useFusion
  mov patchX,edx
  mov patchY,eax
  mov ecx,eax
  and ecx,1
  add ecx,ecx
  mov tileId,ecx
  mov ecx,edx
  and ecx,1
  or tileId,ecx
  lea ecx,[esi+WX]
  .if _cfg[28]==2 && DWORD PTR [ebp+12]
   mov ecx,pos0
   imul ecx,rowB
   add ecx,z0
  .endif
  mov vec0,ecx
 .endif
 imul eax,[ebx]
 add eax,edx
 imul eax,[ebx+NIN]
 lea eax,[eax*4]
 mov lane,eax
 add eax,src0
 mov patch,eax
 .if useFusion && !idx && !useQ && DWORD PTR [ebx+KS]==3 && (!_cfg[84] || !(_caps & 2))
  firstPixel
  jmp blockReady
 .endif
 .if skip0
  lea edi,[esi+WBUF]
  mov patch,edi
  push esi
  mov esi,eax
  mov edx,[ebx+KS]
  .repeat
   mov ecx,[ebx+KS]
   imul ecx,[ebx+NIN]
   rep movsd
   add esi,skip0
   dec edx
  .until zero?
  pop esi
 .endif
 .if useQ
  ccall qLinear,patch,vec0,ebx
  jmp blockReady
 .endif
 .if rev
  mov dx0,0
  .if idx
   lea edi,[esi+WX]
   mov dx0,edi
   zeroBuf edi,[ebx+FAN]
  .endif
  ccall _addRow,bias0,vec0,num
 .else
  push esi
  mov esi,bias0
  mov edi,vec0
  mov ecx,num
  rep movsd
  pop esi
 .endif
 xor edi,edi
 .while edi<rowB
  mov edx,mat
  add edx,edi
  mov eax,vec0
  add eax,edi
  .if rev
   mov ecx,gm
   add ecx,edi
   ccall _reverse4,patch,edx,eax,ecx,dx0,DWORD PTR [ebx+FAN],rowB
  .else
   mov ecx,rowB
   sub ecx,edi
   .if _labScalar
    ccall labLinear,patch,edx,eax,DWORD PTR [ebx+FAN],rowB
   .elseif _cfg[84] && (_caps & 2) && ecx>=32
    ccall _linear8,patch,edx,eax,DWORD PTR [ebx+FAN],rowB
    add edi,16
   .elseif ecx>=32
    ccall linearPair,patch,edx,eax,DWORD PTR [ebx+FAN],rowB
    add edi,16
   .else
    ccall _linear4,patch,edx,eax,DWORD PTR [ebx+FAN],rowB
   .endif
  .endif
  add edi,16
 .endw
blockReady:
 .if useFusion
  fusePixel
 .endif
 .if rev && idx
  mov edi,din
  add edi,lane
  mov ecx,[ebx+KS]
  .repeat
   push ecx
   mov eax,[ebx+KS]
   imul eax,[ebx+NIN]
   push eax
   ccall _addRow,edi,dx0,eax
   pop eax
   shl eax,2
   add dx0,eax
   add edi,eax
   add edi,skip0
   pop ecx
   dec ecx
  .until zero?
 .endif
 mov eax,rowB
 add vec0,eax
 inc pos0
 mov eax,[ebx+OW]
 imul eax,eax
 cmp pos0,eax
 jb patchNext
 .if useFusion
  inc idx
  jmp layerNext
 .endif
 .if rev
  dec idx
  jns layerNext
  ret
 .endif
 mov eax,idx
 inc eax
 .if eax==_depth
  mov edi,dst0
  push esi
  mov esi,z0
  mov ecx,12
  rep movsd
  pop esi
  ccall _probability,dst0
  ret
 .endif
 ccall nonLinear,esi,ebx,z0,dst0,slope0,cnt,DWORD PTR [ebp+12]
poolStage:
 .if DWORD PTR [ebx+PL]
  mov eax,[ebx+OW]
  mov ecx,eax
  imul ecx,rowB
  mov span0,ecx
  shr eax,1
  mov py0,eax
  mov px0,eax
  mov lane,eax
  mov eax,dst0
  mov edx,eax
  .if rev
   lea eax,[esi+WY]
   zeroBuf eax,cnt
   lea eax,[esi+WY]
   mov edx,delta
   mov delta,eax
  .endif
  mov vec0,edx
  mov patch,eax
  mov edi,picks
  mov pos0,0
poolNext32:
  mov eax,[ebx+PL]
  dec eax
  .if rev
   ccall _unpoolBlock,delta,vec0,edi,num,span0,pos0,eax
  .else
   ccall _poolBlock,patch,vec0,edi,num,span0,pos0,eax
  .endif
  mov eax,rowB
  add edi,eax
  add vec0,eax
  add eax,eax
  add patch,eax
  shr eax,2
  add pos0,eax
  dec px0
  jnz poolNext32
  mov eax,lane
  mov px0,eax
  mov eax,span0
  test DWORD PTR [ebx+OW],1
  jz evenWidth
  add eax,rowB
evenWidth:
  add patch,eax
  shr eax,2
  add pos0,eax
  dec py0
  jnz poolNext32
 .endif
 .if rev
  mov eax,idx
  inc eax
  .if eax<_depth
   .if _cfg[28]==2
    ccall alphaGrad,esi,ebx,z0,delta,cnt
   .endif
   ccall _gateBlock,delta,slope0,cnt
  .endif
  jmp patchStage
 .endif
 .if _firstOnly
  xor eax,eax
  ret
 .endif
 inc idx
 jmp layerNext
walkLayers ENDP
; x87 2^ST(0), split into integral and fractional exponents
expTwo PROC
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
expTwo ENDP
INCLUDE fastmath.asm
; Distinguish a dense layer from a valid convolution with a 1x1 result.
dropRate PROC
 mov eax,_cfg[56]
 .if eax && _specCount
  mov eax,ebx
  sub eax,OFFSET _layers
  xor edx,edx
  mov ecx,LS
  div ecx
  imul eax,12
  .if _specs[eax+4]
   xor eax,eax
  .else
   mov eax,_cfg[56]
  .endif
 .endif
 ret
dropRate ENDP
nonLinear PROC uses esi edi ebx
 local tmp:REAL4,drop0:DWORD
 mov esi,[ebp+8]
 mov ebx,[ebp+12]
 mov drop0,0
 .if DWORD PTR [ebp+32]==1 && DWORD PTR [ebx+OW]==1
  call dropRate
  mov drop0,eax
 .endif
 .if _cfg[28]>=3 && !drop0 && DWORD PTR [ebp+32]!=-1
  packedActivation
  ret
 .endif
 .if !_cfg[28] && !drop0
  ccall _reluBlock,DWORD PTR [ebp+16],DWORD PTR [ebp+20],DWORD PTR [ebp+24],DWORD PTR [ebp+28]
  ret
 .endif
 xor edi,edi
 .while edi<[ebp+28]
  mov eax,[ebp+16]
  movss xmm1,DWORD PTR [eax+edi*4]
  movss xmm2,one
  xorps xmm3,xmm3
  .if _cfg[28]>=4
   movaps xmm4,xmm1
   .if _cfg[28]==4
    mulss xmm4,gelF
   .endif
   movss tmp,xmm4
   fld tmp
   fchs
   fldl2e
   fmulp st(1),st(0)
   call expTwo
   fstp tmp
   movss xmm5,tmp
   addss xmm5,one
   movaps xmm0,xmm2
   divss xmm0,xmm5
   mulss xmm1,xmm0
   subss xmm2,xmm0
   mulss xmm2,xmm4
   addss xmm2,one
   mulss xmm2,xmm0
  .else
   comiss xmm1,xmm3
   ja positiveUnit
   .if _cfg[28]==3
    movss tmp,xmm1
    fld tmp
    fldl2e
    fmulp st(1),st(0)
    call expTwo
    fstp tmp
    movss xmm2,tmp
    movaps xmm1,xmm2
    subss xmm1,one
   .else
    movaps xmm2,xmm3
    .if _cfg[28]==1
     movss xmm2,smallF
    .elseif _cfg[28]==2
     mov eax,edi
     xor edx,edx
     div DWORD PTR [ebx+NC]
     add edx,[ebx+ALPH]
     movss xmm2,_theta[edx*4]
    .endif
    mulss xmm1,xmm2
   .endif
positiveUnit:
  .endif
  .if drop0
   lea edx,[esi+WR]
   call uniform32
   mulss xmm0,hundred
   cvtsi2ss xmm4,drop0
   comiss xmm0,xmm4
   jb maskedUnit
   movss xmm3,hundred
   movaps xmm0,xmm3
   subss xmm0,xmm4
   divss xmm3,xmm0
maskedUnit:
   mov eax,[ebp+24]
   movss DWORD PTR [eax+WP-WS+edi*4],xmm3
   mulss xmm1,xmm3
   mulss xmm2,xmm3
  .endif
  mov eax,[ebp+20]
  mov edx,[ebp+24]
  movss DWORD PTR [eax+edi*4],xmm1
  movss DWORD PTR [edx+edi*4],xmm2
  inc edi
 .endw
 ret
nonLinear ENDP
alphaGrad PROC uses esi edi ebx
 local dummy0:DWORD
 mov esi,[ebp+8]
 mov ebx,[ebp+12]
 xor edi,edi
 .while edi<[ebp+24]
  mov eax,[ebp+16]
  movss xmm0,DWORD PTR [eax+edi*4]
  xorps xmm1,xmm1
  comiss xmm0,xmm1
  jae skipAlpha
  mov eax,[ebp+20]
  mulss xmm0,DWORD PTR [eax+edi*4]
  .if DWORD PTR [ebx+OW]==1 && _cfg[56]
   call dropRate
   test eax,eax
   jz noMaskGrad
   mov eax,[ebp+16]
   mulss xmm0,DWORD PTR [eax+WP-WZ+edi*4]
  .endif
noMaskGrad:
  mov eax,edi
  xor edx,edx
  div DWORD PTR [ebx+NC]
  add edx,[ebx+ALPH]
  addss xmm0,DWORD PTR [esi+WG+edx*4]
  movss DWORD PTR [esi+WG+edx*4],xmm0
skipAlpha:
  inc edi
 .endw
 ret
alphaGrad ENDP
INCLUDE augment.asm
_part PROC uses esi edi ebx
 local target0:DWORD
 mov esi,[ebp+8]
 lea edi,[esi+WG]
 zeroBuf edi,_total
 mov [esi+WH],eax
 fldz
 fstp QWORD PTR [esi+WC]
 mov ebx,[esi+WB]
 .while ebx<[esi+WE]
  mov eax,indices[ebx*4]
  movzx ecx,_labels[eax]
  mov target0,ecx
  imul eax,784
  add eax,OFFSET _images
  lea edx,[esi+WR]
  lea edi,[esi+WA]
  ccall _transform,edi,eax,_cfg[72],edx,0
  ccall _forwardNet,esi,1
  .if eax==target0
   inc DWORD PTR [esi+WH]
  .endif
  mov eax,_depth
  mov eax,_plane[eax*4]
  add eax,edi
  mov ecx,target0
  movss xmm0,DWORD PTR [eax+ecx*4]
  maxss xmm0,minP
  push eax
  movss DWORD PTR [esp],xmm0
  fldln2
  fld DWORD PTR [esp]
  fyl2x
  fstp DWORD PTR [esp]
  fld QWORD PTR [esi+WC]
  fsub DWORD PTR [esp]
  fstp QWORD PTR [esi+WC]
  pop eax
  ccall _backwardNet,esi,target0
  inc ebx
 .endw
 ret
_part ENDP
_classifyNet PROC uses esi edi ebx
 local votes[10]:REAL4,mode0:DWORD
 mov eax,_depth
 mov eax,_plane[eax*4]
 lea edi,_preview[eax+WA]
 mov mode0,0
 .if DWORD PTR [ebp+12]!=2
  .if DWORD PTR [ebp+12]==1
   mov mode0,4
  .endif
  ccall _transform,OFFSET _preview+WA,DWORD PTR [ebp+8],mode0,0,0
  ccall _forwardNet,OFFSET _preview,0
  ret
 .endif
 lea eax,votes
 zeroBuf eax,10
 mov ebx,-1
 .repeat
  ccall _transform,OFFSET _preview+WA,DWORD PTR [ebp+8],0,0,ebx
  ccall _forwardNet,OFFSET _preview,0
  xor ecx,ecx
  .repeat
   movss xmm0,DWORD PTR [edi+ecx*4]
   divss xmm0,threeF
   addss xmm0,votes[ecx*4]
   movss votes[ecx*4],xmm0
   inc ecx
  .until ecx==10
  .break .if !ebx
  .if ebx==1
   xor ebx,ebx
  .else
   mov ebx,1
  .endif
 .until 0
 xor eax,eax
 xor ecx,ecx
 xorps xmm1,xmm1
 .repeat
  movss xmm0,votes[ecx*4]
  movss DWORD PTR [edi+ecx*4],xmm0
  comiss xmm0,xmm1
  cmova eax,ecx
  maxss xmm1,xmm0
  inc ecx
 .until ecx==10
 ret
_classifyNet ENDP
_scoreNet PROC uses esi edi ebx
 local remain0:DWORD
 mov eax,[ebp+12]
 mov remain0,eax
 lea esi,_testImages
 lea edi,_testLabels
 .if !DWORD PTR [ebp+8]
  mov ecx,60000
  sub ecx,eax
  lea edi,_labels[ecx]
  imul ecx,784
  lea esi,_images[ecx]
 .endif
 xor ebx,ebx
 .repeat
  ccall _classifyNet,esi,DWORD PTR [ebp+16]
  .if al==[edi]
   inc ebx
  .endif
  inc edi
  add esi,784
  dec remain0
 .until zero?
 mov eax,ebx
 ret
_scoreNet ENDP

.data
rateUnit REAL4 0.001
l2Unit REAL4 0.0001
bigClip REAL4 1.0e30
pi0 REAL4 3.14159265
step2 REAL4 0.8
stepRate REAL4 0.3
warmK REAL4 9.0
cosBase REAL4 0.55
cosGain REAL4 0.45
adamArgs REAL4 1.0,0.0,0.9,1.0,0.999,0.001,1.0,1.0,1.0e-8,0.0,0.0
.code
biasCorrection MACRO beta,dest
 fild nUpdates
 fld beta
 fyl2x
 call expTwo
 fstp dest
 movss xmm0,one
 movaps xmm1,xmm0
 subss xmm0,dest
 divss xmm1,xmm0
 movss dest,xmm1
ENDM
_batchNet PROC uses ebx esi edi
 local count0:DWORD,batch0:DWORD,nt:DWORD,progress:REAL4
 mov ebx,[ebp+8]
 mov count0,ebx
 .if !_seen
  fldz
  fstp _sumCE
  mov _hitN,0
  xor esi,esi
  .repeat
   mov indices[esi*4],esi
   inc esi
  .until esi==ebx
  .repeat
   lea edx,shState
   call random32
   xor edx,edx
   div esi
   dec esi
   mov eax,indices[esi*4]
   mov ecx,indices[edx*4]
   mov indices[esi*4],ecx
   mov indices[edx*4],eax
  .until esi==1
 .endif
 sub ebx,_seen
 cmp ebx,_cfg[40]
 cmova ebx,_cfg[40]
 mov batch0,ebx
 mov edi,_cfg[80]
 mov nt,edi
 .repeat
  dec edi
  imul esi,edi,WSTEP
  add esi,OFFSET _workers
  mov eax,edi
  imul eax,ebx
  xor edx,edx
  div nt
  add eax,_seen
  mov [esi+WB],eax
  lea eax,[edi+1]
  imul eax,ebx
  xor edx,edx
  div nt
  add eax,_seen
  mov [esi+WE],eax
  .if edi
   push DWORD PTR [esi+WGO]
   call _SetEvent@4
  .else
   ccall _part,esi
  .endif
 .until edi==0
 .repeat
  .if edi
   push -1
   push DWORD PTR [esi+WDONE]
   call _WaitForSingleObject@8
   lea eax,[esi+WG]
   ccall _addRow,OFFSET _workers+WG,eax,_total
  .endif
  fld QWORD PTR [esi+WC]
  fadd _sumCE
  fstp _sumCE
  mov eax,[esi+WH]
  add _hitN,eax
  add esi,WSTEP
  inc edi
 .until edi==nt
 cvtsi2ss xmm0,_seen
 cvtsi2ss xmm1,count0
 divss xmm0,xmm1
 cvtsi2ss xmm1,_epochN
 addss xmm0,xmm1
 cvtsi2ss xmm1,_cfg[44]
 divss xmm0,xmm1
 movss xmm2,one
 mov eax,_cfg[48]
 .if eax==1
  comiss xmm0,halfF
  jb rateDone
  movss xmm2,stepRate
  comiss xmm0,step2
  jb rateDone
  movss xmm2,tenth
 .elseif eax==2
  addss xmm0,xmm0
  movss progress,xmm0
  fld progress
  fchs
  fldl2e
  fmulp st(1),st(0)
  call expTwo
  fstp progress
  movss xmm2,progress
 .elseif eax==3 || eax==4
  .if eax==4
   comiss xmm0,tenth
   jae afterWarm
   mulss xmm0,warmK
   addss xmm0,tenth
   movaps xmm2,xmm0
   jmp rateDone
afterWarm:
   subss xmm0,tenth
   mulss xmm0,pi0
   divss xmm0,nineF
  .else
   mulss xmm0,pi0
  .endif
  movss progress,xmm0
  fld progress
  fcos
  fstp progress
  movss xmm2,progress
  mulss xmm2,cosGain
  addss xmm2,cosBase
 .elseif eax==5
  movss xmm2,lrFactor
 .endif
rateDone:
 cvtsi2ss xmm0,_cfg[36]
 mulss xmm0,rateUnit
 mulss xmm0,xmm2
 movss _eta,xmm0
 movss adamArgs[4],xmm0
 movss xmm0,one
 cvtsi2ss xmm1,ebx
 divss xmm0,xmm1
 movss adamArgs,xmm0
 inc nUpdates
 mov eax,DWORD PTR one
 .if _cfg[32]==2
  biasCorrection adamArgs[8],adamArgs[24]
  biasCorrection adamArgs[16],adamArgs[28]
  mov eax,DWORD PTR tenth
 .endif
 mov DWORD PTR adamArgs[12],eax
 cvtsi2ss xmm0,_cfg[60]
 mulss xmm0,l2Unit
 movss adamArgs[36],xmm0
 movss xmm0,bigClip
 .if _cfg[68]
  cvtsi2ss xmm0,_cfg[68]
 .endif
 movss adamArgs[40],xmm0
 mov _qDirty,1
 ccall _update4,OFFSET _theta,OFFSET _workers+WG,OFFSET _mom,OFFSET _var2,_total,_cfg[32],OFFSET adamArgs
 add _seen,ebx
 ret
_batchNet ENDP
INCLUDE controller.asm
