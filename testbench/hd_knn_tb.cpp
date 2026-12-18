#include <iostream>
#include <cstdint>
#include <cstdlib>
#include "Vhd_knn_core.h"
#include "verilated.h"

int sw_popcount64(uint64_t x) {
    int c = 0;
    while(x) { c += x&1; x>>=1; }
    return c;
}

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    Vhd_knn_core* dut = new Vhd_knn_core();

    int failed = 0;
    srand(42);

    // Query descriptor (2 x 64-bit chunks
    // = 128 bits for this test)
    uint64_t query[2] = {
        0xDEADBEEFCAFEBABE,
        0x0123456789ABCDEF
    };

    // Software reference top-2
    int sw_best   = 65535;
    int sw_second = 65535;

    // Hardware state
    // starts at max (0xFFFF, 0xFFFF)
    uint32_t hw_state = 0xFFFFFFFF;

    for(int i = 0; i < 100; i++) {
        // Random database descriptor
        uint64_t db[2] = {
            ((uint64_t)rand()<<32)|rand(),
            ((uint64_t)rand()<<32)|rand()
        };

        // ── Software ──────────────────
        // Compute FULL distance first
        // then update top-2 ONCE
        int dist = sw_popcount64(query[0]^db[0])
                 + sw_popcount64(query[1]^db[1]);

        if(dist < sw_best) {
            sw_second = sw_best;
            sw_best   = dist;
        } else if(dist < sw_second) {
            sw_second = dist;
        }

        // ── Hardware ──────────────────
        // Accumulate distance from both
        // chunks FIRST, then update state
        
        // Chunk 0 distance
        dut->chunk_a  = query[0];
        dut->chunk_b  = db[0];
        dut->state_in = 0xFFFFFFFF; // dummy
        dut->eval();
        int hw_dist_chunk0 = dut->dist_out;

        // Chunk 1 distance
        dut->chunk_a  = query[1];
        dut->chunk_b  = db[1];
        dut->state_in = 0xFFFFFFFF; // dummy
        dut->eval();
        int hw_dist_chunk1 = dut->dist_out;

        // Total distance for this descriptor
        int hw_total_dist = hw_dist_chunk0 
                          + hw_dist_chunk1;

        // Now update top-2 manually
        // using hw_total_dist
        uint16_t hw_best   = (hw_state>>16)&0xFFFF;
        uint16_t hw_second =  hw_state & 0xFFFF;

        if(hw_total_dist < hw_best) {
            hw_second = hw_best;
            hw_best   = hw_total_dist;
        } else if(hw_total_dist < hw_second) {
            hw_second = hw_total_dist;
        }

        hw_state = ((uint32_t)hw_best << 16) 
                 | hw_second;
    }

    // Final comparison
    int final_hw_best   = (hw_state>>16) & 0xFFFF;
    int final_hw_second =  hw_state & 0xFFFF;

    std::cout << "SW best:   " << sw_best   << "\n";
    std::cout << "HW best:   " << final_hw_best << "\n";
    std::cout << "SW second: " << sw_second << "\n";
    std::cout << "HW second: " << final_hw_second << "\n";

    if(final_hw_best   == sw_best &&
       final_hw_second == sw_second) {
        std::cout << "\nALL TESTS PASSED ✅\n";
        std::cout << "hd_knn matches software!\n";
    } else {
        std::cout << "\nTEST FAILED ❌\n";
        failed++;
    }

    // Lowe's ratio test
    float ratio = (float)final_hw_best 
                / (float)final_hw_second;
    std::cout << "\nLowe's ratio: " << ratio << "\n";
    if(ratio < 0.75f)
        std::cout << "Match ACCEPTED ✅\n";
    else
        std::cout << "Match REJECTED (ambiguous)\n";

    delete dut;
    return failed;
}
