#!/bin/sh
set -eu
PROJECT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$PROJECT_DIR"
for file in scripts/*.sh; do sh -n "$file"; done
node --check web/app.js
python3 scripts/check-repository.py
python3 tests/test_video_config.py
sh scripts/test-host.sh
git diff --check
