#!/usr/bin/env bash
set -euo pipefail

# Stage the repository-owned source snapshot for the non-WLAN module gap work.
DEST=${1:?usage: fetch-creek-gap-sources.sh <destination>}
ROOT=$(cd "$(dirname "$0")/.." && pwd)
# Keep source pin metadata separate from the staging implementation.
source "$ROOT/configs/creek-module-gap-source.env"
REV=$CREEK_GAP_SOURCE_REV
SNAPSHOT="$ROOT/third_party/creek-module-gap"

if [ -e "$DEST" ]; then
  echo "destination already exists: $DEST" >&2
  exit 1
fi
mkdir -p "$DEST"
test -f "$SNAPSHOT/SOURCE_REV"
test "$(cat "$SNAPSHOT/SOURCE_REV")" = "$REV"
test -d "$SNAPSHOT/src/kernel/drivers/scsi/mi_ufs/ffu"
cp -a "$SNAPSHOT/src" "$DEST/src"
echo "[creek] staged repository-owned gap sources at $REV (including mi_ufs FFU headers; WLAN source excluded)"
