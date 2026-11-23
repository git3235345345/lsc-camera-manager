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
or a process working directory on the card cause refusal. The SDK storage
thread is deinitialized, then the block device must be absent from the mount
table and accept an exclusive open before the external exFAT tool can start.
If the SDK detector was not initialized (cloud storage disabled), its deinit
can leave the boot-mounted card present. In that case the exact validated volume
is explicitly unmounted with flags zero; a busy volume is never forced/detached.
The extension does not supply a client-selected device or modify the vendor ELF.

A supervised helper saves the actual formatter exit code and output in runtime
`format-tool.exit` and `format-tool.log`. The helper closes inherited camera
handles. A separate exit marker avoids losing the result to the vendor SIGCHLD
handler. Mounted/busy cards and changed identities fail closed. Storage detection
is reinitialized after the tool finishes, including after a tool error.

The old native `IPC_APP_format_sd_card()` percentage is no longer used. Progress
shows workflow stages (shutdown, format, remount, verification), not an estimate
of bytes formatted or time remaining. Success requires tool exit zero, the same
card mounted specifically as exFAT, disappearance of a pre-format canary, and a
new fsynced file with matching readback. The recorder is initialized and its
configured mode/pre/post settings reapplied. Interrupted requests are not replayed
on boot. The UI shows a progress bar, filesystem and prominent final result.
If the formatter stalls, the page reports an error and recording stays paused
until the helper ends; guardian never restarts the camera over an active format.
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
handles using mocked SDK calls and disposable fixture files. Separate subprocess
tests use a fake formatter on a regular fixture file to check real child exit
codes, captured diagnostics and mounted-device refusal. No test opens a real
block device. The native exFAT tool also passed a disposable 16 MiB image test.

The user's initial real-card attempt reached native completion but left FAT32
and old files intact; canary verification rejected it. A diagnostic retry using
the same formatter succeeded and removed the old files. The first failure's
exact tool error was not captured. Investigation found the SDK detector shutdown
can be a no-op while the independently boot-mounted card remains mounted. The
new workflow handles that state and removes lazy-unmount ambiguity by requiring
exclusive device access and recording actual process completion. Real-card validation of this workflow
is recorded in [validation](validation.md).
