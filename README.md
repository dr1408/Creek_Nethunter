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
its module inventory and final partition placement are checked against stock.

GitHub Actions builder for the Redmi/Xiaomi Creek stock GKI mixed build.

It uses:

- Google GKI `common` for the kernel image and GKI/system_dlkm modules.
- Xiaomi `msm-kernel` as the vendor/device kernel for external modules.
- Xiaomi Creek device-tree and QCOM vendor module sources.
- The stock Creek vendor_boot module lists captured from the device.
- The qcacld monitor-mode/frame-injection port, applied after source sync.

The workflow builds the kernel `Image`, converts `vendor_dlkm` to the device's
EROFS layout, and creates a profile-specific AnyKernel3 ZIP. The ZIP contains
`Image` and `vendor_dlkm.img`; its installer runs `split_boot`, `flash_boot`,
and `flash_generic vendor_dlkm`. It intentionally leaves the stock
`vendor_boot` partition untouched. The workflow also uploads the build log,
EROFS conversion report, SHA256SUMS, and module-placement report.

The stock module lists are under `stock-modules/`. Modules selected by the
vendor_boot lists are staged for first-stage loading; remaining built modules
are placed in vendor_dlkm by the Xiaomi build system. A stock vendor_boot
image itself is not committed to this repository.

## Stock module placement

The stock profile compares stock module-list entries with built module
basenames and generated load lists. It then converts the raw Xiaomi
`vendor_dlkm` output to EROFS, flattens `lib/modules/<release>` to the device's
flat `lib/modules` layout, and keeps exactly the stock `vendor_dlkm` inventory.
The completed exact-placement check must report zero missing and zero extra
entries. The NetHunter profile keeps the stock inventory plus explicitly
declared NetHunter modules.

Use the `module-placement.txt` and `vendor-dlkm-erofs.txt` reports attached to
the relevant workflow run for the current names. The generated
`vendor_boot/vendor_dlkm` overlap check is a separate placement collision
check. The comparison uses basenames/load lists and the EROFS conversion check
also verifies the final filesystem layout.

## Credits

- **@kusonekoworld-max** — reference and credit for the Creek stock module-gap work,
  including the missing-module adaptation and `vendor_dlkm` placement approach:
  [kernel-creek-tree](https://github.com/kusonekoworld-max/kernel-creek-tree).
