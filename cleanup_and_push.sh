#!/usr/bin/env bash
# Run from the repo root (~/binmatch-v). Removes build/backup cruft from git tracking,
# ignores it going forward, then stages the new README/LICENSE/CITATION.
set -e

# 1) stop tracking editor backups and compiled binaries (kept on disk, removed from git)
git rm --cached -q hdl/*.bak_* 2>/dev/null || true
git rm --cached -q riscv_tests/*.elf 2>/dev/null || true

# 2) ignore them from now on
{
  echo ""
  echo "# editor backups and build artifacts"
  echo "*.bak_*"
  echo "*.elf"
} >> .gitignore

# 3) stage everything (new docs + .gitignore + removals)
git add -A
echo ">>> Review staged changes:"
git status --short
echo ">>> If this looks right, run:"
echo "    git commit -m 'Add README, license, citation; remove backup/binary cruft'"
echo "    git push"
