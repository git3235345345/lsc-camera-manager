# Changelog

Changes are recorded using Keep a Changelog-style sections and Conventional
Commits. No public release has been made.

## [Unreleased]

### Added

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

### Fixed

- Safely release boot-mounted SD cards when the disabled cloud storage detector
  does not unmount them. Capture the real formatter exit status and diagnostics,
  require exFAT and matching readback, and show a progress bar and final result.

### Known limitations

- One verified firmware target; no universal flashing or automatic deployment.
- WDR has not been validated. Physical SD failure and kernel hangs are untested.
- The original prototype still needs a separate readability/formatting pass.
