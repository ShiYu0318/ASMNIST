.data
whiteF REAL4 255.0
centerF REAL4 13.5
angF REAL4 0.32
angH REAL4 0.16
sizeF REAL4 0.2
nineF REAL4 0.9
shearF REAL4 0.24
shearH REAL4 0.12
waveF REAL4 0.35
phaseF REAL4 6.28
ampF REAL4 0.6
noiseF REAL4 0.06
.code
; Bilinear gather from 64x64 zero-padded image centered at (18,18).
; XMM0/XMM1 coordinates, EBX padded origin, result XMM0.
bilinear PROC
 ; Degenerate near-horizontal strokes can produce a large deskew factor.
 movd eax,xmm0
 and eax,7fffffffh
 cmp eax,42200000h
 jb insidePad
 xorps xmm0,xmm0
 ret
insidePad:
 movd eax,xmm0
 cmp eax,0bf800000h
 jb validCoord
 xorps xmm0,xmm0
 ret
validCoord:
 cvttss2si eax,xmm0
 cvttss2si ecx,xmm1
 cvtsi2ss xmm2,eax
 cvtsi2ss xmm3,ecx
 comiss xmm0,xmm2
 sbb eax,0
 comiss xmm1,xmm3
 sbb ecx,0
 cvtsi2ss xmm2,eax
 cvtsi2ss xmm3,ecx
 subss xmm0,xmm2
 subss xmm1,xmm3
 shl ecx,6
 add eax,ecx
 movss xmm2,one
 movss xmm3,one
 subss xmm2,xmm0
 subss xmm3,xmm1
 movss xmm4,DWORD PTR [ebx+eax*4]
 movss xmm5,DWORD PTR [ebx+eax*4+256]
 mulss xmm4,xmm2
 mulss xmm5,xmm2
 movaps xmm2,xmm0
 mulss xmm2,DWORD PTR [ebx+eax*4+4]
 mulss xmm0,DWORD PTR [ebx+eax*4+260]
 addss xmm4,xmm2
 addss xmm0,xmm5
 mulss xmm4,xmm3
 mulss xmm0,xmm1
 addss xmm0,xmm4
 ret
bilinear ENDP
sampleAt MACRO xop,yop,amt
 movss xmm0,u0
 movss xmm1,v0
 xop xmm0,amt
 yop xmm1,amt
 call bilinear
ENDM
_transform PROC uses esi edi ebx
 local shiftX:REAL4,shiftY:REAL4,skew:REAL4,angle0:REAL4,scale0:REAL4
 local waveX[28]:REAL10,waveY[28]:REAL10
 local phase0:REAL4,thick:REAL4,c0:REAL4,s0:REAL4,u0:REAL4,v0:REAL4
 local xx:DWORD,yy:DWORD,kind:DWORD,mass:DWORD,mx:DWORD,my:DWORD,mxy:DWORD,myy:DWORD
 local int0:DWORD
 mov edi,[ebp+8]
 mov esi,[ebp+12]
 mov eax,[ebp+16]
 mov kind,eax
 .if !eax && !DWORD PTR [ebp+24]
  xor ecx,ecx
  xorps xmm2,xmm2
  movss xmm1,whiteF
  shufps xmm1,xmm1,0
  .repeat
   movd xmm0,DWORD PTR [esi+ecx]
   punpcklbw xmm0,xmm2
   punpcklwd xmm0,xmm2
   cvtdq2ps xmm0,xmm0
   divps xmm0,xmm1
   movups [edi+ecx*4],xmm0
   add ecx,4
  .until ecx==784
  ret
 .endif
 ; Probe stack a page at a time for per-worker scratch.
 mov ecx,4
 .repeat
  sub esp,4096
  mov DWORD PTR [esp],0
  dec ecx
 .until zero?
 mov ebx,esp
 zeroBuf ebx,4096
 add ebx,18*260
 mov mass,eax
 mov mx,eax
 mov my,eax
 mov mxy,eax
 mov myy,eax
 mov yy,eax
 mov edx,ebx
 .repeat
  xor ecx,ecx
  .repeat
   movzx eax,BYTE PTR [esi]
   cvtsi2ss xmm0,eax
   divss xmm0,whiteF
   movss DWORD PTR [edx+ecx*4],xmm0
   .if kind==4
    add mass,eax
    mov int0,eax
    imul eax,ecx
    add mx,eax
    imul eax,yy
    add mxy,eax
    mov eax,int0
    imul eax,yy
    add my,eax
    imul eax,yy
    add myy,eax
   .endif
   inc esi
   inc ecx
  .until ecx==28
  add edx,256
  inc yy
 .until yy==28
 fild DWORD PTR [ebp+24]
 fstp shiftX
 fldz
 fst shiftY
 fst angle0
 fstp skew
 fld1
 fstp scale0
 .if kind==4
  fild mass
  fimul myy
  fild my
  fimul my
  fsubp st(1),st(0)
  fld1
  fcomip st(0),st(1)
  jae noShear
  fild mass
  fimul mxy
  fild mx
  fimul my
  fsubp st(1),st(0)
  fdivrp st(1),st(0)
  fstp skew
  jmp shearDone
