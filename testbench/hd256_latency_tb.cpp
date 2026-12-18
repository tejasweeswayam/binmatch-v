#include <iostream>
#include <cstdint>
#include "Vcvxif_hd256_coprocessor.h"
#include "verilated.h"
#include "verilated_vcd_c.h"

static vluint64_t main_time = 0;
double sc_time_stamp() { return main_time; }

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    Verilated::traceEverOn(true);
    Vcvxif_hd256_coprocessor* dut = new Vcvxif_hd256_coprocessor();
    VerilatedVcdC* tfp = new VerilatedVcdC();
    dut->trace(tfp, 99);
    tfp->open("hd256_latency.vcd");

    auto tick = [&](){
        dut->clk_i = 0; dut->eval(); tfp->dump(main_time++);
        dut->clk_i = 1; dut->eval(); tfp->dump(main_time++);
    };

    // Reset
    dut->rst_ni = 0;
    dut->issue_valid_i = 0; dut->register_valid_i = 0;
    dut->commit_valid_i = 0; dut->commit_kill_i = 0;
    dut->result_ready_i = 1;            // CPU always ready to take result
    for (int i=0;i<4;i++) tick();
    dut->rst_ni = 1;
    tick();

    // hd256 encoding: opcode 0x0B (bits 6:0), funct3 0x0 (bits 14:12)
    uint32_t instr = 0x0000000B;        // opcode=0x0B, funct3=0
    uint64_t A = 0xFFFFFFFFFFFFFFFFULL; // popcount(A^B) should be 64
    uint64_t B = 0x0ULL;

    // ---- Drive one transaction, count cycles issue->result ----
    int cyc_at_issue = -1, cyc_at_result = -1;
    int cycle = 0;

    // Present issue + registers + commit together; FSM will sequence
    dut->issue_valid_i = 1;
    dut->issue_instr_i = instr;
    dut->register_valid_i = 1;
    dut->register_id_i = 1;
    dut->register_rs1_i = A;
    dut->register_rs2_i = B;
    dut->register_rs3_i = 0;
    dut->commit_valid_i = 1;
    dut->commit_id_i = 1;
    dut->commit_kill_i = 0;

    for (int i=0; i<20; i++) {
        dut->eval();
        // record the cycle where issue handshake completes
        if (cyc_at_issue < 0 && dut->issue_valid_i && dut->issue_ready_o)
            cyc_at_issue = cycle;
        // record when result appears
        if (cyc_at_result < 0 && dut->result_valid_o) {
            cyc_at_result = cycle;
            std::cout << "result_data_o = " << (int)dut->result_data_o
                      << " (expected 64)\n";
        }
        tick();
        cycle++;
        // deassert issue after first accepted cycle to avoid re-issue
        if (cyc_at_issue >= 0) { dut->issue_valid_i = 0; dut->register_valid_i = 0; }
        if (cyc_at_result >= 0) break;
    }

    if (cyc_at_issue >= 0 && cyc_at_result >= 0) {
        std::cout << "issue accepted at cycle " << cyc_at_issue << "\n";
        std::cout << "result valid at cycle  " << cyc_at_result << "\n";
        std::cout << "HD256 ISSUE->RESULT LATENCY = "
                  << (cyc_at_result - cyc_at_issue) << " cycles\n";
    } else {
        std::cout << "FAILED to observe transaction (issue="
                  << cyc_at_issue << " result=" << cyc_at_result << ")\n";
    }

    for (int i=0;i<4;i++) tick();
    tfp->close();
    delete dut;
    return 0;
}
