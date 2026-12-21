@echo off
setlocal
cd /d "%~dp0"
rem Use Visual Studio x86 Native Tools Command Prompt.
ml /nologo /c /Cp /coff /I src\asm /Fomain.obj src\asm\main.asm
if errorlevel 1 exit /b 1
cl /utf-8 /nologo /std:c11 /O2 /MT /Fogui.obj src\gui.c main.obj lib\Irvine32.lib user32.lib gdi32.lib winmm.lib kernel32.lib /Fe:ASMNIST.exe /link /MACHINE:X86 /SAFESEH:NO
