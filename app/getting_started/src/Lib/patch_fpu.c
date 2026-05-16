#include <stdint.h>

// Definiciones reales de funciones para el Linker
float __aeabi_fadd(float a, float b) { return a + b; }
float __aeabi_fsub(float a, float b) { return a - b; }
float __aeabi_fmul(float a, float b) { return a * b; }
float __aeabi_fdiv(float a, float b) { return a / b; }
int   __aeabi_fcmplt(float a, float b) { return a < b; }
float __aeabi_d2f(double a) { return (float)a; }

// Dummy para el error de errno
int linker_errno;
int * __errno(void) { return &linker_errno; }