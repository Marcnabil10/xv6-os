#!/usr/bin/env bash
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
repo=$(git -C "$here" rev-parse --show-toplevel)
test "$(git -C "$repo" branch --show-current)" = "pgtbl" || {
  printf 'Switch to the pgtbl branch first.\n' >&2
  exit 1
}
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
git -C "$repo" archive HEAD | tar -x -C "$work"
cp "$here/pidlife.c" "$work/user/pidlife.c"
cd "$work"
python3 - <<'PYCODE'
from pathlib import Path
original = Path("Makefile").read_text()
marker = "\nfs.img:"
if original.count(marker) != 1:
    raise SystemExit("Unexpected Makefile layout")
Path("Makefile.teamtest").write_text(original.replace(
    marker, "\nUPROGS += $U/_pidlife\n" + marker, 1))
PYCODE
printf 'Inside xv6 run: pidlife\n'
printf 'Exit QEMU with Ctrl+A then X.\n'
make -f Makefile.teamtest qemu