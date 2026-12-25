#!/usr/bin/env bash
set -euo pipefail

# Sparse, pinned source snapshot for the non-WLAN Creek module gap work.
DEST=${1:?usage: fetch-creek-gap-sources.sh <destination>}
REPO=https://github.com/kusonekoworld-max/kernel-creek-tree.git
REV=840921c8a66f4a5835b993b90d7e9192ccc52007

if [ -e "$DEST" ]; then
  echo "destination already exists: $DEST" >&2
  exit 1
fi
mkdir -p "$DEST"
git -C "$DEST" init -q
git -C "$DEST" remote add origin "$REPO"
git -C "$DEST" -c protocol.version=2 fetch --depth=1 --filter=blob:none origin "$REV"
git -C "$DEST" sparse-checkout init --cone
git -C "$DEST" sparse-checkout set \
  src/dataipa \
  src/datarmnet/core \
  src/datarmnet-ext/wlan \
  src/securemsm-kernel \
  src/mmrm-driver \
  src/video-clo \
  src/bt-kernel \
  src/kgsl-clo \
  src/touchscreen/lct_tp \
  src/xiaomi-touch \
  src/nt36xxx-spi \
  src/td4376-spi \
  src/display-drivers \
  src/xiaomi-hw \
  src/kernel/drivers/misc/mi-memory \
  src/kernel/drivers/thermal \
  src/kernel/drivers/mihw/millet
git -C "$DEST" checkout --detach -q FETCH_HEAD
test "$(git -C "$DEST" rev-parse HEAD)" = "$REV"
echo "[creek] gap sources pinned to $REV (WLAN source excluded)"
