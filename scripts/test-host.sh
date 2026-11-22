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
