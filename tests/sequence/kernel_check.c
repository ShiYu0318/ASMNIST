// Native 32-bit check of the MASM kernels: the exact instruction stream of src/asm/ctc.asm
// is translated to GNU as syntax and compared with the C reference.
//   python3 tests/sequence/masm2gas.py src/asm/ctc.asm ctc.s
//   cc -m32 -O2 -msse2 -mfpmath=sse -no-pie tests/sequence/kernel_check.c ctc.s -lm -o kernel_check
#include "../../src/sequence/ctc_verify.h"
int main(void){return ctcKernelCheck()!=0;}
