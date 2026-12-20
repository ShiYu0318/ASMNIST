; Worker lifetime, timing, epoch boundaries and experiment runner.
EXTERN _CreateThread@24:PROC,_CreateEventA@16:PROC,_CloseHandle@4:PROC
EXTERN _QueryPerformanceCounter@4:PROC,_QueryPerformanceFrequency@4:PROC
EXTERN _presets:DWORD,_validN:DWORD,_validHits:DWORD
EXTERN _recordFrame:PROC,_recordPoint:PROC,_recordRun:PROC
PUBLIC _startPool,_stamp,_timedBatch,_validateSlice,_finishEpoch,_runStudy
.data?
freq0 QWORD ?
bestCfg DWORD 22 DUP(?)
evalTime REAL8 ?
.code
workerLoop PROC
 mov esi,[esp+4]
workerAgain:
 push -1
 push DWORD PTR [esi+WGO]
 call _WaitForSingleObject@8
 ccall _part,esi
 push DWORD PTR [esi+WDONE]
 call _SetEvent@4
 jmp workerAgain
workerLoop ENDP
_startPool PROC uses esi edi
 call _cpuCaps
 mov _caps,eax
 push OFFSET freq0
 call _QueryPerformanceFrequency@4
 lea esi,_workers[WSTEP]
 mov edi,3
 .repeat
  REPT 2
   push 0
   push 0
   push 0
   push 0
   call _CreateEventA@16
   test eax,eax
   jz poolFail
   mov [esi+WGO],eax
   add esi,4
  ENDM
  sub esi,8
  push 0
  push 0
  push esi
  push OFFSET workerLoop
  push 0
  push 0
  call _CreateThread@24
  test eax,eax
  jz poolFail
  push eax
  call _CloseHandle@4
  add esi,WSTEP
  dec edi
 .until zero?
 mov eax,1
poolFail:
 ret
_startPool ENDP
_stamp PROC
 sub esp,8
 push esp
 call _QueryPerformanceCounter@4
 fild QWORD PTR [esp]
 fild freq0
 fdivp st(1),st(0)
 add esp,8
 ret
_stamp ENDP
_timedBatch PROC
 local t0:REAL8
 call _stamp
 fstp t0
 ccall _batchNet,DWORD PTR [ebp+8]
 call _stamp
 fsub t0
 fadd _elapsed
 fstp _elapsed
 ret
_timedBatch ENDP
_validateSlice PROC uses esi edi
 push _intMode
 mov _intMode,0
 mov edi,80
 .while _validN<5000 && edi
  mov esi,_validN
  add esi,55000
  imul eax,esi,784
  add eax,OFFSET _images
  ccall _classifyNet,eax,0
  .if al==_labels[esi]
   inc _validHits
  .endif
  inc _validN
  dec edi
 .endw
 .if _validN==5000
  ccall _validation,_validHits
 .endif
 pop _intMode
 ret
_validateSlice ENDP
_finishEpoch PROC uses esi edi
 mov eax,_epochN
 inc eax
 mov ecx,_cfg[76]
 .if eax>=_cfg[44] || (ecx && ecx<=_waitN)
  .if ecx || _cfg[48]==5
   mov _qDirty,1
   lea esi,_bestW
   lea edi,_theta
   mov ecx,_total
   rep movsd
  .endif
  mov eax,1
 .else
  mov _epochN,eax
  xor eax,eax
  mov _seen,eax
  mov _validN,eax
  mov _validHits,eax
 .endif
 ret
_finishEpoch ENDP

