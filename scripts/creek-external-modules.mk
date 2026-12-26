# Xiaomi Creek external-module stage. build.sh supplies KERNEL_SRC, O,
# INSTALL_MOD_PATH and KBUILD_MIXED_TREE.

SHELL := /bin/bash
CREEK_BUILD_PROFILE ?= nethunter
KERNEL_SRC ?= $(error KERNEL_SRC is required)
O ?= $(error O is required)
INSTALL_MOD_PATH ?= $(error INSTALL_MOD_PATH is required)
KBUILD_MIXED_TREE ?=
CREEK_DIST_DIR ?= $(abspath $(O)/../../dist)

# build.sh may invoke this makefile while KERNEL_SRC still points at common.
# External vendor modules must use Xiaomi's msm-kernel as the source and the
# GKI output through KBUILD_MIXED_TREE.
VENDOR_KERNEL_SRC := $(if $(findstring /msm-kernel,$(KERNEL_SRC)),$(KERNEL_SRC),$(abspath $(KERNEL_SRC)/../msm-kernel))
KP := $(abspath $(VENDOR_KERNEL_SRC)/..)
WLAN_PLATFORM := $(KP)/vendor/qcom/opensource/wlan/platform
WLAN_QCACLD := $(KP)/vendor/qcom/opensource/wlan/qcacld-3.0
CAMERA := $(KP)/vendor/qcom/opensource/camera-kernel
AUDIO := $(KP)/vendor/qcom/opensource/audio-kernel
NETHUNTER_DIR := $(KP)/nethunter-external
RTW88 := $(NETHUNTER_DIR)/rtw88
RTW88_REVISION := a56bcd26e770257612a0803249cbd4095fc6feca
RTL8XXXU := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../rtl)
GAP_SRC ?= $(if $(CREEK_GAP_SRC),$(CREEK_GAP_SRC),$(abspath $(KP)/../creek-module-gap/src))
DISPLAY_ROOT := $(GAP_SRC)/display-drivers
DISPLAY := $(DISPLAY_ROOT)/msm
GAP_DATAIPA := $(GAP_SRC)/dataipa/drivers/platform/msm
GAP_RMNET_CORE := $(GAP_SRC)/datarmnet/core
GAP_RMNET_WLAN := $(GAP_SRC)/datarmnet-ext/wlan
GAP_SECUREMSM := $(GAP_SRC)/securemsm-kernel
GAP_MMRM := $(GAP_SRC)/mmrm-driver
GAP_VIDEO := $(GAP_SRC)/video-clo
GAP_BT := $(GAP_SRC)/bt-kernel
GAP_KGSL := $(GAP_SRC)/kgsl-clo
GAP_LCT_TP := $(GAP_SRC)/touchscreen/lct_tp
GAP_XIAOMI_TP := $(GAP_SRC)/xiaomi-touch
GAP_NT36672 := $(GAP_SRC)/nt36xxx-spi
GAP_TD4376 := $(GAP_SRC)/td4376-spi
GAP_XIAOMI_HW := $(GAP_SRC)/xiaomi-hw
GAP_MI_MEMORY := $(GAP_SRC)/kernel/drivers/misc/mi-memory
GAP_MI_THERMAL := $(GAP_SRC)/kernel/drivers/thermal
GAP_MILLET := $(GAP_SRC)/kernel/drivers/mihw/millet

WLAN_PLATFORM_SYMVERS := $(WLAN_PLATFORM)/Module.symvers
DISPLAY_SYMVERS := $(O)/../vendor/qcom/opensource/display-drivers/Module.symvers
# KBUILD_MIXED_TREE supplies the common GKI vmlinux symbols to this
# vendor build. Do not pass vmlinux.symvers again: older Creek Kbuild then
# sees every built-in export twice during modpost.
# The matching Creek config disables CONFIG_WERROR because the BSP has
# existing warnings under the pinned Clang. The stock-derived kernel config
# keeps WERROR=y, so disable it only for these external-module invocations;
# this does not change the kernel config or module ABI.
COMMON_ARGS := ARCH=arm64 LLVM=1 KERNEL_SRC=$(VENDOR_KERNEL_SRC) O=$(O) KBUILD_MIXED_TREE=$(KBUILD_MIXED_TREE) CONFIG_WERROR=n

