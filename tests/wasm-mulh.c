// Compile the same source with WASI compilers hosted on arm64 and x86-64.
// Compare the module bytes at -O0 and execute each module. Volatile inputs
// keep both multiply-high operations in the generated program.
#include <stdint.h>

static volatile uint64_t inputs[] = {0, 1, 0xffffffffULL, 0x100000000ULL, 0x8000000000000000ULL,
                                     0x7fffffffffffffffULL, 0xffffffffffffffffULL, 0x12345678fedcba98ULL};

// Accumulate partial products one bit at a time, separately from the
// compiler's decomposition into 32-bit pieces.
static uint64_t high(uint64_t x, uint64_t y) {
    uint64_t result = 0, lo = 0;
    for (int i = 0; i < 64; ++i) {
        if ((y >> i) & 1) {
            uint64_t add = x << i;
            lo += add;
            result += lo < add;
            if (i) result += x >> (64 - i);
        }
    }
    return result;
}

int main(void) {
    unsigned count = sizeof inputs / sizeof inputs[0];
    for (unsigned i = 0; i < count; ++i) {
        for (unsigned j = 0; j < count; ++j) {
            uint64_t a = inputs[i], b = inputs[j];
            uint64_t h = high(a, b);
            if (__builtin_ftl_mulhi_u64(a, b) != h) return 1;
            if (a >> 63) h -= b;
            if (b >> 63) h -= a;
            if ((uint64_t)__builtin_ftl_mulhi_s64((int64_t)a, (int64_t)b) != h) return 2;
        }
    }
    return 0;
}