; Configuration IDs match the CSV row labels. Default Tiny/Adam.
trialConfig PROC uses esi edi
 lea esi,_presets
 lea edi,_cfg
 mov ecx,22
 rep movsd
 mov _cfg[44],2
 mov _cfg[40],64
 mov _cfg[80],2
 mov _cfg[84],1
 mov _cfg[48],3
 mov _cfg[32],2
 mov _cfg[36],2
 mov eax,ebx
 .if ebx==0
  mov _cfg[32],0
  mov _cfg[36],50
 .elseif ebx==1
  mov _cfg[32],1
  mov _cfg[36],10
 .elseif ebx>=3 && ebx<=5
  sub eax,2
  mov _cfg[72],eax
 .elseif ebx==6
  mov _cfg[28],1
 .elseif ebx==7
  mov _cfg[28],5
 .elseif ebx==8 || ebx==9
  sub eax,8
  mov _cfg[84],eax
  mov _cfg[80],1
 .elseif ebx==10 || ebx==11
  sub eax,9
  imul eax,88
  lea esi,_presets[eax]
  lea edi,_cfg
  mov ecx,22
  rep movsd
  mov _cfg[44],2
 .elseif ebx>=12 && ebx<=14
  sub eax,10
  mov _cfg[28],eax
 .elseif ebx==15 || ebx==16
  sub eax,14
  mov _cfg[48],eax
 .elseif ebx==17
  mov _cfg[48],4
 .elseif ebx>=18 && ebx<=20
  sub eax,17
  mov _cfg[52],eax
 .elseif ebx==21
  mov _cfg[16],2
 .elseif ebx==22
  mov _cfg[60],1
 .elseif ebx==23
  mov _cfg[64],5
 .elseif ebx==24
  mov _cfg[68],1
 .elseif ebx==25
  mov _cfg[80],4
 .elseif ebx==26
  lea esi,bestCfg
  lea edi,_cfg
  mov ecx,22
  rep movsd
  mov _cfg[44],8
 .endif
 call _resetNet
 ret
trialConfig ENDP
_runStudy PROC uses esi edi ebx
 local high0:DWORD,n0:DWORD,m0:DWORD,final0:DWORD,tick0:DWORD,mode0:DWORD,nh:DWORD
 mov high0,-1
 xor ebx,ebx
 .while ebx<27
  call trialConfig
  mov n0,6000
  mov m0,2000
  mov final0,0
  .if ebx==26
   mov n0,60000
   mov m0,10000
   mov final0,1
   ccall _recordFrame,0
   test eax,eax
   jz studyError
  .endif
  .while 1
   mov tick0,1
   .while 1
    ccall _timedBatch,n0
    mov eax,_seen
    imul eax,50
    mov ecx,tick0
    imul ecx,n0
    .if final0 && eax>=ecx
     call _recordPoint
     inc tick0
    .endif
    mov eax,_seen
    .break .if eax>=n0
   .endw
   mov eax,_epochN
   inc eax
   .if final0
    ccall _recordFrame,eax
    test eax,eax
    jz studyError
   .endif
   mov mode0,0
   mov eax,_epochN
   inc eax
   .if final0 && eax<_cfg[44]
    ccall _recordRun,29,n0,0,0,OFFSET evalTime
   .else
    .repeat
     call _stamp
     fstp evalTime
     ccall _scoreNet,final0,m0,mode0
     mov nh,eax
     call _stamp
     fsub evalTime
     fstp evalTime
     mov eax,ebx
     add eax,mode0
     ccall _recordRun,eax,n0,m0,nh,OFFSET evalTime
     mov eax,nh
     .if !final0 && _epochN==1 && SDWORD PTR eax>high0
      mov high0,eax
      lea esi,_cfg
      lea edi,bestCfg
      mov ecx,22
      rep movsd
     .endif
     inc mode0
    .until !final0 || mode0==3
   .endif
   call _finishEpoch
   .break .if eax
  .endw
  inc ebx
 .endw
 xor eax,eax
 ret
studyError:
 mov eax,1
 ret