# MiCode's blair GKI build passes this complete platform configuration to
# both the platform modules and QCACLD through WLAN_PLATFORM_KBUILD_OPTIONS.
# Keep one source here so the two independent wrapper invocations cannot
# select different ICNSS2/SNOC configurations.
WLAN_PROFILE := blair_gki_wlan
WLAN_PLATFORM_KCONFIG := CONFIG_CNSS_OUT_OF_TREE=y CONFIG_ICNSS2=m CONFIG_ICNSS2_QMI=y CONFIG_CNSS_QMI_SVC=m CONFIG_CNSS_GENL=m CONFIG_WCNSS_MEM_PRE_ALLOC=m CONFIG_CNSS_UTILS=m
# Bazel force-includes config_to_feature.h, which maps CONFIG_* options from
# blair_gki_wlan_defconfig to the legacy feature macros used by QCACLD code.
# Standalone Kbuild does not include that file globally, so add it through
# KCFLAGS and bridge only the object-selection variables Kbuild cannot infer.
WLAN_QCACLD_KCONFIG := CONFIG_IPA_WDI_UNIFIED_API=y CONFIG_REMOVE_PKT_LOG=n CONFIG_PKT_LOG=y CONFIG_PKTLOG_LEGACY=y CONFIG_NL80211_TESTMODE=y CONFIG_WLAN_DEBUGFS=y CONFIG_QCA_WIFI_FTM=y CONFIG_QCA_WIFI_FTM_NL80211=y CONFIG_CFG80211_SINGLE_NETDEV_MULTI_LINK_SUPPORT=y CONFIG_CFG80211_RU_PUNCT_NOTIFY=y QCA_WIFI_FTM_NL80211=y WLAN_OPEN_SOURCE=y BUILD_DEBUG_VERSION=y BUILD_DIAG_VERSION=y
WLAN_QCACLD_KCFLAGS := KCFLAGS=-Wno-macro-redefined\ -DCFG80211_SINGLE_NETDEV_MULTI_LINK_SUPPORT=1\ -DCONFIG_IPA_WDI_UNIFIED_API=1\ -include\ $(WLAN_QCACLD)/configs/default_config.h\ -include\ $(WLAN_QCACLD)/configs/creek_blair_gki_autoconf.h\ -include\ $(WLAN_QCACLD)/configs/config_to_feature.h


.PHONY: all wlan-platform wlan-qcacld display camera audio rtw88 rtl8xxxu external-dt creek-gap-modules gap-securemsm gap-mmrm gap-dataipa gap-rmnet-core gap-rmnet-wlan gap-video gap-bt gap-kgsl gap-lct-tp gap-xiaomi-tp gap-nt36672 gap-td4376 gap-xiaomi-hw gap-mi-memory gap-mi-thermal gap-millet
# Every external module re-enters the same msm-kernel O= directory. Parallel
# recursive Kbuild invocations race while generating shared kernel files.
.NOTPARALLEL: all wlan-platform wlan-qcacld display camera audio rtw88 rtl8xxxu external-dt creek-gap-modules gap-securemsm gap-mmrm gap-dataipa gap-rmnet-core gap-rmnet-wlan gap-video gap-bt gap-kgsl gap-lct-tp gap-xiaomi-tp gap-nt36672 gap-td4376 gap-xiaomi-hw gap-mi-memory gap-mi-thermal gap-millet
ifeq ($(CREEK_BUILD_PROFILE),stock)
all: wlan-platform wlan-qcacld display camera audio creek-gap-modules external-dt
else
all: wlan-platform wlan-qcacld display camera audio creek-gap-modules rtw88 rtl8xxxu external-dt
endif

# Opt-in snapshot, before any external WLAN compilation. The workflow uploads
# it even if the subsequent driver compilation fails.
.PHONY: wlan-baseline
wlan-platform: wlan-baseline
wlan-baseline:
	@if [ -n "$(CREEK_WLAN_BASELINE_DIR)" ]; then \
		python3 "$(abspath $(dir $(lastword $(MAKEFILE_LIST))))/creek-wlan-baseline.py" save \
			--work "$(abspath $(KP)/..)" --out "$(abspath $(O)/..)" \
			--builder "$(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)" \
			--baseline "$(CREEK_WLAN_BASELINE_DIR)"; \
	fi

wlan-qcacld: wlan-platform

