# Creek_Nethunter

## Build profiles

The **Build Creek Kernel** workflow has a `profile` choice:

- `stock` syncs MiCode `vendor_qcom_opensource_wlan` at `creek-v-oss`, keeps
  Xiaomi/stock kernel configuration, and skips NetHunter patches and extra
  `rtw88`/`rtl8xxxu` modules.
- `nethunter` syncs `dr1408/vendor_qcom_opensource_wlan` at
  `concurrent-creek-injection` and applies the existing NetHunter patches and
  extra modules. It also produces the WLAN-only baseline artifact.

Both profiles retain the Creek source-layout and module-packaging fixes. The
`stock` profile is a source-based rebuild, not a byte-identical stock image;
the module-placement report shows remaining differences from the device.

GitHub Actions builder for the Redmi/Xiaomi Creek stock GKI mixed build.

It uses:

- Google GKI `common` for the kernel image and GKI/system_dlkm modules.
- Xiaomi `msm-kernel` as the vendor/device kernel for external modules.
- Xiaomi Creek device-tree and QCOM vendor module sources.
- The stock Creek vendor_boot module lists captured from the device.
- The qcacld monitor-mode/frame-injection port, applied after source sync.

The workflow builds `boot.img`, `vendor_boot.img`, `vendor_dlkm.img`,
`system_dlkm.img`, DTB/DTBO outputs, and all Xiaomi external modules. It also
runs a placement check and uploads the build log and module-placement report.

The stock module lists are under `stock-modules/`. Modules selected by the
vendor_boot lists are staged for first-stage loading; remaining built modules
are placed in vendor_dlkm by the Xiaomi build system. A stock vendor_boot
image itself is not committed to this repository.

## Stock module-placement differences

The workflow compares stock module-list entries with built module basenames
and generated load lists. The latest completed comparison reports **40 unique
stock module names missing from the build** (52 partition entries, since some
modules are required by multiple partitions). These are report findings, not
proof that a module's source is unavailable or that the final image is
otherwise unusable. The workflow reports the differences but does not fail
solely because stock modules are absent.

The report preserves the missing names per partition and also prints the
deduplicated overall list. Per-partition counts from that run:

- `vendor_boot`: 6
- `vendor_boot_recovery`: 10
- `vendor_dlkm`: 36
- `system_dlkm`: 0

Names reported by the latest run, grouped by required partition:

```text
vendor_boot:
  bootinfo.ko mi_memory.ko mi_thermal_interface.ko qrng_dlkm.ko
  qseecom_dlkm.ko swinfo.ko

vendor_boot_recovery:
  bootinfo.ko hdcp_qseecom_dlkm.ko lct_tp.ko mi_memory.ko
  mi_thermal_interface.ko msm-mmrm.ko msm_drm.ko qseecom_dlkm.ko
  smcinvoke_dlkm.ko swinfo.ko

vendor_dlkm:
  binder_gki.ko bt_fm_slim.ko btpower.ko gsim.ko hardwareinfo.ko
  hdcp_qseecom_dlkm.ko ipa_clientsm.ko ipam.ko ipanetm.ko lct_tp.ko
  millet_binder.ko millet_core.ko millet_hs.ko millet_oem_cgroup.ko
  millet_pkg.ko millet_sig.ko mmrm_test_module.ko msm-mmrm.ko msm_drm.ko
  msm_kgsl.ko msm_video.ko nt36672s_spi.ko qce50_dlkm.ko qcedev-mod_dlkm.ko
  qcrypto-msm_dlkm.ko qrng_dlkm.ko qseecom_dlkm.ko radio-i2c-rtc6226-qca.ko
  rmnet_core.ko rmnet_ctl.ko rmnet_wlan.ko rndisipam.ko smcinvoke_dlkm.ko
  td4376_spi.ko tz_log_dlkm.ko xiaomi_tp.ko

system_dlkm:
  (none)
```

Use the `module-placement.txt` report attached to the relevant workflow run
for the current names; these counts can change with source/config updates. The
`generated vendor_boot/vendor_dlkm overlap` check is a separate placement
collision check and is not the deduplication count for missing modules. The
comparison uses basenames/load lists, not final image contents or binary
identity.
