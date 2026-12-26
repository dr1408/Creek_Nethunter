#!/usr/bin/env bash
# Convert the Xiaomi vendor_dlkm output to Creek's EROFS layout.
#
# The Xiaomi build creates a filesystem image with a versioned
# lib/modules/<release> directory.  Creek's shipped vendor_dlkm uses a flat
# lib/modules directory.  Do not package the raw Xiaomi image: extract it,
# select the profile's module inventory, flatten it, and rebuild EROFS.
set -euo pipefail

RAW=${1:?usage: $0 <raw-vendor-dlkm.img> <dist-dir> <stock-modules-dir> <profile> [report] [extra-root]}
DIST=${2:?usage: $0 <raw-vendor-dlkm.img> <dist-dir> <stock-modules-dir> <profile> [report] [extra-root]}
STOCK=${3:?usage: $0 <raw-vendor-dlkm.img> <dist-dir> <stock-modules-dir> <profile> [report] [extra-root]}
PROFILE=${4:?usage: $0 <raw-vendor-dlkm.img> <dist-dir> <stock-modules-dir> <profile> [report] [extra-root]}
REPORT=${5:-${DIST}/vendor-dlkm-erofs.txt}
EXTRA_ROOT=${6:-}

command -v debugfs >/dev/null || { echo 'debugfs is required' >&2; exit 1; }
command -v mkfs.erofs >/dev/null || { echo 'mkfs.erofs is required' >&2; exit 1; }
command -v fsck.erofs >/dev/null || { echo 'fsck.erofs is required' >&2; exit 1; }

mkdir -p "$DIST" "$(dirname "$REPORT")"
WORK=$(mktemp -d)
DIAG_DIR="$(dirname "$REPORT")/vendor-dlkm-erofs-debug"

repack_exit() {
  rc=$?
  if [ "$rc" -ne 0 ]; then
    # Preserve the command output in the uploaded artifacts.  The old script
    # removed this directory on failure, leaving GitHub with only exit code 1.
    mkdir -p "$DIAG_DIR"
    for log in debugfs.log mkfs.log fsck.log; do
      [ -f "$WORK/$log" ] && cp -f "$WORK/$log" "$DIAG_DIR/$log"
    done
    printf 'exit_code=%s\nraw=%s\nprofile=%s\n' "$rc" "$RAW" "$PROFILE" \
      > "$DIAG_DIR/status.txt"
    printf 'vendor_dlkm repack failed; diagnostics: %s\n' "$DIAG_DIR" >&2
  fi
  rm -rf -- "$WORK"
  exit "$rc"
}
trap repack_exit EXIT

EXTRACT="$WORK/extract"
STAGE="$WORK/stage"
mkdir -p "$EXTRACT" "$STAGE/lib/modules" "$STAGE/etc"

RAW_TYPE=$(file -b "$RAW")
case "$RAW_TYPE" in
  *ext2*|*ext3*|*ext4*) ;;
  *) echo "unsupported raw vendor_dlkm filesystem: $RAW_TYPE" >&2; exit 1 ;;
esac

if ! debugfs -R "rdump / $EXTRACT" "$RAW" >"$WORK/debugfs.log" 2>&1; then
  cat "$WORK/debugfs.log" >&2
  exit 1
fi
MODBASE="$EXTRACT/lib/modules"
MODROOT=$(find "$MODBASE" -mindepth 1 -maxdepth 1 -type d -print -quit || true)
[ -n "$MODROOT" ] || { echo 'versioned lib/modules directory not found' >&2; exit 1; }
KREL=$(basename "$MODROOT")

DEP="$MODROOT/modules.dep"
[ -s "$DEP" ] || { echo "missing modules.dep: $DEP" >&2; exit 1; }

declare -A ALLOW=()
if [ "$PROFILE" = stock ]; then
  while IFS= read -r name; do
    [ -n "$name" ] && ALLOW["$name"]=1
  done < <(sed -e 's/[[:space:]]*#.*$//' -e '/^[[:space:]]*$/d' \
      "$STOCK/vendor_dlkm.modules.load" | awk -F/ '{print $NF}' | sort -u)
fi

