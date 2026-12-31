# Reproducing the final results

`run_checks.sh` repeats the hd_knn tracker test, the SWAR instruction count, the deadlock and the
hd_knn port test. It expects CVA6 in `~/cva6` (with `integration/cva6` applied) and this repository
in `~/binmatch-v`; override with `CVA6=`, `REPO=`, `GCC=`, `VER=` and `SPIKE=`. It swaps two CVA6
source files while it runs and restores them afterwards.

Cycle tests, from this folder:

```bash
riscv-none-elf-gcc -O2 -march=rv64imafdc_zicsr_zbb -mabi=lp64d -mcmodel=medany -nostdlib \
  -ffreestanding -static -DUSE_HW -T l.ld -I../riscv_tests -o full_HW.elf crt3.S mb_full.c
Variane_testharness full_HW.elf +time_out=100000000
grep "mem 0x00000000800020" trace_rvfi_hart_00.dasm
```

Use `-DUSE_CPOP` for the software version, and `prim.c` for the per-operation test. Always check the
stored values: the testbench can also print SUCCESS when it is stopped by a timeout.

| File | Purpose | Stored values |
|---|---|---|
| `mb_full.c` | 500×500 matcher | cycles, instructions, matches, sum of best distances |
| `prim.c` | 64 back-to-back operations | cpop, hd256, cpop chained, hd256 chained, nop (cycles) |
| `knn_state_tb.cpp` | checks `hd_knn_core.state_out` | |
| `pre_probe.sv` | original FSM with commit logging | |
| `pre_remember_commit.sv` | original FSM that remembers the commit; used only to confirm the cause | |
| `crt2.S`, `dump.c` | startup and printing for Spike | |
| `crt3.S`, `l.ld` | startup for CVA6, and the linker script | |
