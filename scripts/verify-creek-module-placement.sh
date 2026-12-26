#!/usr/bin/env bash
set -euo pipefail

ROOT=${1:?workspace root is required}
OUT=${2:?output directory is required}
DIST=${3:?dist directory is required}
STOCK=${4:?stock module-list directory is required}
REPORT=${5:?report path is required}
PROFILE=${CREEK_BUILD_PROFILE:-stock}

sections=(vendor_boot vendor_boot_recovery vendor_dlkm system_dlkm)
stock_lists=("$STOCK/vendor_boot.modules.load" "$STOCK/vendor_boot.modules.load.recovery"
             "$STOCK/vendor_dlkm.modules.load" "$STOCK/system_dlkm.modules.load")
generated_lists=("$DIST/vendor_boot.modules.load" "$DIST/vendor_boot.modules.load.recovery"
                 "$DIST/vendor_dlkm.modules.load" "$DIST/system_dlkm.modules.load")
for list in "${stock_lists[@]}"; do
  test -s "$list" || { echo "missing stock list: $list" >&2; exit 1; }
done
for image in vendor_boot.img vendor_dlkm.img system_dlkm.img; do
  test -s "$DIST/$image" || { echo "missing required output: $DIST/$image" >&2; exit 1; }
done

tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
for root in "$OUT/staging" "$OUT/gki_kernel/common" "$OUT/msm-kernel"; do
  if [ -d "$root" ]; then
    find "$root" -type f -name '*.ko' -printf '%f\n'
  fi
done | sort -u > "$tmp/built"
test -s "$tmp/built" || { echo 'no built .ko files found' >&2; exit 1; }

normalize_list() {
  sed -e 's/[[:space:]]*#.*$//' -e '/^[[:space:]]*$/d' "$1" |
    awk -F/ '{gsub(/^[[:space:]]+|[[:space:]]+$/, "", $NF); print $NF}' | sort -u
}
for i in "${!sections[@]}"; do
  section=${sections[$i]}
  normalize_list "${stock_lists[$i]}" > "$tmp/$section.stock"
  comm -12 "$tmp/$section.stock" "$tmp/built" > "$tmp/$section.built"
  comm -23 "$tmp/$section.stock" "$tmp/built" > "$tmp/$section.missing-build"
  if [ -f "${generated_lists[$i]}" ]; then
    normalize_list "${generated_lists[$i]}" > "$tmp/$section.generated"
    comm -23 "$tmp/$section.stock" "$tmp/$section.generated" > "$tmp/$section.missing-load"
    comm -13 "$tmp/$section.stock" "$tmp/$section.generated" > "$tmp/$section.extra-load"
    comm -23 "$tmp/$section.generated" "$tmp/built" > "$tmp/$section.unbuilt-load"
  fi
done

comm -12 "$tmp/vendor_boot.stock" "$tmp/vendor_dlkm.stock" > "$tmp/stock-overlap"

# Summarize missing modules across all stock partitions. Per-partition lists
# intentionally remain authoritative; the union avoids double-counting names
# that are required by more than one partition.
cat "$tmp/vendor_boot.missing-build" \
    "$tmp/vendor_boot_recovery.missing-build" \
    "$tmp/vendor_dlkm.missing-build" \
    "$tmp/system_dlkm.missing-build" | sort -u > "$tmp/missing-build.unique"
missing_build_entries=0
for section in "${sections[@]}"; do
  missing_build_entries=$((missing_build_entries + $(wc -l < "$tmp/$section.missing-build")))
done

