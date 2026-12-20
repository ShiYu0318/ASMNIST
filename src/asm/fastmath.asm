; SSE2 exp(x) for four lanes. Range reduction x=n*ln(2)+r.
; Split log constant keeps r accurate for large n. Nearest-integer
; conversion assumes default MXCSR. Saturate outside [-87,87].
.data
ALIGN 16
expLo REAL4 4 DUP(-87.0)
expHi REAL4 4 DUP(87.0)
logBase REAL4 4 DUP(1.44269504089)
lnHi REAL4 4 DUP(0.693359375)
lnLo REAL4 4 DUP(-0.00021219444)
p7 REAL4 4 DUP(0.0001984126984)
p6 REAL4 4 DUP(0.001388888889)
p5 REAL4 4 DUP(0.008333333333)
p4 REAL4 4 DUP(0.04166666667)
p3 REAL4 4 DUP(0.1666666667)
p2 REAL4 4 DUP(0.5)
unit4 REAL4 4 DUP(1.0)
gelScale REAL4 4 DUP(1.702)
expBias DWORD 4 DUP(127)
.code
horner MACRO coef
 mulps xmm3,xmm0
 addps xmm3,XMMWORD PTR coef
ENDM
packedExp MACRO
 maxps xmm0,XMMWORD PTR expLo
 minps xmm0,XMMWORD PTR expHi
 movaps xmm1,xmm0
 mulps xmm1,XMMWORD PTR logBase
 cvtps2dq xmm1,xmm1
 cvtdq2ps xmm2,xmm1
 paddd xmm1,XMMWORD PTR expBias
 pslld xmm1,23
 movaps xmm3,xmm2
 mulps xmm2,XMMWORD PTR lnHi
 mulps xmm3,XMMWORD PTR lnLo
 subps xmm0,xmm2
 subps xmm0,xmm3
 movaps xmm3,XMMWORD PTR p7
 horner p6
 horner p5
 horner p4
 horner p3
 horner p2
 horner unit4
 horner unit4
 mulps xmm3,xmm1
ENDM
; Reuse nonLinear's stack frame. The output width is always divisible by four.
packedActivation MACRO
 LOCAL nextUnit,eluPath,haveArg,sigmoidPath,saveUnit
 mov esi,[ebp+16]
 mov edi,[ebp+20]
 mov edx,[ebp+24]
 mov ecx,[ebp+28]
 mov eax,_cfg[28]
nextUnit:
 sub ecx,4
 movups xmm6,[esi+ecx*4]
 xorps xmm7,xmm7
 cmp eax,3
 je eluPath
 movaps xmm5,xmm6
 cmp eax,4
 jne sigmoidPath
 mulps xmm5,XMMWORD PTR gelScale
sigmoidPath:
 subps xmm7,xmm5
 movaps xmm0,xmm7
 jmp haveArg
eluPath:
 movaps xmm0,xmm6
 minps xmm0,xmm7
haveArg:
 packedExp
 movaps xmm4,XMMWORD PTR unit4
 .if eax==3
  subps xmm4,xmm3
  subps xmm7,xmm4
  maxps xmm6,xmm7
 .else
  addps xmm3,xmm4
  movaps xmm0,xmm4
  divps xmm0,xmm3
  mulps xmm6,xmm0
  movaps xmm3,xmm4
  subps xmm3,xmm0
  mulps xmm3,xmm5
  addps xmm3,xmm4
  mulps xmm3,xmm0
 .endif
 movups [edi+ecx*4],xmm6
 movups [edx+ecx*4],xmm3
 test ecx,ecx
 jnz nextUnit
ENDM
