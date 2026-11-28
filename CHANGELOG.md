# Changelog

Changes are recorded using Keep a Changelog-style sections and Conventional
Commits. No public release has been made.

## [Unreleased]

### Added

- Detection cooldown and per-hour/per-day event limits, multiple polygon/brush
  zones with inversion and presets, a live detection test, and automatic,
  colour or forced-IR night mode for the motorised IR-cut filter.

- Optional verified 1080p25 / 4000 kbit/s profile with guarded SDK sensor-FPS
  control, runtime telemetry and failure rollback; preserve low-light thresholds.

- Confirmed SD quick-format management with native SDK integration, coordinated
  maintenance, card identity checks and isolated safety/workflow tests.

- Import the validated camera manager, preload module and independent guardian.
- Local management interface, image controls and network rollback.
- Full HD motion recording with a 4 MiB video ring and original low-resolution
  Telegram snapshots.
- Durable fault/recovery notifications and bounded automatic recovery.
- Portable build entry points, isolated host tests, CI and repository hygiene.

### Documentation

- Added an explicit AI disclosure: the implementation, tests, documentation,
  UI and deployment scripts were produced end-to-end with an AI coding agent,
  with human requirements, review and hardware testing.

- Added an exact-match porting and installation checklist, including the root,
  recovery, boot-hook and firmware-fingerprint requirements that are not
  supplied by a retail camera.
- Corrected the provenance record: initial access used the community autopayload
  from Thingino discussion #1043, based on GPL-3.0 Decloud, and is not included
  in this repository. Added the public `anyka` default-password warning.
- Adopted GPL-3.0 for this repository and added a dedicated out-of-scope
  [root access](docs/root-access.md) reference without bundling an exploit,
  firmware image or flashing tool.
- Added an English exact-match [installation tutorial](docs/installation.md)
  covering build, backup, transfer, installation, boot hook, verification and
  rollback.

### Changed

- Replaced the management UI with an English, camera-first Live / Events /
  Settings interface, including a gzip-served web bundle, event thumbnails,
  explicit destructive-action dialogs and a mobile layout that keeps the live
  preview first.
- Translated user-facing API errors, Telegram captions and guardian alerts to
  English. The SD format confirmation token is now `FORMAT`.
- Added a network cancel endpoint and UI so a staged network change can be
  rolled back immediately as well as by the automatic timeout.

### Fixed

- Fixed a NULL dereference in polygon parsing that could crash the camera app
  when a detection zone ended without a trailing separator.
- Start the guardian from the SD card when `/etc/config` is too tight for it.

- Safely release boot-mounted SD cards when the disabled cloud storage detector
  does not unmount them. Capture the real formatter exit status and diagnostics,
  require exFAT and matching readback, and show a progress bar and final result.

### Known limitations

- One verified firmware target; no universal flashing or automatic deployment.
- WDR has not been validated. Physical SD failure and kernel hangs are untested.
- The original prototype still needs a separate readability/formatting pass.
