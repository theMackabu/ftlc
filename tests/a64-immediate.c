// Compile on an AArch64 backend at -O0 with a UBSan-built compiler.
// The subtraction must fall back to a register operand before the
// compiler tries to negate the signed representation of the constant.
#include <stdint.h>

static uint64_t subtract_top_bit(uint64_t x) {
    return x - UINT64_C(0x8000000000000000);
}

int main(int argc, char **argv) {
    (void)argv;
    const uint64_t top = UINT64_C(1) << 63;
    uint64_t x = (uint64_t)argc;
    if (subtract_top_bit(x) != (x ^ top)) return 1;
    if (subtract_top_bit(x | top) != x) return 2;
    return 0;
}