define build_module
	@echo "[creek] building $(1)"
	# Use Xiaomi's wrapper Makefile so it supplies WLAN_ROOT,
	# WLAN_PLATFORM_ROOT, DISPLAY_ROOT, and AUDIO_ROOT correctly.
	# Enter the module directory before invoking its wrapper. Xiaomi's wrappers
	# use PWD when deriving M, so make -C would leave PWD pointing at KP.
	cd $(2) && $(if $(6),export $(6);,) $(MAKE) M=$(2) $(COMMON_ARGS) $(4) all
	cd $(2) && $(if $(6),export $(6);,) $(MAKE) M=$(2) $(COMMON_ARGS) $(4) INSTALL_MOD_PATH=$(INSTALL_MOD_PATH) INSTALL_MOD_DIR=extra/$(5) modules_install
endef

wlan-platform:
	$(call build_module,wlan platform,$(WLAN_PLATFORM),../vendor/qcom/opensource/wlan/platform,USE_EXTERNAL_CONFIGS=1 $(WLAN_PLATFORM_KCONFIG),vendor/qcom/opensource/wlan/platform)

wlan-qcacld:
	$(call build_module,qcacld-3.0,$(WLAN_QCACLD),../vendor/qcom/opensource/wlan/qcacld-3.0,WLAN_CHIPSET=qca_cld3 MODNAME=wlan DEVNAME=wlan WLAN_CTRL_NAME=wlan $(WLAN_QCACLD_KCFLAGS) KBUILD_EXTRA='WLAN_PROFILE=$(WLAN_PROFILE) MODNAME=wlan DEVNAME=wlan WLAN_CTRL_NAME=wlan $(WLAN_PLATFORM_KCONFIG) $(WLAN_QCACLD_KCONFIG)' KBUILD_EXTRA_SYMBOLS='$(WLAN_PLATFORM_SYMVERS)',vendor/qcom/opensource/wlan/qcacld-3.0)
	@echo "[creek] normalizing qcacld filename to stock qca_cld3_wlan.ko"
	@set -e; \
	for ko in $$(find "$(INSTALL_MOD_PATH)/lib/modules" -type f -path '*/extra/vendor/qcom/opensource/wlan/qcacld-3.0/wlan.ko' 2>/dev/null); do \
		mv -f "$$ko" "$${ko%/wlan.ko}/qca_cld3_wlan.ko"; \
	done; \
	find "$(INSTALL_MOD_PATH)/lib/modules" -type f -name 'modules.order*' -exec sed -i \
		-e 's#extra/vendor/qcom/opensource/wlan/qcacld-3.0/wlan\.ko#extra/vendor/qcom/opensource/wlan/qcacld-3.0/qca_cld3_wlan.ko#g' \
		-e 's#vendor/qcom/opensource/wlan/qcacld-3.0/wlan\.ko#vendor/qcom/opensource/wlan/qcacld-3.0/qca_cld3_wlan.ko#g' {} + 2>/dev/null || true; \
	for kdir in "$(INSTALL_MOD_PATH)"/lib/modules/*; do \
		[ -d "$$kdir" ] || continue; \
		depmod -b "$(INSTALL_MOD_PATH)" "$$(basename "$$kdir")"; \
	done

# Creek's MiCode display checkout omits the MI display subtree required by
# MI_DISPLAY_MODIFY. Use the pinned Creek-compatible display source fetched
# with the module-gap snapshot; compile it against Creek's msm-kernel and GKI output.
# Build the module directory directly and keep installation under the stock
# vendor/qcom/opensource/display-drivers path.
# MODPOST_WARN is temporary until the matching MMRM/SecureMSM Module.symvers
# providers are integrated; missing build output itself must never be silent.
display: gap-mmrm gap-securemsm gap-lct-tp
	@echo "[creek] building display msm_drm from $(DISPLAY)"
	$(MAKE) -C $(VENDOR_KERNEL_SRC) M=$(DISPLAY) $(COMMON_ARGS) DISPLAY_ROOT=$(DISPLAY_ROOT) MODNAME=msm_drm BOARD_PLATFORM=bengal CONFIG_DRM_MSM=m KBUILD_MODPOST_WARN=1 'KBUILD_EXTRA_SYMBOLS=$(GAP_MMRM)/Module.symvers $(GAP_SECUREMSM)/Module.symvers $(GAP_LCT_TP)/Module.symvers' modules
	@test -s "$(DISPLAY)/msm_drm.ko" || { echo "[creek] display target succeeded but msm_drm.ko was not produced" >&2; exit 1; }
	$(MAKE) -C $(VENDOR_KERNEL_SRC) M=$(DISPLAY) $(COMMON_ARGS) DISPLAY_ROOT=$(DISPLAY_ROOT) MODNAME=msm_drm BOARD_PLATFORM=bengal CONFIG_DRM_MSM=m KBUILD_MODPOST_WARN=1 'KBUILD_EXTRA_SYMBOLS=$(GAP_MMRM)/Module.symvers $(GAP_SECUREMSM)/Module.symvers $(GAP_LCT_TP)/Module.symvers' INSTALL_MOD_PATH=$(INSTALL_MOD_PATH) INSTALL_MOD_DIR=extra/vendor/qcom/opensource/display-drivers modules_install
	@find "$(INSTALL_MOD_PATH)" -type f -path '*/extra/vendor/qcom/opensource/display-drivers/msm_drm.ko' -print -quit | grep -q . || { echo "[creek] msm_drm.ko was not staged" >&2; exit 1; }

