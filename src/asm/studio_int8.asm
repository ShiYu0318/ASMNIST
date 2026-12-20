; Symmetric weight-only preparation, one scale per output channel.
; Dynamic signed INT8 activations per layer, padded to DWORD for the
; regular patch gather. PMADDWD computes exact int32 dot products.
.data
ALIGN 16
qAbs DWORD 4 DUP(7fffffffh)
qRange REAL4 127.0
.data?
ALIGN 16
qMatrix BYTE 400000 DUP(?)
qFactor REAL4 400000 DUP(?)
qInput DWORD 16384 DUP(?)
inputUnit REAL4 ?
.code
packStudio PROC uses esi edi ebx
 local stopRow:DWORD,channel0:DWORD,strideQ:DWORD
 mov _qBytes,0
 lea ebx,_layers
 mov eax,_depth
 imul eax,LS
 add eax,ebx
 mov stopRow,eax
 .while ebx<stopRow
  mov edx,[ebx+NC]
  mov strideQ,edx
  mov eax,[ebx+FAN]
  add eax,8
  .if _cfg[28]==2
   lea ecx,[ebx+LS]
   .if ecx<stopRow
    add eax,4
   .endif
  .endif
  imul eax,edx
  add _qBytes,eax
  mov channel0,0
  .repeat
   mov edi,[ebx+BASE0]
   add edi,channel0
   mov esi,edi
   mov ecx,[ebx+FAN]
   xorps xmm1,xmm1
maxColumn:
   movss xmm0,_theta[esi*4]
   andps xmm0,XMMWORD PTR qAbs
   maxss xmm1,xmm0
   add esi,edx
   dec ecx
   jnz maxColumn
   maxss xmm1,minP
   divss xmm1,qRange
   movss qFactor[esi*4],xmm1
   mov ecx,[ebx+FAN]
encodeColumn:
   movss xmm0,_theta[edi*4]
   divss xmm0,xmm1
   cvtss2si eax,xmm0
   mov qMatrix[edi],al
   add edi,edx
   dec ecx
   jnz encodeColumn
   inc channel0
  .until channel0==edx
  ; ReLU inputs are nonnegative. Interleave row pairs once for PMADDUBSW.
  .if !_cfg[28] && (_caps & 1) && !(DWORD PTR [ebx+NC] & 7) && !(DWORD PTR [ebx+FAN] & 1)
   mov esi,[ebx+BASE0]
   add esi,OFFSET qMatrix
   mov ecx,[ebx+FAN]
   shr ecx,1
   .repeat
    xor edi,edi
    .repeat
     movq xmm0,QWORD PTR [esi+edi]
     lea eax,[esi+edx]
     movq xmm1,QWORD PTR [eax+edi]
     punpcklbw xmm0,xmm1
     movdqu XMMWORD PTR qInput[edi*2],xmm0
     add edi,8
    .until edi==edx
    xor edi,edi
    .repeat
     movdqu xmm0,XMMWORD PTR qInput[edi*2]
     movdqu [esi+edi*2],xmm0
     add edi,8
    .until edi==edx
    lea esi,[esi+edx*2]
    dec ecx
   .until zero?
  .endif
  add ebx,LS
 .endw
 mov _qDirty,0
 ret
packStudio ENDP

quantSource PROC uses edi esi
 local dummyQ:DWORD
 mov esi,[ebp+8]
 mov ecx,[ebp+12]
 xorps xmm1,xmm1
maxSource:
 sub ecx,4
 movups xmm0,[esi+ecx*4]
 andps xmm0,XMMWORD PTR qAbs
 maxps xmm1,xmm0
 jnz maxSource
 movhlps xmm0,xmm1
 maxps xmm1,xmm0
 pshufd xmm0,xmm1,55h
 maxss xmm1,xmm0
 maxss xmm1,minP
 divss xmm1,qRange
 movss inputUnit,xmm1
 shufps xmm1,xmm1,0
 pcmpeqd xmm2,xmm2
 psrld xmm2,16
 mov ecx,[ebp+12]
sourceLoop:
 sub ecx,4
 movups xmm0,[esi+ecx*4]
 divps xmm0,xmm1
 cvtps2dq xmm0,xmm0
 pand xmm0,xmm2
 movaps XMMWORD PTR qInput[ecx*4],xmm0
 jnz sourceLoop
 ret
quantSource ENDP

