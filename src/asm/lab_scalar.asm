; Reference path for the configurable model. Four independent scalar dots,
; accumulating odd/even taps separately to match linear4 and linearPair.
labLinear PROC uses esi edi ebx
 local stride0:DWORD
 mov ebx,[ebp+24]
 mov stride0,ebx
 xor ebx,ebx
 .repeat
  mov esi,[ebp+8]
  mov edi,[ebp+12]
  add edi,ebx
  mov edx,[ebp+16]
  mov ecx,[ebp+20]
  movss xmm0,DWORD PTR [edx+ebx]
  xorps xmm1,xmm1
  .repeat
   movss xmm2,DWORD PTR [esi]
   mulss xmm2,DWORD PTR [edi]
   addss xmm0,xmm2
   dec ecx
   jz labSum
   add edi,stride0
   movss xmm2,DWORD PTR [esi+4]
   mulss xmm2,DWORD PTR [edi]
   addss xmm1,xmm2
   add esi,8
   add edi,stride0
   dec ecx
  .until zero?
labSum:
  addss xmm0,xmm1
  movss DWORD PTR [edx+ebx],xmm0
  add ebx,4
 .until ebx==16
 ret
labLinear ENDP
