### AnyKernel3 Ramdisk Mod Script
## Creek profile kernel Image + EROFS vendor_dlkm image

properties() { '
kernel.string=Creek Stock Kernel 5.15.167 + EROFS vendor_dlkm
do.devicecheck=1
do.modules=0
do.systemless=0
do.cleanup=1
do.cleanuponabort=0
do.check_boot_version=0
device.name1=creek
supported.versions=15-17
supported.patchlevels=
supported.vendorpatchlevels=
'; }

block=boot
is_slot_device=auto
ramdisk_compression=auto
patch_vbmeta_flag=auto
no_magisk_check=1

. tools/ak3-core.sh

ui_print " "
ui_print "  -> Flashing Creek stock kernel Image"
ui_print "  -> Flashing EROFS vendor_dlkm.img"
ui_print " "

sdk=$(getprop ro.build.version.sdk 2>/dev/null)
case "$sdk" in
  35|36|37) ;;
  "") ui_print "  -> Android SDK unavailable; continuing" ;;
  *) abort "Unsupported Android SDK: $sdk (need 35, 36, or 37)" ;;
esac

device=$(getprop ro.product.device 2>/dev/null)
case "$device" in
  ""|creek|creek_global|"POCO M7 4G"|"Redmi 15 4G"|"POCO M7"|"Redmi 15") ;;
  *) abort "Unsupported device: $device (need Creek/POCO M7/Redmi 15)" ;;
esac

split_boot

if [ -f "$SPLITIMG/ramdisk.cpio" ]; then
    unpack_ramdisk
    write_boot
else
    flash_boot
fi

if [ -f vendor_dlkm.img ]; then
    flash_generic vendor_dlkm
else
    abort "vendor_dlkm.img is missing"
fi

ui_print " "
ui_print "  -> Creek stock kernel installed"
ui_print " "
