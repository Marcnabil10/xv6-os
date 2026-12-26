#!/usr/bin/env bash
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
repo=$(git -C "$here" rev-parse --show-toplevel)
test "$(git -C "$repo" branch --show-current)" = "fs" || {
  printf 'Switch to the fs branch first.\n' >&2
  exit 1
}
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
git -C "$repo" archive HEAD | tar -x -C "$work"
cp "$here/fsisolation.c" "$work/user/fsisolation.c"
cd "$work"
python3 - <<'PYCODE'
from pathlib import Path
original = Path("Makefile").read_text()
marker = "\nfs.img:"
if original.count(marker) != 1:
    raise SystemExit("Unexpected Makefile layout")
Path("Makefile.teamtest").write_text(original.replace(
    marker, "\nUPROGS += $U/_fsisolation\n" + marker, 1))
PYCODE
printf 'Inside xv6 run: fsisolation\n'
printf 'Exit QEMU with Ctrl+A then X.\n'
make -f Makefile.teamtest qemu