# Non-WLAN Creek module gap sources are pinned/sparsely fetched by the
# workflow. Build these against Creek's exact O= tree, never with donor .kos.
define build_gap_module
	@echo "[creek] building missing-module group $(1)"
	$(MAKE) -C $(VENDOR_KERNEL_SRC) M=$(2) $(COMMON_ARGS) $(3) modules
	@set -e; for mod in $(4); do \
	  test -n "$$(find "$(2)" -type f -name "$$mod.ko" -print -quit)" || { echo "[creek] $(1) did not produce $$mod.ko" >&2; exit 1; }; \
	done
	$(MAKE) -C $(VENDOR_KERNEL_SRC) M=$(2) $(COMMON_ARGS) $(3) INSTALL_MOD_PATH=$(INSTALL_MOD_PATH) INSTALL_MOD_DIR=extra/creek-gap/$(1) modules_install
	@set -e; for mod in $(4); do \
	  test -n "$$(find "$(INSTALL_MOD_PATH)/lib/modules" -type f -path "*/extra/creek-gap/$(1)/*" -name "$$mod.ko" -print -quit)" || { echo "[creek] $(1) did not stage $$mod.ko under extra/creek-gap/$(1)" >&2; exit 1; }; \
	done
endef

gap-securemsm:
	$(call build_gap_module,securemsm,$(GAP_SECUREMSM),SSG_MODULE_ROOT=$(GAP_SECUREMSM) CONFIG_QSEECOM=m CONFIG_QCOM_SMCINVOKE=m CONFIG_QTI_TZ_LOG=m CONFIG_CRYPTO_DEV_QCEDEV=m CONFIG_CRYPTO_DEV_QCRYPTO=m CONFIG_HW_RANDOM_MSM_LEGACY=m CONFIG_HDCP_QSEECOM=m,qseecom_dlkm smcinvoke_dlkm tz_log_dlkm qce50_dlkm qcedev-mod_dlkm qcrypto-msm_dlkm qrng_dlkm hdcp_qseecom_dlkm)

gap-mmrm:
	$(call build_gap_module,mmrm,$(GAP_MMRM),MMRM_ROOT=$(GAP_MMRM) CONFIG_MSM_MMRM=m,msm-mmrm mmrm_test_module)

# Creek's Khaje target selects DATAIPADRVTOP's IPAv4 config, which leaves
# IPA3_MHI_PRIME_MANAGER disabled. Do not force it on here: that would select
# ipa_mpm.o in Kbuild while ipa_i.h still supplies its disabled-feature stubs.
gap-dataipa:
	$(call build_gap_module,dataipa,$(GAP_DATAIPA),CONFIG_IPA3=m CONFIG_GSI=m CONFIG_IPA_CLIENTS_MANAGER=m CONFIG_RNDIS_IPA=m CONFIG_IPA_WDI_UNIFIED_API=y CONFIG_RMNET_IPA3=y,ipam ipanetm ipa_clientsm rndisipam gsim)

gap-rmnet-core: gap-dataipa
	$(call build_gap_module,rmnet-core,$(GAP_RMNET_CORE),KBUILD_EXTRA_SYMBOLS=$(GAP_DATAIPA)/Module.symvers,rmnet_core rmnet_ctl)

gap-rmnet-wlan: gap-rmnet-core
	$(call build_gap_module,rmnet-wlan,$(GAP_RMNET_WLAN),CONFIG_RMNET_WLAN=m KBUILD_EXTRA_SYMBOLS=$(GAP_RMNET_CORE)/Module.symvers,rmnet_wlan)

gap-video: gap-mmrm
	$(call build_gap_module,video,$(GAP_VIDEO),VIDEO_ROOT=$(GAP_VIDEO) KBUILD_EXTRA_SYMBOLS=$(GAP_MMRM)/Module.symvers,msm_video)

gap-bt:
	$(call build_gap_module,bt,$(GAP_BT),BT_ROOT=$(GAP_BT) CONFIG_MSM_BT_POWER=m CONFIG_BTFM_SLIM=m CONFIG_I2C_RTC6226_QCA=m KBUILD_MODPOST_WARN=1,btpower bt_fm_slim radio-i2c-rtc6226-qca)

gap-kgsl:
	$(call build_gap_module,kgsl,$(GAP_KGSL),KGSL_PATH=$(GAP_KGSL) KDIR=$(VENDOR_KERNEL_SRC) KERNEL_SRC=$(VENDOR_KERNEL_SRC),msm_kgsl)

gap-lct-tp:
	$(call build_gap_module,lct-tp,$(GAP_LCT_TP),,lct_tp)

gap-xiaomi-tp: gap-lct-tp
	$(call build_gap_module,xiaomi-tp,$(GAP_XIAOMI_TP),,xiaomi_tp)

gap-nt36672: gap-lct-tp gap-xiaomi-tp
	$(call build_gap_module,nt36672,$(GAP_NT36672),KBUILD_MODPOST_WARN=1 'KBUILD_EXTRA_SYMBOLS=$(GAP_XIAOMI_TP)/Module.symvers $(GAP_LCT_TP)/Module.symvers',nt36672s_spi)

gap-td4376: gap-lct-tp gap-xiaomi-tp
	$(call build_gap_module,td4376,$(GAP_TD4376),'KBUILD_EXTRA_SYMBOLS=$(GAP_LCT_TP)/Module.symvers $(GAP_XIAOMI_TP)/Module.symvers',td4376_spi)

gap-xiaomi-hw:
	$(call build_gap_module,hardwareinfo,$(GAP_XIAOMI_HW)/hardwareinfo,,hardwareinfo)
	$(call build_gap_module,bootinfo,$(GAP_XIAOMI_HW)/bootinfo,,bootinfo)
	$(call build_gap_module,swinfo,$(GAP_XIAOMI_HW)/swinfo,,swinfo)

gap-mi-memory:
	@grep -Eq '(^|[[:space:]])get_ufs_data([[:space:]]|$$)' "$(O)/Module.symvers" || { \
		echo "[creek] get_ufs_data is absent from $(O)/Module.symvers; MI UFS was not exported by ufs_qcom" >&2; exit 1; \
	}
	$(call build_gap_module,mi-memory,$(GAP_MI_MEMORY),,mi_memory)

gap-mi-thermal:
	$(call build_gap_module,mi-thermal,$(GAP_MI_THERMAL),CONFIG_MI_THERMAL_INTERFACE=m,mi_thermal_interface)
	@set -e; \
	for kdir in "$(INSTALL_MOD_PATH)"/lib/modules/*; do \
	  [ -d "$$kdir" ] || continue; \
	  dir="$$kdir/extra/creek-gap/mi-thermal"; \
	  [ -d "$$dir" ] || continue; \
	  find "$$dir" -type f -name '*.ko' ! -name 'mi_thermal_interface.ko' -delete; \
	  if [ -f "$$kdir/modules.order" ]; then \
	    sed -i -E '/extra\/creek-gap\/mi-thermal\/.*\.ko$$/ {/mi_thermal_interface\.ko$$/!d;}' "$$kdir/modules.order"; \
	  fi; \
	done

gap-millet:
	$(call build_gap_module,millet,$(GAP_MILLET),,binder_gki millet_binder millet_core millet_hs millet_oem_cgroup millet_pkg millet_sig)

creek-gap-modules: gap-securemsm gap-mmrm gap-rmnet-wlan gap-video gap-bt gap-kgsl gap-nt36672 gap-td4376 gap-xiaomi-hw gap-mi-memory gap-mi-thermal gap-millet

camera:
	$(call build_module,camera,$(CAMERA),../vendor/qcom/opensource/camera-kernel,MODNAME=camera BOARD_PLATFORM=bengal CAMERA_KERNEL_ROOT=$(CAMERA) KERNEL_ROOT=$(KERNEL_SRC),vendor/qcom/opensource/camera-kernel)

audio:
	$(call build_module,audio,$(AUDIO),../vendor/qcom/opensource/audio-kernel,MODNAME=audio_dlkm BOARD_PLATFORM=bengal TARGET_SUPPORT=bengal AUDIO_ROOT=$(AUDIO) CONFIG_SND_SOC_BENGAL=m,vendor/qcom/opensource/audio-kernel)

rtw88:
	@set -e; \
		if [ ! -d "$(RTW88)/.git" ]; then \
			mkdir -p "$(NETHUNTER_DIR)"; \
			git init "$(RTW88)"; \
		fi; \
		git -C "$(RTW88)" fetch --depth=1 https://github.com/lwfinger/rtw88.git "$(RTW88_REVISION)"; \
		git -C "$(RTW88)" checkout --detach "$(RTW88_REVISION)"; \
		test "$$(git -C "$(RTW88)" rev-parse HEAD)" = "$(RTW88_REVISION)"; \
		echo "[creek] rtw88 pinned to $(RTW88_REVISION)"
	@echo "[creek] building NetHunter rtw88"
	cd $(RTW88) && $(MAKE) KSRC=$(VENDOR_KERNEL_SRC) KERNEL_SRC=$(VENDOR_KERNEL_SRC) ARCH=arm64 LLVM=1 O=$(O) KBUILD_MIXED_TREE=$(KBUILD_MIXED_TREE) all
	@set -e; \
		for kdir in "$(INSTALL_MOD_PATH)"/lib/modules/*; do \
			[ -d "$$kdir" ] || continue; \
			dest="$$kdir/extra/nethunter/rtw88"; \
			mkdir -p "$$dest"; \
			cp -f $(RTW88)/*.ko "$$dest/"; \
			find "$$dest" -maxdepth 1 -type f -name '*.ko' -printf 'extra/nethunter/rtw88/%f\n' >> "$$kdir/modules.order"; \
			awk '!seen[$$0]++' "$$kdir/modules.order" > "$$kdir/modules.order.tmp" && mv "$$kdir/modules.order.tmp" "$$kdir/modules.order"; \
			depmod -b "$(INSTALL_MOD_PATH)" "$$(basename "$$kdir")"; \
		done

rtl8xxxu:
	@test -f "$(RTL8XXXU)/rtl8188eufw_fw.h" || { echo "[creek] missing embedded RTL8188EUS firmware header" >&2; exit 1; }
	@echo "[creek] building GKI rtl8xxxu (embedded RTL8188EUS firmware)"
	$(MAKE) -C $(VENDOR_KERNEL_SRC) M=$(RTL8XXXU) $(COMMON_ARGS) modules
	$(MAKE) -C $(VENDOR_KERNEL_SRC) M=$(RTL8XXXU) $(COMMON_ARGS) INSTALL_MOD_PATH=$(INSTALL_MOD_PATH) INSTALL_MOD_DIR=extra/nethunter/rtl8xxxu modules_install
	@set -e; \
	for kdir in "$(INSTALL_MOD_PATH)"/lib/modules/*; do \
		[ -d "$$kdir" ] || continue; \
		depmod -b "$(INSTALL_MOD_PATH)" "$$(basename "$$kdir")"; \
	done

# Auxiliary camera/display DT repositories are built when their Makefile
# supports the standard external dtbs target. The kernel DT tree remains the
# authoritative stock DT source.
external-dt:
	@for d in "$(KP)/vendor/qcom/proprietary/camera-devicetree" "$(KP)/vendor/qcom/proprietary/display-devicetree"; do \
		if [ -f "$$d/Makefile" ]; then \
			echo "[creek] building external DTs: $$d"; \
			$(MAKE) -C "$$d" $(COMMON_ARGS) dtbs || echo "[creek] external DT target unavailable: $$d"; \
			find "$(O)" -type f \( -name '*.dtb' -o -name '*.dtbo' \) -exec cp -f {} "$(CREEK_DIST_DIR)/" \; 2>/dev/null || true; \
		fi; \
	done
