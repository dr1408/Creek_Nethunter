#!/usr/bin/env bash
set -euo pipefail

# Recreate the source-tree aliases expected by Qualcomm's out-of-tree Kbuilds.
# The fetched sources stay in work/creek-module-gap; none are copied into the
# kernel source checkout or committed to this repository.
GAP_SRC=${1:?usage: prepare-creek-gap-links.sh <gap-src> <kernel-platform> <work-root>}
KP=${2:?usage: prepare-creek-gap-links.sh <gap-src> <kernel-platform> <work-root>}
WORK=${3:?usage: prepare-creek-gap-links.sh <gap-src> <kernel-platform> <work-root>}
MSM_KERNEL="$KP/msm-kernel"
OPEN_SOURCE="$WORK/vendor/qcom/opensource"

for path in \
  "$GAP_SRC/dataipa/drivers/platform/msm/Kbuild" \
  "$GAP_SRC/display-drivers/msm/Kbuild" \
  "$GAP_SRC/display-drivers/msm/mi_disp/mi_sde_connector.h" \
  "$GAP_SRC/securemsm-kernel/smcinvoke/trace_smcinvoke.h" \
  "$KP/vendor/qcom/opensource/wlan/platform/inc"; do
	[ -e "$path" ] || { echo "missing gap-build input: $path" >&2; exit 1; }
done

link_source() {
	local source=$1 destination=$2
	mkdir -p "$(dirname "$destination")"
	if [ -L "$destination" ]; then
		ln -sfn "$source" "$destination"
	elif [ -e "$destination" ]; then
		# Do not overwrite a real source directory from repo sync. It is valid
		# only if it already exposes the expected Kbuild input.
		[ -e "$destination/$3" ] || {
			echo "refusing to replace unexpected source path: $destination" >&2
			exit 1
		}
	else
		ln -s "$source" "$destination"
	fi
}

# TRACE_INCLUDE_PATH in these Qualcomm sources is resolved relative to
# msm-kernel/include/trace and intentionally walks out to $WORK/vendor/... .
link_source "$GAP_SRC/securemsm-kernel" \
	"$OPEN_SOURCE/securemsm-kernel" smcinvoke/trace_smcinvoke.h
link_source "$GAP_SRC/dataipa" "$OPEN_SOURCE/dataipa" drivers/platform/msm/Kbuild

# DataIPA's Kbuild and trace headers also use the legacy sibling/techpack
# layouts depending on Creek's architecture and CONFIG_IPA_VENDOR_DLKM.
link_source "$GAP_SRC/dataipa" "$KP/dataipa" drivers/platform/msm/Kbuild
link_source "$GAP_SRC/dataipa" "$MSM_KERNEL/techpack/dataipa" config/dataipa_GKI.conf

# Millet's binder shim includes the private binder header through the legacy
# drivers/mihw/millet/../../android path. Use Creek's matching kernel headers.
link_source "$MSM_KERNEL/drivers/android" \
	"$GAP_SRC/kernel/drivers/android" binder_internal.h
link_source "$MSM_KERNEL/kernel" \
	"$GAP_SRC/kernel/kernel" cgroup/cgroup-internal.h

# bt-kernel's pwr Makefile resolves these sibling source paths from BT_ROOT.
link_source "$KP/vendor/qcom/opensource/wlan/platform" \
	"$GAP_SRC/wlan-platform" inc

echo "[creek] gap source aliases ready; display source and MI header verified"
