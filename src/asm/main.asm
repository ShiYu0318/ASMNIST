.686
.xmm
.model flat
; Configurable CNN. Cdecl model API and Irvine32 console output.
EXTERN _WriteString@0:PROC
EXTERN _Crlf@0:PROC
.data
one REAL4 1.0
quarter REAL4 0.25
.code
PUBLIC _announce
_announce PROC
    mov edx,[esp+4]
    call _WriteString@0
    call _Crlf@0
    ret
_announce ENDP

INCLUDE engine.asm
INCLUDE studio32.asm
INCLUDE ctc.asm
END