copied=0
skipped=0
while IFS= read -r rel; do
  [ -n "$rel" ] || continue
  rel=${rel#/}
  name=${rel##*/}
  if [ "$PROFILE" = stock ] && [ -z "${ALLOW[$name]+x}" ]; then
    skipped=$((skipped + 1))
    continue
  fi
  src="$MODROOT/$rel"
  dst="$STAGE/lib/modules/$rel"
  [ -f "$src" ] || { echo "modules.dep entry missing: $src" >&2; exit 1; }
  mkdir -p "$(dirname "$dst")"
  cp -a "$src" "$dst"
  copied=$((copied + 1))
done < <(awk -F: 'NF {print $1}' "$DEP")

# Preserve depmod metadata. Its paths are relative to lib/modules, so the
# version-directory flattening does not require rewriting the entries.
for f in "$MODROOT"/modules.*; do
  [ -f "$f" ] || continue
  cp -a "$f" "$STAGE/lib/modules/$(basename "$f")"
done

extra_paths=()
if [ "$PROFILE" = nethunter ]; then
  # These common-GKI modules are built outside the raw vendor_dlkm image.
  # Bring them into the NetHunter image instead of uploading them as
  # artifact-only test files.
  for name in tcp_bic tcp_htcp tcp_westwood; do
    found=""
    for root in "$EXTRA_ROOT/staging" "$EXTRA_ROOT/gki_kernel/common" "$EXTRA_ROOT/msm-kernel"; do
      [ -d "$root" ] || continue
      found=$(find "$root" -type f -name "$name.ko" -print -quit)
      [ -n "$found" ] && break
    done
    [ -n "$found" ] || { echo "NetHunter extra module not found: $name.ko" >&2; exit 1; }
    rel="extra/nethunter/tcp/$name.ko"
    mkdir -p "$STAGE/lib/modules/$(dirname "$rel")"
    cp -f "$found" "$STAGE/lib/modules/$rel"
    extra_paths+=("$rel")
  done

  # Rebuild depmod metadata after adding modules. The final image remains
  # flat at lib/modules; the temporary version directory is only for depmod.
  DEPMOD_ROOT="$WORK/depmod-root"
  DEPMOD_DIR="$DEPMOD_ROOT/lib/modules/$KREL"
  mkdir -p "$DEPMOD_DIR"
  cp -a "$STAGE/lib/modules/." "$DEPMOD_DIR/"
  if ! depmod -b "$DEPMOD_ROOT" "$KREL" >"$WORK/depmod.log" 2>&1; then
    cat "$WORK/depmod.log" >&2
    exit 1
  fi
  for f in "$DEPMOD_DIR"/modules.*; do
    [ -f "$f" ] || continue
    cp -f "$f" "$STAGE/lib/modules/$(basename "$f")"
  done
fi

if [ "$PROFILE" = stock ]; then
  # Keep the stock load/blocklist policy even if the builder emitted a
  # different ordering or blocklist.
  sed -e 's/[[:space:]]*#.*$//' -e '/^[[:space:]]*$/d' \
    "$STOCK/vendor_dlkm.modules.load" | awk -F/ '{print $NF}' | awk '!seen[$0]++' \
    > "$STAGE/lib/modules/modules.load"
  cp -a "$STOCK/vendor_dlkm.modules.blocklist" "$STAGE/lib/modules/modules.blocklist"
elif [ "$PROFILE" = nethunter ]; then
  # Keep only physical modules and remove duplicate entries. Vendor_boot owns
  # modules such as qrng/qseecom; they must not remain as phantom DLKM paths.
  LOAD_TMP="$WORK/modules.load"
  : > "$LOAD_TMP"
  while IFS= read -r rel; do
    rel=${rel%%#*}
    rel=$(printf '%s' "$rel" | sed -e 's/^[[:space:]]*//' -e 's/[[:space:]]*$//')
    [ -n "$rel" ] || continue
    [ -f "$STAGE/lib/modules/$rel" ] || continue
    grep -qxF "$rel" "$LOAD_TMP" || printf '%s\n' "$rel" >> "$LOAD_TMP"
  done < "$STAGE/lib/modules/modules.load"
  for rel in "${extra_paths[@]}"; do
    grep -qxF "$rel" "$LOAD_TMP" || printf '%s\n' "$rel" >> "$LOAD_TMP"
  done
  mv -f "$LOAD_TMP" "$STAGE/lib/modules/modules.load"
fi

CTX="$WORK/file_contexts"
printf '%s\n' \
  '/vendor_dlkm(/.*)?    u:object_r:vendor_file:s0' \
  '/vendor_dlkm/etc(/.*)?    u:object_r:vendor_configs_file:s0' > "$CTX"

# Build separately from the ext image.  Do not truncate the input until every
# validation has passed.  These options match the pinned erofs-utils v1.7.1
# build used by the reference Creek packer.
OUT="$DIST/vendor_dlkm.img"
OUT_TMP="$WORK/vendor_dlkm-erofs.img"
if ! mkfs.erofs \
  -zlz4hc,9 \
  -C16384 \
  -b4096 \
  -E legacy-compress \
  -T1230768000 \
  --all-root \
  --mount-point=/vendor_dlkm \
  --file-contexts="$CTX" \
  -U 00000000-0000-0000-0000-000000000000 \
  "$OUT_TMP" "$STAGE" >"$WORK/mkfs.log" 2>&1; then
  cat "$WORK/mkfs.log" >&2
  exit 1
fi
if ! fsck.erofs "$OUT_TMP" >"$WORK/fsck.log" 2>&1; then
  cat "$WORK/fsck.log" >&2
  exit 1
fi

physical=$(find "$STAGE/lib/modules" -type f -name '*.ko' | wc -l)
load_count=$(wc -l < "$STAGE/lib/modules/modules.load")
if [ "$PROFILE" = stock ] && [ "$physical" -ne "${#ALLOW[@]}" ]; then
  echo "stock EROFS module count mismatch: physical=$physical expected=${#ALLOW[@]}" >&2
  exit 1
fi

mv -f "$OUT_TMP" "$OUT"
if [ "$PROFILE" = nethunter ]; then
  # Publish the exact load list embedded in the rebuilt image. The workflow
  # verifier and uploaded diagnostics must describe the final image, not the
  # pre-repack builder output.
  cp -f "$STAGE/lib/modules/modules.load" "$DIST/vendor_dlkm.modules.load"
fi

{
  echo "profile=$PROFILE"
  echo "kernel_release=$KREL"
  echo "raw_filesystem=$RAW_TYPE"
  echo "raw_image=$RAW"
  echo "output=$OUT"
  echo "output_filesystem=$(file -b "$OUT")"
  echo "modules_from_modules_dep=$copied"
  echo "modules_skipped_by_stock_allowlist=$skipped"
  echo "physical_modules_in_image=$physical"
  echo "modules_load_entries=$load_count"
  if [ "$PROFILE" = nethunter ]; then
    echo "nethunter_extra_modules=${#extra_paths[@]}"
    printf 'nethunter_extra_path=%s\n' "${extra_paths[@]}"
  fi
  echo "layout=lib/modules"
  echo "fsck=passed"
} | tee "$REPORT"
