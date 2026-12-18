#include <stdint.h>

static inline uint64_t rdcycle() {
    uint64_t c;
    asm volatile("csrr %0, mcycle" : "=r"(c));
    return c;
}

static inline uint64_t hd256(uint64_t a, uint64_t b) {
    uint64_t result;
    asm volatile(
        ".insn r 0x0B, 0x0, 0x0, %0, %1, %2"
        : "=r"(result) : "r"(a), "r"(b)
    );
    return result;
}

static inline uint64_t scalar_hamming(
        uint64_t a, uint64_t b) {
    uint64_t x = a ^ b;
    uint64_t c = 0;
    while(x) { c += x & 1; x >>= 1; }
    return c;
}

int main() {
    uint64_t a = 0xFFFFFFFFFFFFFFFF;
    uint64_t b = 0x0000000000000000;
    uint64_t c1, c2, c3, c4;

    for(int i = 0; i < 100; i++) {
        scalar_hamming(a, b);
        hd256(a, b);
    }

    c1 = rdcycle();
    volatile uint64_t r1 = scalar_hamming(a, b);
    c2 = rdcycle();

    c3 = rdcycle();
    volatile uint64_t r2 = hd256(a, b);
    c4 = rdcycle();

    if(r1 == r2 && r2 == 64)
        return 0;
    return 1;
}