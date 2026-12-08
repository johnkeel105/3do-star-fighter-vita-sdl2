#!/usr/bin/env bash
# Audit a Vita VPK before it leaves the build box.
#
# Checks: can be listed as a zip; required LiveArea entries;
# LiveArea PNGs are 8-bit indexed; a denylist of payloads that
# must never ship (runtime shader compiler, ROMs, ISOs, original
# EXEs, disc images).
#
# Usage: audit-vpk.sh <file.vpk>
# Exit 0 only when every check passes.

set -euo pipefail

if [[ $# -lt 1 || ! -f "$1" ]]; then
  echo "usage: $0 <file.vpk>" >&2
  exit 2
fi

VPK=$1
FAIL=0
say() { printf '%s\n' "$*"; }
fail() { printf 'FAIL: %s\n' "$*" >&2; FAIL=1; }

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

if ! unzip -Z1 "$VPK" >"$TMP/paths.txt"; then
  fail "not a zip/VPK (unzip -Z1 failed)"
  exit 1
fi

say "=== entries: $VPK ==="
cat "$TMP/paths.txt"

need=(
  eboot.bin
  sce_sys/param.sfo
  sce_sys/icon0.png
  sce_sys/pic0.png
  sce_sys/livearea/contents/bg.png
  sce_sys/livearea/contents/startup.png
  sce_sys/livearea/contents/template.xml
)
for f in "${need[@]}"; do
  if ! grep -qxF "$f" "$TMP/paths.txt"; then
    fail "missing $f"
  fi
done

# Denylist: runtime compiler, disc/ROM dumps, original EXEs.
# Compared case-insensitively to the path basename or full path.
deny_exact=(
  libshacccg.suprx
  SIMTOWER.EXE
  SIMTOWER.EX_
)

is_eboot() {
  [[ "$1" == "eboot.bin" ]]
}

while IFS= read -r path; do
  base=$(basename "$path")
  lower=$(printf '%s' "$base" | tr '[:upper:]' '[:lower:]')
  for d in "${deny_exact[@]}"; do
    if [[ "${base,,}" == "${d,,}" ]]; then
      fail "forbidden payload: $path"
    fi
  done
  case "$lower" in
    libshacccg.suprx) fail "forbidden payload: $path" ;;
    *.iso|*.cue|*.mds|*.mdf|*.chd|*.smd|*.gen) fail "forbidden disc/ROM: $path" ;;
    *.md)
      # Allow markdown docs at the VPK root of a source tree, but a
      # "Game (USA).md" style ROM inside the package is never OK.
      if [[ "$lower" == *"(usa).md" || "$lower" == *"(europe).md" || "$lower" == *"(japan).md" ]]; then
        fail "forbidden ROM: $path"
      fi
      ;;
    *.bin)
      if ! is_eboot "$path"; then
        fail "unexpected .bin (not eboot.bin): $path"
      fi
      ;;
  esac
  # Original Windows EXEs shipped as game data (not the homebrew eboot).
  if [[ "$lower" == *.exe ]]; then
    fail "forbidden EXE: $path"
  fi
done < "$TMP/paths.txt"

# Indexed-PNG check for LiveArea images.
python3 - "$VPK" "$TMP" << 'PY' || FAIL=1
import struct, sys, zipfile
from pathlib import Path

vpk, tmp = sys.argv[1], sys.argv[2]
roles = {
    "sce_sys/icon0.png": (128, 128),
    "sce_sys/pic0.png": (960, 544),
    "sce_sys/livearea/contents/bg.png": (840, 500),
    "sce_sys/livearea/contents/startup.png": (280, 158),
}
failed = 0
with zipfile.ZipFile(vpk) as z:
    for name, size in roles.items():
        try:
            data = z.read(name)
        except KeyError:
            print(f"FAIL: {name} not in VPK", file=sys.stderr)
            failed = 1
            continue
        if data[:8] != b"\x89PNG\r\n\x1a\n":
            print(f"FAIL: {name} is not a PNG", file=sys.stderr)
            failed = 1
            continue
        off = 8
        ihdr = None
        while off + 12 <= len(data):
            length = struct.unpack(">I", data[off:off+4])[0]
            typ = data[off+4:off+8]
            chunk = data[off+8:off+8+length]
            if typ == b"IHDR":
                ihdr = struct.unpack(">IIBBBBB", chunk)
                break
            off += 12 + length
        if not ihdr:
            print(f"FAIL: {name} has no IHDR", file=sys.stderr)
            failed = 1
            continue
        w, h, bit, color = ihdr[0], ihdr[1], ihdr[2], ihdr[3]
        if (w, h) != size:
            print(f"FAIL: {name} is {w}x{h}, want {size[0]}x{size[1]}", file=sys.stderr)
            failed = 1
        if color != 3 or bit != 8:
            print(f"FAIL: {name} is not 8-bit indexed (colour type {color}, bit {bit})", file=sys.stderr)
            failed = 1
        else:
            print(f"OK: {name} {w}x{h} 8-bit indexed")
sys.exit(failed)
PY

if [[ $FAIL -ne 0 ]]; then
  say "=== AUDIT FAILED ==="
  exit 1
fi
say "=== AUDIT PASSED ==="
exit 0
