# SD formatting

The Dutch **Opname** panel offers **SD-kaart formatteren**. The user must type
`FORMATTEREN`; all files on the card are removed, including videos, snapshots,
old installers and backups. This is quick formatting, not secure erasure.
The real card is never formatted by CI or during a normal update.

## Supported target and sequence

Only the verified `/dev/mmcblk0p1` mounted at `/mnt` as FAT or exFAT is supported.
The partition table is retained. Card CID/size are checked on the server; the UI
receives an opaque card token. Wrong/multiple mounts and changed cards fail closed.
Authentication, CSRF, one-at-a-time control requests and explicit confirmation
are required. Network tests/reboots cannot overlap maintenance.

The event thread pauses triggers and preview capture; Telegram finishes its
current cycle before pausing. The custom recorder is stopped and deinitialized.
A shared/exclusive lock prevents overlapping media downloads; open card handles
or a process working directory on the card cause refusal. The native
`IPC_APP_format_sd_card()` performs its storage shutdown, exFAT format and remount.
The extension does not supply a client-selected device or modify the vendor ELF.

The native percentage is not treated as proof of success: the same card must be
mounted again, a pre-format canary must be gone, and a new write must succeed.
Only then is success reported. The recorder is initialized and its configured
mode/pre/post settings reapplied. Interrupted requests are not replayed on boot.
If native formatting stalls, the page reports an error and recording stays paused
until native completion; guardian never restarts the camera over an active format.
Guardian SD write probes and Telegram/card accesses pause during maintenance;
HTTP supervision and the original hardware watchdog remain active.

## Data and backup

On the verified internal installation, active programs, Wi-Fi, Telegram,
authentication and settings are in `/etc/config/camera-manager`. Formatting the
SD does not remove them. Legacy files on the SD are not required for this setup;
this does not apply to other cameras running their extension from SD.

Before the first real format, copy non-media files to a private laptop folder
outside Git and verify archive integrity and matching SHA-256 values. Back up
wanted recordings separately. Credentials can exist in old SD configuration.
Never publish the backup. The application does not silently create a laptop
backup each time the button is used.

## Validation boundary

Host tests cover confirmation, identity/mount validation, duplicate requests,
locking, recorder shutdown/resume, verification failure, changed cards and open
handles using mocked SDK calls and disposable fixture files. The camera's
formatter was separately tested against a disposable 16 MiB image, not the
physical card. A complete real-card erase/remount/recording test remains pending
until the user chooses to erase its recordings.
