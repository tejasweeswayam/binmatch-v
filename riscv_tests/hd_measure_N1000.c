#include <stdint.h>

static inline uint64_t rdcycle(void) {
    uint64_t c;
    asm volatile("csrr %0, mcycle" : "=r"(c));
    return c;
}

static inline uint64_t hd256(uint64_t a, uint64_t b) {
    uint64_t r;
    asm volatile(".insn r 0x0B, 0x0, 0x0, %0, %1, %2"
                 : "=r"(r) : "r"(a), "r"(b));
    return r;
}

static uint64_t scalar_hamming(uint64_t a, uint64_t b) {
    uint64_t x = a ^ b;
    uint64_t c = 0;
    while (x) { c += x & 1; x >>= 1; }
    return c;
}

#define N 1000
#define OUT ((volatile uint64_t *)0x80002000)

int main(void) {
    uint64_t a = 0xFFFFFFFFFFFFFFFFULL;
    uint64_t b = 0x0000000000000000ULL;
    volatile uint64_t sink = 0;
    uint64_t t0, t1, t2, t3, t4;

    t0 = rdcycle();
    t1 = rdcycle();
    uint64_t overhead = t1 - t0;

    t2 = rdcycle();
    for (int i = 0; i < N; i++) sink += scalar_hamming(a, b);
    t3 = rdcycle();
    uint64_t scalar_total = t3 - t2;

    t4 = rdcycle();
    for (int i = 0; i < N; i++) sink += hd256(a, b);
    uint64_t hd_total = rdcycle() - t4;

    uint64_t r_scalar = scalar_hamming(a, b);
    uint64_t r_hd     = hd256(a, b);

    OUT[0] = overhead;
    OUT[1] = scalar_total;
    OUT[2] = hd_total;
    OUT[3] = (uint64_t)N;
    OUT[4] = r_scalar;
    OUT[5] = r_hd;
    OUT[6] = sink;
    OUT[7] = 0xC0FFEE;

    return (r_scalar == r_hd && r_hd == 64) ? 0 : 1;
}
