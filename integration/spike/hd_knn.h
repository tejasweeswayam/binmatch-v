uint64_t rs1 = RS1;
uint64_t rs2 = RS2;
uint64_t rs3 = RS3;
uint64_t xor_val = rs1 ^ rs2;
uint64_t dist = 0;
uint64_t tmp = xor_val;
while(tmp) {
    dist += tmp & 1;
    tmp >>= 1;
}
uint16_t best   = (rs3 >> 16) & 0xFFFF;
uint16_t second =  rs3 & 0xFFFF;
if(dist < best) {
    second = best;
    best   = (uint16_t)dist;
} else if(dist < second) {
    second = (uint16_t)dist;
}
WRITE_RD(((uint64_t)best << 16) | second);
