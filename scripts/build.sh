#!/bin/sh
set -eu
PROJECT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$PROJECT_DIR"
CAMERA_CC=${CC:-${CROSS_COMPILE:-arm-linux-gnueabi-}gcc}
CAMERA_STRIP=${STRIP:-${CROSS_COMPILE:-arm-linux-gnueabi-}strip}
: "${SDK_LIBC:?Set SDK_LIBC to the locally obtained camera libc.so.0}"
[ -f "$SDK_LIBC" ] || { echo "Camera libc not found" >&2; exit 1; }
OUT_DIR="$PROJECT_DIR/build/camera-manager"
mkdir -p "$OUT_DIR"
# The verified native app uses the ARMv5/uClibc ABI, not the host's glibc.
"$CAMERA_CC" -Os -march=armv5te -marm -fno-builtin -nostdlib -I src \
  -Wl,--hash-style=sysv,-z,max-page-size=4096 -fno-pie -no-pie \
  -Wl,--allow-shlib-undefined -Wl,-dynamic-linker,/lib/ld-uClibc.so.0 \
  -Wl,-e,_start -o "$OUT_DIR/webd" src/start.S src/webd.c src/network.c src/storage_api.c "$SDK_LIBC"
"$CAMERA_CC" -Os -march=armv5te -marm -fno-builtin -nostdlib -I src \
  -Wl,--hash-style=sysv,-z,max-page-size=4096 -shared -fPIC \
  -Wl,-soname,events.so -o "$OUT_DIR/events.so" src/events_internal.c \
  src/telegram_internal.c src/buffer_patch.c src/storage_internal.c src/storage_format.c src/quality.c
"$CAMERA_CC" -Os -march=armv5te -marm -fno-builtin -nostdlib -I src \
  -Wl,--hash-style=sysv,-z,max-page-size=4096 -fno-pie -no-pie \
  -Wl,--allow-shlib-undefined -Wl,-dynamic-linker,/lib/ld-uClibc.so.0 \
  -Wl,-e,_start -o "$OUT_DIR/guardian" src/start.S src/guardian.c "$SDK_LIBC"
"$CAMERA_STRIP" "$OUT_DIR/webd" "$OUT_DIR/events.so" "$OUT_DIR/guardian"
cp scripts/boot.sh scripts/launch.sh "$OUT_DIR/"
rm -f "$OUT_DIR/index.html" "$OUT_DIR/app.js" "$OUT_DIR/style.css"
gzip -9 -c web/index.html > "$OUT_DIR/index.html.gz"
gzip -9 -c web/app.js > "$OUT_DIR/app.js.gz"
gzip -9 -c web/style.css > "$OUT_DIR/style.css.gz"
chmod 700 "$OUT_DIR/webd" "$OUT_DIR/guardian" "$OUT_DIR/boot.sh" "$OUT_DIR/launch.sh"
chmod 644 "$OUT_DIR"/*.gz
printf '%s\n' "Build complete: build/camera-manager (credentials and vendor config excluded)"
