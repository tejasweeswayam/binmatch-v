uint64_t rs1 = RS1;
uint64_t rs2 = RS2;
uint64_t xor_val = rs1 ^ rs2;
uint64_t dist = 0;
uint64_t tmp = xor_val;
while(tmp) {
    dist += tmp & 1;
    tmp >>= 1;
}
WRITE_RD(dist);