noShear:
  fstp st(0)
shearDone:
 .elseif kind
  mov edx,[ebp+20]
  call uniform32
  mulss xmm0,fourF
  subss xmm0,twoF
  movss shiftX,xmm0
  call uniform32
  mulss xmm0,fourF
  subss xmm0,twoF
  movss shiftY,xmm0
  .if kind>=2
   call uniform32
   mulss xmm0,angF
   subss xmm0,angH
   movss angle0,xmm0
   call uniform32
   mulss xmm0,sizeF
   addss xmm0,nineF
   movss scale0,xmm0
   call uniform32
   mulss xmm0,shearF
   subss xmm0,shearH
   movss skew,xmm0
  .endif
  .if kind==3
   call uniform32
   mulss xmm0,phaseF
   movss phase0,xmm0
   call uniform32
   subss xmm0,halfF
   movss thick,xmm0
  .endif
 .endif
 fld angle0
 fsincos
 fstp c0
 fstp s0
 movss xmm0,c0
 mulss xmm0,scale0
 movss c0,xmm0
 movss xmm0,s0
 mulss xmm0,scale0
 movss s0,xmm0
 ; The wave only depends on one axis. Preserve x87 intermediate precision.
 .if kind==3
  mov xx,0
  xor eax,eax
  .repeat
   fild xx
   fsub centerF
   fmul waveF
   fadd phase0
   fsincos
   fmul ampF
   fstp waveX[eax]
   fmul ampF
   fstp waveY[eax]
   add eax,10
   inc xx
  .until xx==28
 .endif
 mov yy,0
 .repeat
  mov xx,0
  .repeat
   cvtsi2ss xmm2,xx
   cvtsi2ss xmm3,yy
   subss xmm2,centerF
   subss xmm3,centerF
   movss xmm0,c0
   mulss xmm0,xmm2
   movss xmm1,skew
   subss xmm1,s0
   mulss xmm1,xmm3
   addss xmm0,xmm1
   addss xmm0,centerF
   addss xmm0,shiftX
   movss xmm1,s0
   mulss xmm1,xmm2
   mulss xmm3,c0
   addss xmm1,xmm3
   addss xmm1,centerF
   addss xmm1,shiftY
   movss u0,xmm0
   movss v0,xmm1
   .if kind==3
    imul eax,yy,10
    fld waveY[eax]
    fadd u0
    fstp u0
    imul eax,xx,10
    fld waveX[eax]
    fadd v0
    fstp v0
    movss xmm0,u0
    movss xmm1,v0
    call bilinear
    movaps xmm6,xmm0
    movss xmm0,u0
    addss xmm0,one
    movss xmm1,v0
    call bilinear
    movaps xmm7,xmm0
    movss xmm0,u0
    subss xmm0,one
    movss xmm1,v0
    call bilinear
    xorps xmm1,xmm1
    comiss xmm1,thick
    jae thinner
    maxss xmm7,xmm0
    maxss xmm7,xmm6
    movss xmm1,thick
    jmp mixThickness
