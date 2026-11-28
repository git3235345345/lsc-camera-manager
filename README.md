# LSC Camera Manager

Local management, motion recording and Telegram notifications for a verified
LSC indoor camera using the Anyka AK3918AV130 and GC20C3 sensor.

**Status:** experimental, hardware-specific project. The current implementation was
validated on one camera; this is not a universal firmware or a flash installer.
The management interface is in English.

**AI disclosure:** this project was built end-to-end with an AI coding agent.
AI-generated code and documentation can contain mistakes. The maintainer set
the requirements, reviewed the work and tested it on the physical camera. See
[AI_DISCLOSURE.md](AI_DISCLOSURE.md).

## Supported hardware and installation reality

This repository is **not a firmware image** and does not contain a generic
installer. It is a userspace management layer for one verified
AK3918AV130 / GC20C3 unit. Exact same hardware and firmware are necessary, but
not sufficient: the device must also provide root access, a tested recovery
path, a writable `/etc/config`, a device-specific startup hook, and native SDK
exports/addresses that match the built module.

Root access itself is out of scope: this repository does not contain a root
exploit, firmware image or flashing tool. See
[root access and the external payload](docs/root-access.md). A stock camera
cannot install this manager directly.

A new camera with the same model name but a different firmware build is not
automatically compatible. Do not install this on a camera without a verified
root and recovery path; a mismatch can brick the device or break recording.

The verified unit's initial access came from the community autopayload in
[Thingino discussion #1043](https://github.com/themactep/thingino-firmware/discussions/1043),
assembled from berobloom's GPL-3.0 Decloud firmware, an SD boot hijack and a
flash tool. That payload and firmware are not part of this repository, and it is
not a generic root method. A stock camera must complete that risky first step
separately. See [acknowledgements](ACKNOWLEDGEMENTS.md); the default `anyka` root
password from that payload is public and must be changed.
See the [installation tutorial](docs/installation.md) and
[porting and exact-match installation](docs/porting.md).

## Features

- Full HD H.264 recording with five seconds of pre-recording and configurable
  post-recording. A guarded RAM patch expands the native video ring to 4 MiB.
- Optional guarded 1080p25 / 4000 kbit/s profile, with a separate SDK sensor-FPS
  control that preserves the low-light profile. See [quality study](docs/image-quality-plan.md).
- Original 640×360 JPEG snapshots taken about one second after motion, sent as
  Telegram documents. Full HD software JPEG conversion is intentionally inactive.
- Optional on-device NPU human detection ("People only") can trigger the same
  snapshot, Telegram and recording pipeline; motion remains the fallback when the
  detector is unavailable. Detection is local; no cloud service is used.
- Detection is tunable from the web UI: human, motion or both; sensitivity 0–4;
  a 1–30 s interval; cooldown and per-hour/per-day event limits; and a drawable
  area with multiple polygon, brush or rectangle zones, inversion and presets.
  The NPU human detector itself is full-frame, so the area gates human events by
  motion and bounds motion detection.
- A live detection test reports human/motion state and the last event in the UI
  without storing recordings or sending Telegram messages.
- Local authenticated web management, lightweight live preview, image settings
  (including automatic, colour or forced-IR night mode for the motorised IR-cut
  filter), network configuration with rollback, file access and restart control.
- Confirmed SD quick-format control, with recording/Telegram maintenance and
  card identity, active-handle and post-format verification checks. See
  [SD formatting](docs/storage.md).
- An independent guardian monitors HTTP responses, camera and Telegram
  heartbeats, frame progress, SD health, and completed recording files.
- Durable bounded fault notifications, recovery messages, retries, and restart
  limits. See [monitoring](docs/monitoring.md) for exact behavior and limitations.

## Repository layout

| Path | Purpose |
| --- | --- |
| `src/` | Native ARM sources; shared module, web server and guardian |
| `web/` | English local management interface |
| `scripts/` | Portable build/check scripts and camera startup integration |
| `config/examples/` | Placeholders and non-sensitive default settings |
| `tests/` | Isolated host tests for network rollback, guardian and storage policy |
| `docs/` | Architecture, build, deployment, porting, security and validation notes |

## Development

```sh
make check
```

Requires Python 3, Node.js, a C compiler, Git and POSIX shell. Checks do not
contact a camera, change real networking, send Telegram messages or use secrets.

For an ARM build, provide a compatible cross-compiler and a **locally obtained**
copy of the device's uClibc library:

```sh
CROSS_COMPILE=arm-linux-gnueabi- \
SDK_LIBC="$PWD/vendor/local/libc.so.0" make build
```

No vendor binaries are committed. See [build instructions](docs/build.md) and
[deployment notes](docs/deployment.md) before using generated files on hardware.

## Git workflow

- `main` is the stable integration branch.
- Use short-lived `codex/<description>` or `feat/<description>` branches and pull
  requests; prefer squash merges and delete merged feature branches.
- Use Conventional Commits, such as `fix: preserve DHCP settings on reboot`.
- Keep the changelog under `Unreleased`; create semantic-version tags only for
  reviewed releases. No release tag is implied by this initial import.
- Never commit device credentials, camera recordings, firmware dumps or local
  build dependencies. See [contribution guidance](CONTRIBUTING.md).

## Security and licensing

The web interface uses HTTP Basic authentication and CSRF protection, not HTTPS.
Use it only on a trusted local network; use a VPN for remote access. Do not expose
management or the native camera services directly to the internet.

Copyright (C) 2026 LSC Camera Manager contributors.

This project is licensed under **GPL-3.0**; see [LICENSE](LICENSE). The external
community autopayload/Decloud is not included and remains under its own GPL-3.0
terms; see [ACKNOWLEDGEMENTS.md](ACKNOWLEDGEMENTS.md) and
[root access](docs/root-access.md). No vendor firmware, SDK binaries or recovery
images are distributed here. See also [SECURITY.md](SECURITY.md) and
[third-party references](docs/provenance.md).