; qLinear(patch, dest, layer). Four channels per inner product.
qLinear PROC uses ebx esi edi
 local widthQ:DWORD,fanQ:DWORD,baseQ:DWORD
 mov ebx,[ebp+16]
 mov eax,[ebx+NC]
 mov widthQ,eax
 mov ecx,[ebx+FAN]
 mov fanQ,ecx
 mov eax,[ebx+BASE0]
 mov baseQ,eax
 mov edi,[ebp+12]
 pxor xmm7,xmm7
 movss xmm6,inputUnit
 shufps xmm6,xmm6,0
 .if !_cfg[28] && (_caps & 1) && !(widthQ & 7) && !(fanQ & 1)
  ; Each paired sum is bounded by 2*127*127, below signed word saturation.
  xor ebx,ebx
  .repeat
   mov esi,[ebp+8]
   mov edx,baseQ
   lea edx,qMatrix[edx+ebx*2]
   mov ecx,fanQ
   mov eax,widthQ
   pxor xmm3,xmm3
   pxor xmm4,xmm4
pairQuantTap:
   movd xmm0,DWORD PTR [esi]
   movd xmm1,DWORD PTR [esi+4]
   punpcklbw xmm0,xmm1
   pshuflw xmm0,xmm0,0
   punpcklqdq xmm0,xmm0
   movdqu xmm2,[edx]
   pmaddubsw xmm0,xmm2
   movdqa xmm1,xmm0
   psraw xmm1,15
   movdqa xmm2,xmm0
   punpcklwd xmm0,xmm1
   punpckhwd xmm2,xmm1
   paddd xmm3,xmm0
   paddd xmm4,xmm2
   add esi,8
   lea edx,[edx+eax*2]
   sub ecx,2
   jnz pairQuantTap
   sub edx,OFFSET qMatrix
   sub edx,ebx
   cvtdq2ps xmm3,xmm3
   cvtdq2ps xmm4,xmm4
   movaps xmm1,XMMWORD PTR qFactor[edx*4]
   movaps xmm2,XMMWORD PTR qFactor[edx*4+16]
   mulps xmm1,xmm6
   mulps xmm2,xmm6
   mulps xmm3,xmm1
   mulps xmm4,xmm2
   addps xmm3,XMMWORD PTR _theta[edx*4]
   addps xmm4,XMMWORD PTR _theta[edx*4+16]
   movups [edi+ebx*4],xmm3
   movups [edi+ebx*4+16],xmm4
   add ebx,8
  .until ebx==widthQ
  ret
 .endif
 xor ebx,ebx
qOutLoop:
 mov esi,[ebp+8]
 mov edx,baseQ
 add edx,ebx
 mov ecx,fanQ
 mov eax,widthQ
 pxor xmm3,xmm3
qDotLoop:
 movd xmm0,DWORD PTR qMatrix[edx]
 punpcklbw xmm0,xmm0
 psraw xmm0,8
 punpcklwd xmm0,xmm7
 movd xmm1,DWORD PTR [esi]
 pshufd xmm1,xmm1,0
 pmaddwd xmm0,xmm1
 paddd xmm3,xmm0
 add edx,eax
 add esi,4
 dec ecx
 jnz qDotLoop
 cvtdq2ps xmm3,xmm3
 movaps xmm2,XMMWORD PTR qFactor[edx*4]
 mulps xmm2,xmm6
 mulps xmm3,xmm2
 addps xmm3,XMMWORD PTR _theta[edx*4]
 movups [edi+ebx*4],xmm3
 add ebx,4
 cmp ebx,eax
 jb qOutLoop
 ret
qLinear ENDP

; Decode the actual packed coefficient for the live kernel view. The
; quantizer must have run for the current checkpoint before calling.
PUBLIC _displayQ
_displayQ PROC uses ebx esi edi
 local tmpQ:DWORD
 mov ebx,[ebp+8]
 mov esi,[ebp+12]
 mov edi,[ebp+16]
 mov eax,esi
 .if !_cfg[28] && (_caps & 1) && !(DWORD PTR [ebx+NC] & 7) && !(DWORD PTR [ebx+FAN] & 1)
  and eax,-2
  imul eax,[ebx+NC]
  and esi,1
  add eax,esi
  lea eax,[eax+edi*2]
 .else
  imul eax,[ebx+NC]
  add eax,edi
 .endif
 add eax,[ebx+BASE0]
 movsx eax,qMatrix[eax]
 mov tmpQ,eax
 mov edx,[ebx+ALPH]
 sub edx,[ebx+NC]
 add edx,edi
 fild tmpQ
 fmul qFactor[edx*4]
 ret
_displayQ ENDP
