# BinMatch-V

**A CV-XIF binary descriptor–matching coprocessor on CVA6: integration, verification, and an honest evaluation against Zbb.**

BinMatch-V adds two custom RISC-V instructions — `hd256` (64-bit Hamming distance) and
`hd_knn` (fused distance + best/second-best tracking) — to the open-source
[CVA6](https://github.com/openhwgroup/cva6) core through the standardized **CV-XIF**
coprocessor interface, to accelerate the descriptor-matching stage of an ORB visual-SLAM
front-end.

This repository is the reproducibility artifact for the paper: the RTL, the CVA6/Spike
integration patches, the testbenches, and the complete result logs behind every claim.

## Headline results

| # | Claim | Result | Evidence in this repo |
|---|-------|--------|------------------------|
| C1 | Datapath correctness | **1003/1003** pass; `hd_knn` matches SW reference in isolation | `results/claim1_correctness/` · `testbench/` |
| C2 | Per-op cycle cost | `hd256` **9.0** vs Zbb `cpop` **9.0** cyc/op → **parity** | `results/claim2_latency/SUMMARY_ZBB_CYCLES.txt` · `riscv_tests/hd_measure_cpop.c` |
| C3 | Hardware area | **1292 cells**, 43 flip-flops, **0 BRAM, 0 DSP** | `results/claim3_area/SUMMARY_CLEANED.txt` · `synth_area.ys` |
| C4 | CVA6 integration | `hd256` commits end-to-end; commit–result deadlock diagnosed + fixed | `results/claim4_cvxif/` · `integration/cva6/` |
| C5 | ORB instruction count | **1.27×** fewer vs `cpop` (1.33× vs SWAR), identical 59 matches | `results/claim5_matching_zbb/SUMMARY.txt` · `riscv_tests/match_bench3.c` |

### What BinMatch-V does and does not claim

At the cycle level, `hd256` is **competitive with, not faster than**, the platform's best
software: the Zbb `cpop` instruction (which CVA6 executes natively) ties it at 9.0 cyc/op.
The contribution is a complete, verified CV-XIF integration — including a diagnosed-and-fixed
commit–result deadlock — at a compact, memory-free footprint, together with a scrupulous
fair-baseline evaluation. `hd_knn` is functionally correct in isolation (including best/
second tracking, Verilator) and synthesizes within the 1292-cell budget, but its
three-operand form does **not** run end-to-end on CVA6: third-operand (`rs3`) delivery is
gated by a core-level register-port limit (`NrRgprPorts`, default 2). This is documented as a
limitation, not hidden — see `results/claim4_cvxif/hd_knn_CVA6_STATUS_FINAL.txt`.

## Repository layout

```
hdl/            BinMatch-V RTL: hd256_core, hd_knn_core, cvxif_hd256_coprocessor, hd256_instr_pkg
synth_area.ys   Yosys area-synthesis script (generic techmap; reproduces 1292 cells)
testbench/      Verilator C++ testbenches (correctness + isolated latency)
riscv_tests/    Bare-metal C: cycle measurement, ORB matcher variants, integration tests
integration/    How to wire BinMatch-V into CVA6 and Spike:
                  cva6/   BASE_COMMIT.txt, changes.patch, coprocessor sources
                  spike/  BASE_COMMIT.txt, changes.patch, custom hd_extension.cc, hd256.h, hd_knn.h
results/        Per-claim evidence (SUMMARY.txt + raw logs/traces) for C1–C5
```

## Reproducing the results

Toolchains used: Verilator 5.008, Yosys 0.33, a RISC-V GCC with the Zbb extension
(`rv64imafdc_zbb`), a CVA6 checkout, and Spike. Pin your CVA6/Spike commits from
`integration/*/BASE_COMMIT.txt`.

- **C1 correctness** — build the `testbench/` cores under Verilator; expect 1003/1003 and the
  hd_knn best/second match. Reference: `results/claim1_correctness/`.
- **C3 area** — from `hdl/`, run `yosys -s ../synth_area.ys`; the design-hierarchy total is
  1292 cells, 43 flip-flops, 0 memory bits. Reference: `results/claim3_area/SUMMARY_CLEANED.txt`.
  (Note: this is a generic-techmap count; a full `synth`+ABC pass optimizes further to ~575
  cells — a different measurement point, not a discrepancy.)
- **C2 cycles / C4 integration** — apply `integration/cva6/changes.patch` to the CVA6 commit in
  `integration/cva6/BASE_COMMIT.txt`, build the Verilator model, and run `riscv_tests/`
  binaries. For the deadlock: run `hd_single` once with the shipped coprocessor (SUCCESS) and
  once with `results/claim4_cvxif/deadlock_repro/coprocessor_PREFIX_deadlock.sv` (hang). The
  3-part fix is in `results/claim4_cvxif/deadlock_repro/deadlock_fix.diff`.
- **C5 instructions** — apply `integration/spike/changes.patch`, then build `match_bench3.c`
  three ways (`-DUSE_SWAR`, `-DUSE_CPOP`, `-DUSE_HW`) and run under Spike. Expect 59 matches
  each and the counts in `results/claim5_matching_zbb/SUMMARY.txt`.

**Encoding note:** `hd256` sits in the custom-0 opcode (`0x0B`). The CVA6 RTL decodes it at
`funct3 = 0x0`; the Spike functional model encodes it with `funct3 = 0x7` as an offload flag.
Same architectural instruction, different simulator convention.

## Honesty notes

- **Area** is the generic-techmap count (1292); ABC-optimized synthesis yields ~575 (expected).
- **SWAR instruction count:** the authoritative value is the captured `minstret` store in
  `results/claim5_matching_zbb/mb_swar_results.log` (`0x4c7e00` = 5,012,992).
- `results/claim4_cvxif/hd_knn_CVA6_STATUS_FINAL.txt` supersedes the earlier
  `hd_knn_CVA6_VERIFIED.txt`, whose single-call conclusion was wrong; both are kept to record
  how the limitation was found.

## License

Apache-2.0 (see `LICENSE`). This repository does not redistribute the CVA6 core or Spike;
obtain those from upstream at the commits recorded in `integration/*/BASE_COMMIT.txt` and apply
the patches here.

## Citation

See `CITATION.cff`.
