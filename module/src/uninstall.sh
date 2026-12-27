#!/system/bin/sh

set -e

export TMP_PATH=/data/adb/rezygisk
rm -rf "$TMP_PATH"

# INFO: Settings flags written by the WebUI.
rm -f /data/adb/rezygisk_anon_mem \
      /data/adb/rezygisk_auto_detach_init \
      /data/adb/rezygisk_clean_app_mns \
      /data/adb/rezygisk_clean_zygote_next \
      /data/adb/rezygisk_stealth_defaults

rm -f /data/adb/service.d/rezygisk.sh

# INFO: Only removes if dir is empty
rmdir /data/adb/service.d 2>/dev/null || true

exit 0
