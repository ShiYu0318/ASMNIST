; One convolution traversal: reduce each bias+dot block immediately.
; WX is one output pixel, WY is optional non-ReLU scratch. During training
; retain only the reverse pass tape (slopes, winners, PReLU preactivation).
.data
ALIGN 16
laneIds DWORD 0,1,2,3
fuseOne REAL4 4 DUP(1.0)
quarter4 REAL4 4 DUP(0.25)
.code
fusePixel MACRO
 LOCAL skipPixel,loop4,activated,avg4,next4,firstMax,storeMax
 mov eax,patchY
 mov edx,patchX
 mov ecx,[ebx+OW]
 and ecx,-2
 cmp eax,ecx
 jae skipPixel
 cmp edx,ecx
 jae skipPixel
 shr ecx,1
 shr eax,1
 shr edx,1
 imul eax,ecx
 add eax,edx
 imul eax,num
 mov edi,dst0
 lea edi,[edi+eax*4]
 mov edx,picks
 lea edx,[edx+eax*4]
 mov winnerPtr,edx
 mov eax,pos0
 imul eax,num
 movd xmm6,eax
 pshufd xmm6,xmm6,0
 paddd xmm6,XMMWORD PTR laneIds
 mov edx,slope0
 lea edx,[edx+eax*4]
 mov tapePtr,edx
 .if _cfg[28]
  lea eax,[esi+WY]
  ccall nonLinear,esi,ebx,vec0,eax,tapePtr,num,DWORD PTR [ebp+12]
  lea eax,[esi+WY]
  mov vec0,eax
  mov eax,pos0
  imul eax,num
  movd xmm6,eax
  pshufd xmm6,xmm6,0
  paddd xmm6,XMMWORD PTR laneIds
 .endif
 mov eax,vec0
 mov edx,winnerPtr
 mov ecx,rowB
 xorps xmm7,xmm7
loop4:
 sub ecx,16
 movups xmm0,[eax+ecx]
 .if !_cfg[28]
  .if DWORD PTR [ebp+12]
   movaps xmm1,xmm7
   cmpltps xmm1,xmm0
   andps xmm1,XMMWORD PTR fuseOne
   push edx
   mov edx,tapePtr
   movups [edx+ecx],xmm1
   pop edx
  .endif
  maxps xmm0,xmm7
 .endif
 cmp DWORD PTR [ebx+PL],1
 je avg4
 .if DWORD PTR [ebp+12]
  movd xmm2,ecx
  psrld xmm2,2
  pshufd xmm2,xmm2,0
  paddd xmm2,xmm6
 .endif
 .if tileId
  movups xmm1,[edi+ecx]
  .if DWORD PTR [ebp+12]
   movups xmm3,[edx+ecx]
   movaps xmm4,xmm0
   cmpltps xmm4,xmm1
   andps xmm3,xmm4
   andnps xmm4,xmm2
   orps xmm3,xmm4
   movaps xmm2,xmm3
  .endif
  maxps xmm1,xmm0
  movaps xmm0,xmm1
 .endif
 .if DWORD PTR [ebp+12]
  movups [edx+ecx],xmm2
 .endif
 jmp next4
avg4:
 .if tileId
  movups xmm1,[edi+ecx]
  addps xmm0,xmm1
  .if tileId==3
   mulps xmm0,XMMWORD PTR quarter4
  .endif
 .endif
next4:
 movups [edi+ecx],xmm0
 test ecx,ecx
 jnz loop4
skipPixel:
ENDM
; First layer: read the 3x3 pixels in place, skipping im2col and bias copy.
; Preserve the two partial sums of linear4 and linearPair.
firstTap MACRO displacement,accum
 movss xmm2,DWORD PTR [eax+displacement]
 shufps xmm2,xmm2,0
 mulps xmm2,[edx]
 addps accum,xmm2
 add edx,ecx
ENDM
firstPixel MACRO
 LOCAL fourMore
 push esi
 mov esi,bias0
 mov ecx,rowB
 mov edi,0
fourMore:
 mov edx,mat
 add edx,edi
 movaps xmm0,[esi+edi]
 xorps xmm1,xmm1
 firstTap 0,xmm0
 firstTap 4,xmm1
 firstTap 8,xmm0
 firstTap 112,xmm1
 firstTap 116,xmm0
 firstTap 120,xmm1
 firstTap 224,xmm0
 firstTap 228,xmm1
 firstTap 232,xmm0
 addps xmm0,xmm1
 mov edx,vec0
 movups [edx+edi],xmm0
 add edi,16
 cmp edi,ecx
 jb fourMore
 pop esi
ENDM
