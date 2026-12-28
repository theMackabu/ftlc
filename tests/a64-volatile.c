// AArch64 volatile loads use their allocated registers. Keep both integer
// and floating-point arguments live across the loads, including a pointer.
#include <stdint.h>

struct fields {
    int8_t byte;
    uint16_t half;
    int32_t word;
    uint64_t wide;
    float single;
    double real;
    int *ptr;
};

__attribute__((noinline))
static int check(volatile struct fields *p, int a, int b, float x, double y) {
    int *v = p->ptr;
    (void)p->word;
    if (p->byte + a != -119 || p->half + b != 65003) return 1;
    if (p->word != -70000 || p->wide != UINT64_C(0xfedcba9876543210)) return 2;
    if (p->single + x != 4.75f || p->real + y != -3.125) return 3;
    return *v != a + b;
}

int main(int argc, char **argv) {
    (void)argv;
    int value = 4;
    volatile struct fields f = {-120, 65000, -70000, UINT64_C(0xfedcba9876543210), 3.75f, -4.125, &value};
    int r = check(&f, argc, argc + 2, (float)argc, (double)argc);
    if (r) return r;
    f.byte = -119;
    return check(&f, argc, argc + 2, (float)argc, (double)argc) != 1;
}
