# Final results

GCC 13.1.0 -O2, Verilator 5.008, CVA6 d8e16be, Spike b14b59e, Yosys 0.33.
Workload: 500 × 500 ORB descriptors, TUM fr1/desk frames 1 and 16, Lowe ratio 0.75.

| Method | Instructions (Spike) | Cycles (CVA6) | Matches |
|---|---|---|---|
| SWAR, no Zbb | 15,765,709 | not measured | 59 |
| Zbb cpop | 4,765,440 | 7,112,964 | 59 |
| hd256 | 3,765,440 | 5,906,776 | 59 |

- **Per operation:** 64 back-to-back operations take 131 cycles (cpop) and 129 cycles (hd256).
- **hd_knn tracker:** 100,000 sequential checks and 143,715 input states, 0 mismatches.
- **Area:** 1292 generic cells: hd_knn 696, hd256 499, wrapper 97 (43 flip-flops).
- **Deadlock:** CVA6 asserted `commit_valid` for id 5 in the issue cycle. The original FSM only
  checked for it from the next cycle, so it waited forever. Making the FSM remember that commit
  also removes the hang, which confirms the cause.
- **hd_knn on CVA6:** distances 50, 30, 40, 60 should end at (30, 40) but end at (60, none).
  A third register read port alone does not fix this.

Raw outputs are in the text files beside this one.
