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
    dut->trace(tfp, 99); tfp->open("hd_knn_latency.vcd");
    auto tick = [&](){ dut->clk_i=0; dut->eval(); tfp->dump(main_time++);
                       dut->clk_i=1; dut->eval(); tfp->dump(main_time++); };

    dut->rst_ni=0; dut->issue_valid_i=0; dut->register_valid_i=0;
    dut->commit_valid_i=0; dut->commit_kill_i=0; dut->result_ready_i=1;
    for(int i=0;i<4;i++) tick();
    dut->rst_ni=1; tick();

    // hd_knn: opcode 0x0B, funct3=0x1  -> bit 12 set -> 0x0000100B
    uint32_t instr = 0x0000100B;
    uint64_t A = 0xFFFFFFFFFFFFFFFFULL;   // chunk a
    uint64_t B = 0x0ULL;                  // chunk b -> dist = 64
    // rs3 packed state: best=0xFFFF (init large), second=0xFFFF
    uint64_t S = (0xFFFFULL << 16) | 0xFFFFULL;

    int cyc_at_issue=-1, cyc_at_result=-1, cycle=0;
    dut->issue_valid_i=1; dut->issue_instr_i=instr;
    dut->register_valid_i=1; dut->register_id_i=1;
    dut->register_rs1_i=A; dut->register_rs2_i=B; dut->register_rs3_i=S;
    dut->commit_valid_i=1; dut->commit_id_i=1; dut->commit_kill_i=0;

    for(int i=0;i<20;i++){
        dut->eval();
        if(cyc_at_issue<0 && dut->issue_valid_i && dut->issue_ready_o) cyc_at_issue=cycle;
        if(cyc_at_result<0 && dut->result_valid_o){
            cyc_at_result=cycle;
            uint64_t out = dut->result_data_o;
            uint16_t best   = (out >> 16) & 0xFFFF;
            uint16_t second =  out        & 0xFFFF;
            std::cout << "result state: best=" << best
                      << " second=" << second
                      << " (expected best=64 second=65535)\n";
        }
        tick(); cycle++;
        if(cyc_at_issue>=0){ dut->issue_valid_i=0; dut->register_valid_i=0; }
        if(cyc_at_result>=0) break;
    }
    if(cyc_at_issue>=0 && cyc_at_result>=0){
        std::cout << "issue accepted at cycle " << cyc_at_issue << "\n";
        std::cout << "result valid at cycle  " << cyc_at_result << "\n";
        std::cout << "HD_KNN ISSUE->RESULT LATENCY = "
                  << (cyc_at_result-cyc_at_issue) << " cycles\n";
    } else std::cout << "FAILED to observe transaction\n";
    for(int i=0;i<4;i++) tick();
    tfp->close(); delete dut; return 0;
}
