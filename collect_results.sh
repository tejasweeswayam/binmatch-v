#!/bin/bash
# Copies the measured outputs into results/final and runs the last three checks. Does not commit.
cd "$(dirname "$(readlink -f "$0")")" || exit 1; F=$PWD/results/final; P=$PWD/reproduce; T=$PWD/riscv_tests; ok=1
GCC=${GCC:-$(ls "$HOME"/riscv/bin/riscv*-elf-gcc 2>/dev/null | head -1)}; LIB=
SIM=${SIM:-$HOME/cva6/work-ver/Variane_testharness}; A=${RERUN:-$HOME/binmatch_rerun}; B=${CHECKS:-$HOME/binmatch_checks}
get(){ if [ -s "$1" ]; then sed "s#$HOME#~#g" "$1" > "$F/$2"; echo "copied $2"; else echo "MISSING $1"; ok=0; fi; }
get "$A/result_CPOP.txt" cva6_matcher_cpop.txt; get "$A/result_HW.txt" cva6_matcher_hd256.txt
get "$A/result_prim.txt" cva6_per_operation.txt; get "$B/checks_result.txt" checks_result.txt
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
Z=rv64imafdc_zicsr_zbb; N=rv64imafdc_zicsr; : > "$F/spike_instructions.txt"
cc(){ "$GCC" -O2 -mabi=lp64d -mcmodel=medany -nostdlib -ffreestanding -static -T "$P/l.ld" -I"$T" "$@"; }
# Find a Spike and library pair that knows the hd_ext extension
cc -march=$Z -DUSE_HW -o "$D/probe.elf" "$P/crt2.S" "$P/dump.c" "$T/match_bench3.c"
echo "looking for a Spike with hd_ext (up to 2 minutes)..."
spk(){ LD_LIBRARY_PATH="$2" timeout --foreground "$4" "$1" --isa=rv64gc_zbb --extension=hd_ext "$3" 2>&1 </dev/null | tail -1; }
S=
for s in ${SPIKE:-"$HOME/spike/build/spike" "$HOME/riscv/bin/spike"}; do
  [ -x "$s" ] || continue
  while read -r l; do r=$(spk "$s" "$l" "$D/probe.elf" 20)
    if [[ "$r" == *" 59 "* ]]; then S=$s; LIB=$l; break 2; fi
  done < <({ dirname "$s"; echo "$HOME/riscv/lib"; find "$HOME" -name libcustomext.so -printf '%h\n' 2>/dev/null; } | awk '!x[$0]++')
done
if [ -n "$S" ]; then echo "using $S with $LIB"; else echo "NO SPIKE with hd_ext found"; ok=0; fi
one(){ cc -march=$2 -DUSE_$1 -o "$D/$1.elf" "$P/crt2.S" "$P/dump.c" "$T/match_bench3.c"
  r=$([ -n "$S" ] && spk "$S" "$LIB" "$D/$1.elf" 120)
  echo "$1 ($2): $r" >> "$F/spike_instructions.txt"
  if [[ "$r" == "$3 59 "* ]]; then echo "OK $1 $r"; else echo "DIFFERENT $1: got '$r', expected $3 59"; ok=0; fi; }
one SWAR $N 15765709; one CPOP $Z 4765440; one HW $Z 3765440
cc -march=$N -o "$D/knn4.elf" "$P/crt3.S" "$T/knn_seq4.c"
echo "running hd_knn on CVA6 (about 30 seconds, stops after 5 minutes at most)..."
(cd "$D" && timeout --foreground 300 "$SIM" knn4.elf +time_out=200000 > /dev/null 2>&1 < /dev/null; grep "mem 0x00000000800020" trace_rvfi_hart_00.dasm) > "$F/cva6_hd_knn_chained.txt"
k=$(awk '{print substr($NF,length($NF)-7)}' "$F/cva6_hd_knn_chained.txt" | head -4 | tr '\n' ' ')
if [ "$k" = "0032ffff 001e3fff 0028ffff 003cffff " ]; then echo "OK hd_knn chained $k"; else echo "DIFFERENT hd_knn: got '$k'"; ok=0; fi
[ $ok = 1 ] && echo "ALL GOOD - ready to commit" || echo "STOP - do not commit yet, send this output"
