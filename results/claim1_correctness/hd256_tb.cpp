#include <iostream>
#include <cstdint>
#include <cassert>
#include <cstdlib>
#include <ctime>
#include "Vhd256_core.h"
#include "verilated.h"

// Software reference popcount
int sw_popcount64(uint64_t x) {
    int count = 0;
    while(x) {
        count += x & 1;
        x >>= 1;
    }
    return count;
}

// Software Hamming distance (reference)
int sw_hamming64(uint64_t a, uint64_t b) {
    return sw_popcount64(a ^ b);
}

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    
    // Create instance of your hardware
    Vhd256_core* dut = new Vhd256_core();
    
    int passed = 0;
    int failed = 0;

    // TEST 1: Identical inputs = distance 0
    dut->chunk_a = 0xDEADBEEFCAFEBABE;
    dut->chunk_b = 0xDEADBEEFCAFEBABE;
    dut->eval();
    if(dut->dist_out == 0) {
        std::cout << "TEST1 PASS: identical=0\n";
        passed++;
    } else {
        std::cout << "TEST1 FAIL: got " 
                  << (int)dut->dist_out << "\n";
        failed++;
    }

    // TEST 2: All different = distance 64
    dut->chunk_a = 0xFFFFFFFFFFFFFFFF;
    dut->chunk_b = 0x0000000000000000;
    dut->eval();
    if(dut->dist_out == 64) {
        std::cout << "TEST2 PASS: all_diff=64\n";
        passed++;
    } else {
        std::cout << "TEST2 FAIL: got "
                  << (int)dut->dist_out << "\n";
        failed++;
    }

    // TEST 3: Known value
    dut->chunk_a = 0xF0F0F0F0F0F0F0F0;
    dut->chunk_b = 0x0F0F0F0F0F0F0F0F;
    dut->eval();
    if(dut->dist_out == 64) {
        std::cout << "TEST3 PASS: alternating=64\n";
        passed++;
    } else {
        std::cout << "TEST3 FAIL: got "
                  << (int)dut->dist_out << "\n";
        failed++;
    }

    // TEST 4-1003: Random tests vs software
    srand(42);
    for(int t = 0; t < 1000; t++) {
        uint64_t a = ((uint64_t)rand() << 32) | rand();
        uint64_t b = ((uint64_t)rand() << 32) | rand();
        
        dut->chunk_a = a;
        dut->chunk_b = b;
        dut->eval();
        
        int hw  = dut->dist_out;
        int sw  = sw_hamming64(a, b);
        
        if(hw == sw) {
            passed++;
        } else {
            std::cout << "RANDOM FAIL t=" << t
                      << " hw=" << hw
                      << " sw=" << sw << "\n";
            failed++;
        }
    }

    // Summary
    std::cout << "\n========================\n";
    std::cout << "PASSED: " << passed << "\n";
    std::cout << "FAILED: " << failed << "\n";
    if(failed == 0)
        std::cout << "ALL TESTS PASSED ✅\n";
    else
        std::cout << "SOME TESTS FAILED ❌\n";
    std::cout << "========================\n";

    delete dut;
    return failed;
}
