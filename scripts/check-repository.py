#!/usr/bin/env python3
"""Check the Git candidate set, never traverse ignored local device data."""
from pathlib import Path
import re
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
result = subprocess.run(
    ["git", "ls-files", "--cached", "--others", "--exclude-standard", "-z"],
    cwd=root, check=True, capture_output=True,
)
paths = sorted(set(result.stdout.decode().split("\0")) - {""})
patterns = {
    "Telegram token": re.compile(r"\b\d{6,12}:[A-Za-z0-9_-]{30,50}\b"),
    "GitHub token": re.compile(r"\b(?:gh[pousr]_[A-Za-z0-9]{20,}|github_pat_[A-Za-z0-9_]{20,})\b"),
    "private key": re.compile(r"-----BEGIN(?: [A-Z]+)? PRIVATE KEY-----"),
    "configured authentication": re.compile(r"(?m)^\s*AUTH\s*=\s*Basic\s+[A-Za-z0-9+/=]{8,}"),
    "personal filesystem path": re.compile(r"/home/[^/\s]+/(?:Documents|\.codex)/"),
}
blocked_suffixes = {".so", ".o", ".a", ".bin", ".img", ".squashfs", ".mp4",
                    ".h264", ".jpg", ".jpeg", ".png", ".pem", ".key", ".log",
                    ".zip", ".tar", ".conf", ".ini", ".shadow"}
issues = []
for name in paths:
    path = root / name
    if path.is_symlink():
        issues.append((name, "symlink not allowed in this source snapshot"))
        continue
    if not path.is_file():
        continue
    if Path(name).parts[0] in {"local", "vendor", "build", "dist"} or path.suffix.lower() in blocked_suffixes:
        issues.append((name, "local, generated, media, vendor or configured artifact"))
        continue
    data = path.read_bytes()
    if len(data) > 200_000 or b"\0" in data:
        issues.append((name, "unexpected large or binary file"))
        continue
    try:
        text = data.decode("utf-8")
    except UnicodeDecodeError:
        issues.append((name, "non-UTF-8 file"))
        continue
    for label, pattern in patterns.items():
        if pattern.search(text):
            issues.append((name, label))
if issues:
    for name, label in issues:
        print(f"FAIL {name}: {label}", file=sys.stderr)
    raise SystemExit(1)
print(f"PASS repository hygiene: {len(paths)} source/documentation files")