_runStudy ENDP
PUBLIC _checkNet
EXTERN _reportGradient:PROC
.data
eps0 REAL4 0.0002
absTol REAL4 0.005
relTol REAL4 0.03
.code
_checkNet PROC uses esi edi ebx
 local ok0:DWORD,orig:REAL4,plusLoss:REAL8,approx:REAL8,actual:REAL8
 mov ok0,1
 zeroBuf OFFSET _workers+WG,_total
 xor edi,edi
 lea edx,_workers[WR]
 .repeat
  call uniform32
  movss _workers[WA+edi*4],xmm0
  inc edi
 .until edi==784
 ccall _forwardNet,OFFSET _workers,1
 ccall _backwardNet,OFFSET _workers,3
 xor ebx,ebx
 .while ebx<_depth
  imul esi,ebx,LS
  mov edi,_layers[esi+BASE0]
  mov edx,_layers[esi+ALPH]
  sub edx,_layers[esi+NC]
  mov ecx,edi
  xor eax,eax
  .while ecx<edx
   mov esi,_workers[WG+ecx*4]
   and esi,7fffffffh
   cmp esi,eax
   cmova edi,ecx
   cmova eax,esi
   inc ecx
  .endw
  mov esi,_depth
  mov esi,_plane[esi*4]
  movss xmm0,_theta[edi*4]
  movss orig,xmm0
  addss xmm0,eps0
  movss _theta[edi*4],xmm0
  ccall _forwardNet,OFFSET _workers,1
  fldln2
  fld DWORD PTR _workers[WA+esi+12]
  fyl2x
  fstp plusLoss
  movss xmm0,orig
  subss xmm0,eps0
  movss _theta[edi*4],xmm0
  ccall _forwardNet,OFFSET _workers,1
  fld orig
  fstp _theta[edi*4]
  fldln2
  fld DWORD PTR _workers[WA+esi+12]
  fyl2x
  fsub plusLoss
  fmul halfF
  fdiv eps0
  fstp approx
  fld DWORD PTR _workers[WG+edi*4]
  fstp actual
  fld approx
  fsub actual
  fabs
  fld approx
  fabs
  fmul relTol
  fadd absTol
  fcomip st(0),st(1)
  fstp st(0)
  ja gradPassed
  mov ok0,0
gradPassed:
  lea eax,actual
  lea edx,approx
  ccall _reportGradient,ebx,eax,edx
  inc ebx
 .endw
 mov eax,ok0
 ret
_checkNet ENDP

; CLI-only numerical regression. Compare packed output and slope to x87
; over 16384 equally spaced inputs. The preview worker is idle here.
PUBLIC _checkPacked
.data
gridStep REAL4 0.001953125
tolerance REAL4 0.000004
.code
_checkPacked PROC uses esi edi ebx
 local savedAct:DWORD
 mov eax,_cfg[28]
 mov savedAct,eax
 mov eax,[ebp+8]
 mov _cfg[28],eax
 xor ecx,ecx
 .repeat
  lea eax,[ecx-8192]
  cvtsi2ss xmm0,eax
  mulss xmm0,gridStep
  movss _preview[WA+ecx*4],xmm0
  inc ecx
 .until ecx==16384
 ccall nonLinear,OFFSET _preview,OFFSET _layers,OFFSET _preview+WA,OFFSET _preview+WD,OFFSET _preview+WS,16384,-1
 ccall nonLinear,OFFSET _preview,OFFSET _layers,OFFSET _preview+WA,OFFSET _preview+WD+STRD,OFFSET _preview+WS+STRD,16384,0
 mov edi,[ebp+12]
 xor ebx,ebx
 IRP field,<WD,WS>
  xor ecx,ecx
  xor edx,edx
  .repeat
   movss xmm0,_preview[field+ecx*4]
   subss xmm0,_preview[field+STRD+ecx*4]
   movd eax,xmm0
   and eax,7fffffffh
   cmp eax,edx
   cmova edx,eax
   inc ecx
  .until ecx==16384
  mov [edi],edx
  add edi,4
  cmp edx,DWORD PTR tolerance
  jbe @F
  inc ebx
@@:
 ENDM
 mov eax,savedAct
 mov _cfg[28],eax
 mov eax,ebx
 ret
_checkPacked ENDP
