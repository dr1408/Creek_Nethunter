#!/usr/bin/env bash
# Build a profile-labelled AnyKernel3 ZIP from the verified Image and EROFS
# vendor_dlkm image.  vendor_boot is deliberately not included or flashed.
# The AK3 template is repository-owned and comes from the known-good Creek
# ZIP.  Do not clone AnyKernel3 at build time: that changes the flash tools.
set -euo pipefail

DIST=${1:?usage: $0 <dist-dir> <profile> <artifact-dir>}
PROFILE=${2:?usage: $0 <dist-dir> <profile> <artifact-dir>}
ARTIFACTS=${3:?usage: $0 <dist-dir> <profile> <artifact-dir>}

IMAGE="$DIST/Image"
VDIMG="$DIST/vendor_dlkm.img"
[ -s "$IMAGE" ] || { echo "missing Image: $IMAGE" >&2; exit 1; }
[ -s "$VDIMG" ] || { echo "missing vendor_dlkm.img: $VDIMG" >&2; exit 1; }

command -v zip >/dev/null || { echo 'zip is required' >&2; exit 1; }
command -v python3 >/dev/null || { echo 'python3 is required' >&2; exit 1; }

mkdir -p "$ARTIFACTS"
WORK=$(mktemp -d)
trap 'rm -rf -- "$WORK"' EXIT
AK3="$WORK/ak3"
TEMPLATE=${CREEK_AK3_TEMPLATE:-$(cd "$(dirname "$0")/.." && pwd)/ak3-template}
[ -d "$TEMPLATE/tools" ] || { echo "missing AK3 template: $TEMPLATE" >&2; exit 1; }
cp -a "$TEMPLATE/." "$AK3/"
rm -rf "$AK3/.git" "$AK3/modules" "$AK3/Image" "$AK3/vendor_dlkm.img"
cp "$IMAGE" "$AK3/Image"
cp "$VDIMG" "$AK3/vendor_dlkm.img"

# httools_static is an Android ARM64 binary and cannot be executed on the
# x86_64 GitHub runner.  Verify the exact known-good v3.2.0 payload without
# executing it; the binary is run later by AK3 on the target device.
EXPECTED_HTTOOLS_SHA256=9f7285341423ca02e1ff54a05b757db8bb09cfa36802879db3b358ae5a6c96aa
if [ ! -x "$AK3/tools/httools_static" ]; then
  echo 'AK3 httools_static is missing or not executable' >&2
  exit 1
fi
actual_httools_sha256=$(sha256sum "$AK3/tools/httools_static" | awk '{print $1}')
if [ "$actual_httools_sha256" != "$EXPECTED_HTTOOLS_SHA256" ]; then
  echo 'AK3 template does not contain the verified httools v3.2.0 bundle' >&2
  echo "expected: $EXPECTED_HTTOOLS_SHA256" >&2
  echo "actual:   $actual_httools_sha256" >&2
  exit 1
fi

if [ "$PROFILE" = stock ]; then
  KERNEL_STRING='Creek stock kernel 5.15.167 + EROFS vendor_dlkm'
  BANNER=$(cat <<'EOF'
####################################
#                                  #
#    ____ ____  _____ _____ _  __  #
#   / ___|  _ \| ____| ____| |/ /  #
#  | |   | |_) |  _| |  _| | ' /   #
#  | |___|  _ <| |___| |___| . \   #
#   \____|_| \_\_____|_____|_|\_\  #
#                                  #
################ CREEK #############
   Device="Creek"
   Kernel="Creek stock kernel 5.15.167"
   Package="Image + EROFS vendor_dlkm"
   Author="https://github.com/dr1408"
EOF
  )
  ZIP="$ARTIFACTS/Creek-Stock-gki-AK3.zip"
else
  KERNEL_STRING='Creek NetHunter kernel 5.15.167 + EROFS vendor_dlkm'
  BANNER=$(cat <<'EOF'
#############################################################
#                                                           #
#   _   _ _____ _____ _   _ _   _ _   _ _____ _____ ____    #
#  | \ | | ____|_   _| | | | | | | \ | |_   _| ____|  _ \   #
#  |  \| |  _|   | | | |_| | | | |  \| | | | |  _| | |_) |  #
#  | |\  | |___  | | |  _  | |_| | |\  | | | | |___|  _ <   #
#  |_| \_|_____| |_| |_| |_|\___/|_| \_| |_| |_____|_| \_\  #
#                                                           #
######################## NETHUNTER ##########################
   Device="Creek"
   Kernel="NetHunter kernel 5.15.167"
   Package="Image + EROFS vendor_dlkm"
   Author="https://github.com/dr1408"
EOF
  )
  ZIP="$ARTIFACTS/Creek-Nethunter-gki-AK3.zip"
fi
printf '%s\n' "$BANNER" > "$AK3/banner"

# Keep the known-good anykernel.sh flow and make only the profile/check
# changes. This deliberately preserves its lowercase AK3 variables and
# split_boot -> flash_boot -> flash_generic flow.
python3 - "$AK3/anykernel.sh" "$KERNEL_STRING" "$PROFILE" <<'PY_AK3'
import sys
from pathlib import Path

path, kernel_string, profile = sys.argv[1:]
p = Path(path)
s = p.read_text()
s = s.replace("## Creek stock kernel Image + EROFS vendor_dlkm image", f"## Creek {profile} kernel Image + EROFS vendor_dlkm image")
s = s.replace("kernel.string=Creek Stock Kernel 5.15.167 + EROFS vendor_dlkm", f"kernel.string={kernel_string}")
s = s.replace('ui_print \"  -> Flashing Creek stock kernel Image\"', f'ui_print \"  -> Creek {profile} kernel\"')
s = s.replace('ui_print \"  -> Creek stock kernel installed\"', f'ui_print \"  -> Creek {profile} kernel installed\"')
p.write_text(s)
PY_AK3

(cd "$AK3" && zip -q -9 -r "$ZIP" . -x '*.zip')
sha256sum "$ZIP" | tee "$ARTIFACTS/$(basename "$ZIP").sha256"
unzip -t "$ZIP" >/dev/null
echo "Created $ZIP"
