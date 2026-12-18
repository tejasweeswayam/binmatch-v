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

/* Branchless SWAR popcount of (a^b). No loop, no library call. */
static inline uint64_t soft_hd(uint64_t a, uint64_t b) {
    uint64_t x = a ^ b;
    x = x - ((x >> 1) & 0x5555555555555555ULL);
    x = (x & 0x3333333333333333ULL) + ((x >> 2) & 0x3333333333333333ULL);
    x = (x + (x >> 4)) & 0x0F0F0F0F0F0F0F0FULL;
    return (x * 0x0101010101010101ULL) >> 56;
}

#define N 16
#define OUT ((volatile uint64_t *)0x80002000)

int main(void) {
    uint64_t a = 0xDEADBEEFCAFEF00DULL;
    uint64_t b = 0x0123456789ABCDEFULL;
    volatile uint64_t sink = 0;
    uint64_t t0, t1;

    t0 = rdcycle(); t1 = rdcycle();
    uint64_t overhead = t1 - t0;

    t0 = rdcycle();
    for (int i = 0; i < N; i++) sink += soft_hd(a + i, b);
    t1 = rdcycle();
    uint64_t soft_total = t1 - t0;

    t0 = rdcycle();
    for (int i = 0; i < N; i++) sink += hd256(a + i, b);
    t1 = rdcycle();
    uint64_t hd_total = t1 - t0;

    uint64_t rs = soft_hd(a, b);
    uint64_t rh = hd256(a, b);

    OUT[0] = overhead;
    OUT[1] = soft_total;
    OUT[2] = hd_total;
    OUT[3] = (uint64_t)N;
    OUT[4] = rs;
    OUT[5] = rh;
    OUT[6] = sink;
    OUT[7] = 0xC0FFEE;

    return (rs == rh) ? 0 : 1;
}
