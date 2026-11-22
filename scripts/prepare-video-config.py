#!/usr/bin/env python3
"""Create a local bitrate override from a complete, locally supplied vendor INI."""
import argparse
import os
from pathlib import Path
import re


def prepare(text, kbps=3000):
    if not 256 <= kbps <= 3000:
        raise ValueError("bitrate must be between 256 and 3000 kbit/s")
    headers = list(re.finditer(r"(?m)^\[main_video_0\][ \t]*\r?$", text))
    if len(headers) != 1:
        raise ValueError("expected exactly one main_video_0 section")
    start = headers[0].end()
    following = re.search(r"(?m)^\[", text[start:])
    end = start + following.start() if following else len(text)
    section = text[start:end]
    for key, value in {"width": 1920, "height": 1080, "bind_flag": 1}.items():
        values = re.findall(rf"(?m)^[ \t]*{key}[ \t]*=[ \t]*(\d+)", section)
        if values != [str(value)]:
            raise ValueError(f"unsupported or ambiguous {key}; expected {value}")
    for key in ("target_kbps", "max_kbps"):
        section, count = re.subn(
            rf"(?m)^([ \t]*{key}[ \t]*=[ \t]*)\d+",
            lambda match: match.group(1) + str(kbps), section,
        )
        if count != 1:
            raise ValueError(f"expected exactly one {key} entry")
    return text[:start] + section + text[end:]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--kbps", type=int, default=3000)
    args = parser.parse_args()
    if args.source.resolve() == args.output.resolve():
        parser.error("source and output must be different files")
    try:
        with args.source.open(encoding="utf-8", newline="") as stream:
            output = prepare(stream.read(), args.kbps)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fd = os.open(args.output, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
    with os.fdopen(fd, "w", encoding="utf-8", newline="") as stream:
        stream.write(output)
    args.output.chmod(0o600)
    print("Prepared local video override; review before deployment.")


if __name__ == "__main__":
    main()
