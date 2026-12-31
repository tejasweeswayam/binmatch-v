#!/bin/bash
# Repeats the remaining BinMatch-V checks. Two CVA6 source files are swapped
# temporarily and always restored; your existing work-ver simulator is not touched.
cd "$(dirname "$(readlink -f "$0")")"; K=$PWD; OUT=$K/checks_result.txt
CVA6=${CVA6:-$HOME/cva6}; REPO=${REPO:-$HOME/binmatch-v}
GCC=${GCC:-$(ls "$HOME"/riscv/bin/riscv*-elf-gcc 2>/dev/null | head -1)}
VER=${VER:-$(command -v verilator || find "$HOME" -path '*/bin/verilator' -type f 2>/dev/null | head -1)}
SPIKE=${SPIKE:-$(ls "$HOME/spike/build/spike" 2>/dev/null || command -v spike || find "$HOME" -name spike -type f -perm -u+x 2>/dev/null | head -1)}
say(){ echo "$*" | tee -a "$OUT"; }
: > "$OUT"; say "GCC=$GCC"; say "VERILATOR=$VER"; say "SPIKE=$SPIKE"; say "CVA6=$CVA6"
SV=$CVA6/core/cvxif_example/cvxif_hd256_coprocessor.sv; CFG=$CVA6/core/include/build_config_pkg.sv
for f in "$SV" "$CFG" "$REPO/hdl/hd_knn_core.sv" "$REPO/riscv_tests/match_bench3.c"; do [ -f "$f" ] || { say "STOP: missing $f"; exit 1; }; done
[ -x "$GCC" ] && [ -n "$VER" ] || { say "STOP: compiler or Verilator not found"; exit 1; }
export PATH=$(dirname "$VER"):$PATH RISCV=${RISCV:-$(dirname "$(dirname "$GCC")")}
export VERILATOR_INSTALL_DIR=${VERILATOR_INSTALL_DIR:-$(dirname "$(dirname "$VER")")} NUM_JOBS=${NUM_JOBS:-2}
say "$("$VER" --version)"
TMP=$(mktemp -d); cp -p "$SV" "$TMP/sv"; cp -p "$CFG" "$TMP/cfg"
restore(){ cp -p "$TMP/sv" "$SV"; cp -p "$TMP/cfg" "$CFG"; }
trap 'restore; echo "(CVA6 source files restored)"' EXIT; trap 'exit 130' INT TERM
cc(){ "$GCC" -O2 -mabi=lp64d -mcmodel=medany -nostdlib -ffreestanding -static -T l.ld -I"$REPO/riscv_tests" "$@"; }
build(){ echo ">>> building CVA6 simulator: $1 ($(date +%T))"; rm -rf "$CVA6/work-ver-$1"
  make -C "$CVA6" verilate target=cv64a6_imafdc_sv39 ver-library="work-ver-$1" > "build_$1.log" 2>&1
  [ -x "$CVA6/work-ver-$1/Variane_testharness" ] || { say "$1: BUILD FAILED, see $K/build_$1.log"; tail -5 "build_$1.log" | cut -c1-300; return 1; }; }
sim(){ mkdir -p "run_$3"; (cd "run_$3"; rm -f ./*; "$CVA6/work-ver-$1/Variane_testharness" "../$2.elf" +time_out="$4" > out.txt 2>&1); }
val(){ grep -h "mem 0x$2 " "run_$1/trace_rvfi_hart_00.dasm" 2>/dev/null | tail -1 | awk '{print $NF}'; }

say ""; say "== 1. hd_knn hardware tracker (item 12)"
rm -rf obj_knn; "$VER" --cc --exe --build -Wno-fatal --top-module hd_knn_core --Mdir obj_knn "$REPO/hdl/hd_knn_core.sv" "$K/knn_state_tb.cpp" > build_knn.log 2>&1
r=$(./obj_knn/Vhd_knn_core 2>&1); say "$r"
[ "$(grep -c ' 0 mismatches' <<<"$r")" = 2 ] && say "PASS" || say "FAIL"

say ""; say "== 2. True SWAR instruction count (items 13, 18)"
cc -march=rv64imafdc_zicsr -DUSE_SWAR -o swar_nozbb.elf crt2.S dump.c "$REPO/riscv_tests/match_bench3.c" 2> build_swar.log
cc -march=rv64imafdc_zicsr_zbb -DUSE_SWAR -o swar_zbb.elf crt2.S dump.c "$REPO/riscv_tests/match_bench3.c" 2>> build_swar.log
OD=${GCC%gcc}objdump
say "cpop instructions in SWAR build: without Zbb $("$OD" -d swar_nozbb.elf | grep -cw cpop), with Zbb $("$OD" -d swar_zbb.elf | grep -cw cpop)"
if [ -n "$SPIKE" ]; then a=$(timeout 300 "$SPIKE" --isa=rv64gc_zbb swar_nozbb.elf 2>&1 | tail -1); b=$(timeout 300 "$SPIKE" --isa=rv64gc_zbb swar_zbb.elf 2>&1 | tail -1)
  say "without Zbb (instructions matches sum): $a"; say "with Zbb    (instructions matches sum): $b"
  set -- $a; [ "${1:-0}" -gt 15000000 ] 2>/dev/null && [ "$2" = 59 ] && say "PASS" || say "CHECK"
else say "Spike not found, skipped"; fi

cc -march=rv64imafdc_zicsr -o single.elf crt3.S "$REPO/riscv_tests/hd_single.c"
cc -march=rv64imafdc_zicsr -o knn4.elf crt3.S "$REPO/riscv_tests/knn_seq4.c"
A=0000000080002000

say ""; say "== 3. Old design: is the commit missed? (items 8, 9)"
cp pre_probe.sv "$SV"
if build prefix; then sim prefix single prefix 8000
  grep -ao "\[COPRO\] IDLE .*" run_prefix/out.txt | head -1 | tee -a "$OUT"
  grep -ao "held_id=.*" run_prefix/out.txt | grep -a "kill=" | uniq -c | head -8 | tee -a "$OUT"
  grep -aq "IDLE .*commit_valid=1" run_prefix/out.txt && [ -z "$(val prefix $A)" ] && say "PASS (commit seen in issue cycle, then hangs)" || say "CHECK"; fi; restore

say ""; say "== 4. Old design that remembers the commit (items 10, 17)"
cp pre_remember_commit.sv "$SV"
if build remember; then sim remember single remember 200000; v=$(val remember $A); say "result = $v"
  [ "$v" = 0x0000000000000040 ] && say "PASS (no hang, result 64)" || say "CHECK"; fi; restore

say ""; say "== 5. hd_knn with a third register read port (item 16)"
sed -i 's/^\( *cfg.NrRgprPorts = .*\)? 4 : 2);/\1? 6 : 3);/' "$CFG"
if ! grep -q '^ *cfg.NrRgprPorts = .*6 : 3' "$CFG"; then say "CHECK: could not change the port setting"
elif build ports3; then sim ports3 single p3single 200000; sim ports3 knn4 p3knn 200000
  say "hd256 result = $(val p3single $A)"
  for i in 0 1 2 3; do say "hd_knn step $((i+1)) = $(val p3knn 00000000800020$(printf %02x $((i*8))))"; done
  v=$(val p3knn 0000000080002018); say "correct final value would be 0x00000000001e0028"
  if [ -z "$v" ]; then say "CHECK"; elif [ "$v" = 0x00000000001e0028 ]; then say "DIFFERENT: hd_knn works here"; else say "PASS (still wrong, as reported)"; fi; fi
restore; say ""; say "ALL CHECKS FINISHED"
