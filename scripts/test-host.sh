#!/bin/sh
set -eu
PROJECT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$PROJECT_DIR"
TEST_DIR=$(mktemp -d "${TMPDIR:-/tmp}/lsc-camera-tests.XXXXXX")
trap 'rm -rf "$TEST_DIR"' EXIT HUP INT TERM
HOST_CC=${HOST_CC:-cc}
"$HOST_CC" -std=gnu11 -O2 -fno-builtin -DCAMERA_HOST_TEST -I src \
  -DROOT="\"$TEST_DIR/guardian\"" -DRUNTIME="\"$TEST_DIR/guardian/run\"" \
  tests/test_guardian.c -o "$TEST_DIR/test-guardian"
"$TEST_DIR/test-guardian"
"$HOST_CC" -std=gnu11 -O2 -fno-builtin -DCAMERA_HOST_TEST -DCAMERA_NETWORK_TEST -I src \
  -DROOT="\"$TEST_DIR/network\"" -DRUNTIME="\"$TEST_DIR/network/run\"" \
  -DCUSTOM_CONFIG="\"$TEST_DIR/network/custom.conf\"" \
  tests/test_network.c src/network.c -o "$TEST_DIR/test-network"
"$TEST_DIR/test-network"
printf '%s\n' 'PASS isolated network rollback and persistence tests'
"$HOST_CC" -std=gnu11 -O2 -fno-builtin -DCAMERA_HOST_TEST -I src \
  -DROOT="\"$TEST_DIR/storage\"" -DRUNTIME="\"$TEST_DIR/storage/run\"" \
  -DSD_MOUNT="\"$TEST_DIR/storage/card\"" \
  -DSD_CID_PATH="\"$TEST_DIR/storage/cid\"" \
  -DSD_PART_PATH="\"$TEST_DIR/storage/partition\"" \
  -DSD_SIZE_PATH="\"$TEST_DIR/storage/size\"" \
  -DSD_MOUNTS_PATH="\"$TEST_DIR/storage/mounts\"" \
  tests/test_storage.c src/storage_api.c -o "$TEST_DIR/test-storage"
"$TEST_DIR/test-storage"
printf '%s\n' 'PASS isolated SD identity, confirmation, concurrency and download-lock tests'
"$HOST_CC" -std=gnu11 -O2 -fno-builtin -DCAMERA_HOST_TEST -I src \
  -DROOT="\"$TEST_DIR/format\"" -DRUNTIME="\"$TEST_DIR/format/run\"" \
  -DSD_DEVICE="\"$TEST_DIR/format/device\"" -DSD_MOUNT="\"$TEST_DIR/format/card\"" \
  -DSD_CID_PATH="\"$TEST_DIR/format/cid\"" \
  -DSD_PART_PATH="\"$TEST_DIR/format/partition\"" \
  -DSD_SIZE_PATH="\"$TEST_DIR/format/size\"" \
  -DSD_MOUNTS_PATH="\"$TEST_DIR/format/mounts\"" \
  -DSD_FORMATTER="\"$TEST_DIR/format/fake-mkfs\"" \
  tests/test_storage_format.c src/storage_format.c -o "$TEST_DIR/test-format"
"$TEST_DIR/test-format"
printf '%s\n' 'PASS isolated formatter subprocess, exit status, diagnostics and mount refusal tests'
"$HOST_CC" -std=gnu11 -O2 -fno-builtin -DCAMERA_HOST_TEST -I src \
  -DROOT="\"$TEST_DIR/quality\"" -DRUNTIME="\"$TEST_DIR/quality/run\"" \
  -DVIDEO_HW_CONFIG="\"$TEST_DIR/quality/hardware.ini\"" \
  tests/test_quality.c -o "$TEST_DIR/test-quality"
"$TEST_DIR/test-quality"
printf '%s\n' 'PASS optional sensor FPS guards, profile preservation and SDK failure rollback tests'
