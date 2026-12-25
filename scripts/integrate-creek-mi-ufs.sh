#!/usr/bin/env bash
set -euo pipefail

# Wire the staged MI UFS implementation into the kernel's Qualcomm UFS
# composite module before build.sh compiles the kernel and external modules.
GAP_SRC=${1:?usage: integrate-creek-mi-ufs.sh <gap-src> <kernel-platform>}
KP=${2:?usage: integrate-creek-mi-ufs.sh <gap-src> <kernel-platform>}
GAP_SRC=$(cd "$GAP_SRC" && pwd)
KP=$(cd "$KP" && pwd)
MSM_KERNEL="$KP/msm-kernel"
UFS_DIR="$MSM_KERNEL/drivers/scsi/ufs"
MI_UFS_SRC="$GAP_SRC/kernel/drivers/scsi/mi_ufs"
MI_UFS_LINK="$MSM_KERNEL/drivers/scsi/mi_ufs"
GAP_SD_HEADER="$GAP_SRC/kernel/drivers/scsi/sd.h"
KERNEL_SD_HEADER="$MSM_KERNEL/drivers/scsi/sd.h"
MAKEFILE="$UFS_DIR/Makefile"

test -f "$MAKEFILE" || { echo "missing UFS Makefile: $MAKEFILE" >&2; exit 1; }
test -f "$MI_UFS_SRC/mi_ufshcd.c" || { echo "missing staged MI UFS source: $MI_UFS_SRC" >&2; exit 1; }
test -f "$KERNEL_SD_HEADER" || { echo "missing Creek SCSI header: $KERNEL_SD_HEADER" >&2; exit 1; }
grep -q '^obj-$(CONFIG_SCSI_UFS_QCOM).*ufs_qcom\.o' "$MAKEFILE" || {
	echo "unexpected UFS Makefile: Qualcomm composite target not found" >&2
	exit 1
}

if [ -L "$MI_UFS_LINK" ]; then
	[ "$(readlink -f "$MI_UFS_LINK")" = "$(readlink -f "$MI_UFS_SRC")" ] || {
		echo "MI UFS link points elsewhere: $MI_UFS_LINK" >&2
		exit 1
	}
elif [ -e "$MI_UFS_LINK" ]; then
	echo "refusing to replace existing MI UFS path: $MI_UFS_LINK" >&2
	exit 1
else
	ln -s "$MI_UFS_SRC" "$MI_UFS_LINK"
fi

# The FFU source uses a source-relative include for the private SCSI disk
# header. Resolve it against Creek's exact kernel tree, not a donor copy.
if [ -L "$GAP_SD_HEADER" ]; then
	[ "$(readlink -f "$GAP_SD_HEADER")" = "$(readlink -f "$KERNEL_SD_HEADER")" ] || {
		echo "staged SCSI header link points elsewhere: $GAP_SD_HEADER" >&2
		exit 1
	}
elif [ -e "$GAP_SD_HEADER" ]; then
	echo "refusing to replace staged SCSI header: $GAP_SD_HEADER" >&2
	exit 1
else
	ln -s "$KERNEL_SD_HEADER" "$GAP_SD_HEADER"
fi

python3 - "$MAKEFILE" <<'PY'
from pathlib import Path
import sys

path = Path(sys.argv[1])
text = path.read_text()
anchor = "ufs_qcom-y += ufs-qcom.o\n"
if text.count(anchor) != 1:
    raise SystemExit("expected exactly one ufs_qcom-y += ufs-qcom.o anchor")
lines = [
    "ufs_qcom-y += ../mi_ufs/mi_ufshcd-pltfrm.o",
    "# Creek MI UFS integration; keep the vendor implementation in ufs_qcom.",
    "ufs_qcom-y += ../mi_ufs/mi_ufshcd.o ../mi_ufs/mi_ufs-sysfs.o ../mi_ufs/ffu/mi_ufs_ffu.o",
    "ufs_qcom-y += $(addprefix ../mi_ufs/cld/,mi_cld_sysfs.o mi_cld.o hynix_cld.o samsung_cld.o kioxia_cld.o micron_cld.o wdc_cld.o ymtc_cld.o hg_cld.o)",
    "ufs_qcom-$(CONFIG_DEBUG_FS) += ../mi_ufs/mi_ufs-debugfs.o",
    "ufs_qcom-$(CONFIG_SCSI_UFS_BSG) += ../mi_ufs/mi_ufs_bsg.o",
    "ufs_qcom-$(CONFIG_SCSI_UFS_CRYPTO) += ../mi_ufs/mi_ufshcd-crypto.o",
    "ufs_qcom-$(CONFIG_SCSI_UFS_HPB) += ../mi_ufs/mi_ufshpb.o",
    "# The MI core carries WLUN callbacks unused by Creek's stock config.",
    "CFLAGS_../mi_ufs/mi_ufshcd.o += -Wno-unused-function",
]
add = [line for line in lines if line not in text]
if add:
    text = text.replace(anchor, anchor + "\n".join(add) + "\n", 1)
path.write_text(text)
PY

# Fail early on a partial/duplicate integration rather than allowing an opaque
# compiler or modpost failure later in the workflow.
for object in \
	'ufs_qcom-y += ../mi_ufs/mi_ufshcd-pltfrm.o' \
	'ufs_qcom-y += ../mi_ufs/mi_ufshcd.o ../mi_ufs/mi_ufs-sysfs.o ../mi_ufs/ffu/mi_ufs_ffu.o' \
	'ufs_qcom-$(CONFIG_DEBUG_FS) += ../mi_ufs/mi_ufs-debugfs.o' \
	'CFLAGS_../mi_ufs/mi_ufshcd.o += -Wno-unused-function'; do
	grep -qF "$object" "$MAKEFILE" || { echo "MI UFS integration missing: $object" >&2; exit 1; }
done

echo "[creek] MI UFS objects wired into ufs_qcom; FFU and debugfs objects follow kernel config"
