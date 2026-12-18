#include "rocc.h"
#include "processor.h"
#include <cstdint>

struct hd_extension_t : rocc_t {

    const char* name() const { return "hd_ext"; }

    reg_t custom0(processor_t* p,
                  rocc_insn_t insn,
                  reg_t xs1,
                  reg_t xs2) override {

        uint32_t funct = insn.funct;

        if(funct == 0x00) {
            uint64_t xor_val = (uint64_t)xs1
                             ^ (uint64_t)xs2;
            return (reg_t)__builtin_popcountll(
                xor_val);

        } else if(funct == 0x01) {
            uint64_t xor_val = (uint64_t)xs1
                             ^ (uint64_t)xs2;
            uint64_t dist = __builtin_popcountll(
                xor_val);
            uint16_t best   = (xs2 >> 48) & 0xFFFF;
            uint16_t second = (xs2 >> 32) & 0xFFFF;
            if(dist < best) {
                second = best;
                best   = (uint16_t)dist;
            } else if(dist < second) {
                second = (uint16_t)dist;
            }
            return ((uint64_t)best << 16)
                 |  (uint64_t)second;
        }
        return 0;
    }
};

REGISTER_EXTENSION(hd_ext,
    []() { return new hd_extension_t; })