mkdir -p "$(dirname "$REPORT")" "$DIST"
{
  echo "Creek $PROFILE module inventory comparison"
  echo "workspace=$ROOT"
  echo "built_unique_modules=$(wc -l < "$tmp/built")"
  echo 'Comparison uses module basenames and generated load lists, not image contents or binary identity.'
  echo
  echo '[overall missing from build]'
  echo "missing_from_build_partition_entries=$missing_build_entries"
  echo "missing_from_build_unique_modules=$(wc -l < "$tmp/missing-build.unique")"
  echo "missing_from_build_repeated_entries=$((missing_build_entries - $(wc -l < "$tmp/missing-build.unique")))"
  cat "$tmp/missing-build.unique"
  for i in "${!sections[@]}"; do
    section=${sections[$i]}
    echo
    echo "[$section]"
    echo "stock_list=${stock_lists[$i]}"
    echo "generated_list=${generated_lists[$i]}"
    echo "stock_count=$(wc -l < "$tmp/$section.stock")"
    echo "stock_built=$(wc -l < "$tmp/$section.built")"
    echo "stock_missing_from_build=$(wc -l < "$tmp/$section.missing-build")"
    if [ -f "$tmp/$section.generated" ]; then
      echo "generated_count=$(wc -l < "$tmp/$section.generated")"
      echo "stock_missing_from_generated_load=$(wc -l < "$tmp/$section.missing-load")"
      echo "generated_extra_vs_stock=$(wc -l < "$tmp/$section.extra-load")"
      echo "generated_unbuilt=$(wc -l < "$tmp/$section.unbuilt-load")"
    else
      echo 'generated_list_status=missing; placement could not be checked'
    fi
    echo "[$section: missing from build]"
    cat "$tmp/$section.missing-build"
    if [ -f "$tmp/$section.generated" ]; then
      echo "[$section: missing from generated load list]"
      cat "$tmp/$section.missing-load"
      echo "[$section: generated extra vs stock]"
      cat "$tmp/$section.extra-load"
      echo "[$section: generated entries not found in build]"
      cat "$tmp/$section.unbuilt-load"
    fi
  done
  if [ -f "$tmp/vendor_boot.generated" ] && [ -f "$tmp/vendor_dlkm.generated" ]; then
    echo
    echo '[generated vendor_boot/vendor_dlkm overlap; placement collision check]'
    comm -12 "$tmp/vendor_boot.generated" "$tmp/vendor_dlkm.generated" > "$tmp/overlap"
    cat "$tmp/overlap"
    echo "overlap_count=$(wc -l < "$tmp/overlap")"
    echo 'stock_expected_overlap:'
    cat "$tmp/stock-overlap"
  fi
} > "$REPORT"

for i in "${!sections[@]}"; do
  cp -f "${stock_lists[$i]}" "$DIST/stock.${sections[$i]}.modules.load"
done
for section in "${sections[@]}"; do
  if [ -s "$tmp/$section.unbuilt-load" ]; then
    echo "generated $section load list contains modules not found in build" >&2
    cat "$tmp/$section.unbuilt-load" >&2
    exit 1
  fi
done

if [ "$PROFILE" = nethunter ]; then
  # NetHunter extras are allowed, but the three common-GKI TCP modules must
  # be real vendor_dlkm entries rather than artifact-only copies.
  for name in tcp_bic tcp_htcp tcp_westwood; do
    grep -Eq "(^|/)extra/nethunter/tcp/${name}\.ko([[:space:]]|$)" "${generated_lists[2]}" || {
      echo "NetHunter extra missing from vendor_dlkm.modules.load: ${name}.ko" >&2
      exit 1
    }
    grep -qx "${name}.ko" "$tmp/built" || {
      echo "NetHunter extra missing from build: ${name}.ko" >&2
      exit 1
    }
  done

  # Only modules intentionally shared with vendor_boot may be absent from the
  # NetHunter vendor_dlkm list. Any other stock vendor_dlkm omission is a
  # packaging error, including modules compiled but trimmed before the final
  # vendor_dlkm inventory was generated.
  if [ -s "$tmp/vendor_dlkm.missing-load" ]; then
    unexpected_missing=$(comm -23 "$tmp/vendor_dlkm.missing-load" "$tmp/stock-overlap")
    if [ -n "$unexpected_missing" ]; then
      echo 'NetHunter vendor_dlkm is missing non-overlap stock modules:' >&2
      printf '%s\n' "$unexpected_missing" >&2
      exit 1
    fi
  fi
fi
cat "$REPORT"
if [ -f "$tmp/overlap" ] && [ -n "$(comm -23 "$tmp/overlap" "$tmp/stock-overlap")" ]; then
  echo 'unexpected vendor_boot/vendor_dlkm overlap detected' >&2
  comm -23 "$tmp/overlap" "$tmp/stock-overlap" >&2
  exit 1
fi
if [ "${CREEK_STOCK_DLKM_EXACT:-0}" = 1 ]; then
  for section in "${sections[@]}"; do
    if [ ! -f "$tmp/$section.generated" ] || [ -s "$tmp/$section.missing-build" ] ||
       [ -s "$tmp/$section.missing-load" ] || [ -s "$tmp/$section.extra-load" ]; then
      echo "stock $section module inventory/placement differs from the stock list" >&2
      exit 1
    fi
  done
  if ! cmp -s "$tmp/overlap" "$tmp/stock-overlap"; then
    echo 'stock cross-partition overlap is missing or incomplete' >&2
    exit 1
  fi
fi
echo 'Module inventory comparison completed'