thinner:
    minss xmm7,xmm0
    minss xmm7,xmm6
    subss xmm1,thick
mixThickness:
    subss xmm7,xmm6
    mulss xmm7,xmm1
    mov edx,[ebp+20]
    call uniform32
    subss xmm0,halfF
    mulss xmm0,noiseF
    addss xmm0,xmm7
    addss xmm0,xmm6
   .elseif kind==4
    sampleAt subss,subss,quarter
    movaps xmm6,xmm0
    sampleAt addss,subss,quarter
    addss xmm6,xmm0
    sampleAt subss,addss,quarter
    addss xmm6,xmm0
    sampleAt addss,addss,quarter
    addss xmm0,xmm6
    mulss xmm0,quarter
   .else
    call bilinear
   .endif
   xorps xmm1,xmm1
   maxss xmm0,xmm1
   minss xmm0,one
   movss DWORD PTR [edi],xmm0
   add edi,4
   inc xx
  .until xx==28
  inc yy
 .until yy==28
 add esp,16384
 ret
_transform ENDP

; Convert 280x280 GUI ink to intensity-centered 28x28 bytes.
PUBLIC _normalizeInk
.data
fitWidth REAL4 20.0
originF REAL4 14.0
.code
_normalizeInk PROC uses esi edi ebx
 local pix[784]:REAL4,xmin:DWORD,xmax:DWORD,ymin:DWORD,ymax:DWORD
 lea eax,pix
 zeroBuf eax,784
 zeroBuf DWORD PTR [ebp+12],196
 mov xmin,280
 mov ymin,280
 mov xmax,0
 mov ymax,0
 xorps xmm0,xmm0
 xorps xmm1,xmm1
 xorps xmm2,xmm2
 mov esi,[ebp+8]
 xor ebx,ebx
 .repeat
  xor edi,edi
  .repeat
   .if BYTE PTR [esi]
    .if edi<xmin
     mov xmin,edi
    .endif
    .if edi>xmax
     mov xmax,edi
    .endif
    .if ebx<ymin
     mov ymin,ebx
    .endif
    mov ymax,ebx
    addss xmm0,one
    cvtsi2ss xmm3,edi
    cvtsi2ss xmm4,ebx
    addss xmm1,xmm3
    addss xmm2,xmm4
   .endif
   inc esi
   inc edi
  .until edi==280
  inc ebx
 .until ebx==280
 .if xmin==280
  ret
 .endif
 divss xmm1,xmm0
 divss xmm2,xmm0
 mov eax,xmax
 sub eax,xmin
 mov ecx,ymax
 sub ecx,ymin
 cmp eax,ecx
 cmovb eax,ecx
 inc eax
 cvtsi2ss xmm3,eax
 movss xmm0,fitWidth
 divss xmm0,xmm3
 movss xmm5,whiteF
 mulss xmm5,xmm0
 mulss xmm5,xmm0
 mov esi,[ebp+8]
 xor ebx,ebx
 .repeat
  xor edi,edi
  .repeat
   .if BYTE PTR [esi]
    cvtsi2ss xmm3,edi
    cvtsi2ss xmm4,ebx
    subss xmm3,xmm1
    subss xmm4,xmm2
    mulss xmm3,xmm0
    mulss xmm4,xmm0
    addss xmm3,originF
    addss xmm4,originF
    movd eax,xmm3
    movd edx,xmm4
    or eax,edx
    js skipInk
    cvttss2si eax,xmm3
    cvttss2si edx,xmm4
    .if eax<28 && edx<28
     imul edx,28
     add eax,edx
     movss xmm3,pix[eax*4]
     addss xmm3,xmm5
     movss pix[eax*4],xmm3
    .endif
   .endif
skipInk:
   inc esi
   inc edi
  .until edi==280
  inc ebx
 .until ebx==280
 mov edi,[ebp+12]
 xor ecx,ecx
 .repeat
  movss xmm0,pix[ecx*4]
  minss xmm0,whiteF
  cvttss2si eax,xmm0
  mov [edi+ecx],al
  inc ecx
 .until ecx==784
 ret
_normalizeInk ENDP
