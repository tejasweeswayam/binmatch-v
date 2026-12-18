DEADLOCK REPRODUCTION — Claim 4 / §V empirical artifact
Reproduced and captured live on current toolchain (fresh runs).

FILES:
  coprocessor_PREFIX_deadlock.sv  — original broken FSM (PENDING waits for commit)
  coprocessor_FIXED_clean.sv      — shipped RTL (result asserted on capture, stateless)
  deadlock_fix.diff               — before->after, isolates exactly the 3-part fix
  PREFIX_deadlock_probe.log       — CAPTURED live deadlock (the evidence)
  FIXED_success.log               — same test passing after the fix

THE BUG (PREFIX_deadlock_probe.log):
  t=506  IDLE captures instruction id=4 -> PENDING
  t=507+ PENDING waits for commit_valid && commit_id==4, but CVA6 gates commit
         on result_valid, which PENDING never asserts. commit_id advances 5,6,7
         and freezes; commit_valid stays 0. Circular deadlock; sim hangs to timeout.

THE FIX (deadlock_fix.diff):
  1. issue_ready_o: 1'b1 -> (state == IDLE)
  2. remove PENDING state + held_* registers
  3. assert result_valid on capture (combinational compute); wait only for
     result_ready. commit_valid_i/commit_kill_i declared but unused -> stateless.

RESULT (FIXED_success.log): same hd_single test -> *** SUCCESS ***, 0x40=64 committed.
