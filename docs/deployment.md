# Deployment and recovery

This is a source repository for an already integrated, verified device. It is
not an unattended installer and does not contain firmware images or a generic
SD-card hack. Do not flash arbitrary devices using these files.

## Before updating a matching device

- Verify SoC, sensor, the native executable fingerprint and expected SDK exports.
- Keep a private, usable firmware/configuration backup and recovery access.
- Preserve real auth, Telegram, CA, Wi-Fi and startup configuration. Examples are
  placeholders and must not overwrite provisioned settings.
- Build locally and record output hashes. Validate boot, recording/pre-recording,
  snapshot delivery, network rollback and guardian operation on matching hardware.

## Storage-aware update

CONFIG has only 256 KiB. Stage new files in RAM, check available internal space,
copy one program to a `.new` file, compare it, set permissions, then rename it
atomically. Never replace a good version after a failed or partial copy.
A deleted executable or module can continue occupying flash while an old process
maps it. Restart the relevant process in a controlled maintenance window to
release the old mapping before attempting another update.

Programs and real configuration live in `/etc/config/camera-manager`; runtime
state lives in `/tmp/camera-manager`. Keep the durable alert directory private.
The web UI is installed as `index.html.gz`, `app.js.gz` and `style.css.gz`; `webd`
serves it with gzip encoding. Do not install the uncompressed sources on the
camera unless you have verified that CONFIG has enough free space.
The original, device-specific boot hook must call `boot.sh` at the correct point
before the native app starts. That hook and private `root.shadow` are intentionally
not distributed here. Read the startup scripts rather than assuming a generic
firmware installation layout.

## Boot entry point and root access

The device hook must invoke the boot script through the shell instead of
depending on its execute bit alone. The working pattern is:

```sh
CM_BOOT_SCRIPT=/etc/config/camera-manager/boot.sh
[ -f "$CM_BOOT_SCRIPT" ] || cp /etc/config/camera-manager/boot.sh.good "$CM_BOOT_SCRIPT" 2>/dev/null
chmod 700 "$CM_BOOT_SCRIPT" 2>/dev/null
[ ! -f "$CM_BOOT_SCRIPT" ] || /bin/sh "$CM_BOOT_SCRIPT"
```

`boot.sh` keeps a known-good `boot.sh.good`, re-applies its own mode, and
re-applies `root.shadow` to `/etc/config/shadow` every 60 seconds. To change the
root password, update `root.shadow` and the matching recovery copy on the SD
card; do not rely on `passwd` alone, because the guard restores `root.shadow`.

Keep the SD recovery hook and a known-good `boot.sh` under `/mnt/recovery`.
Do not leave `hostapd`/`hack.sh` in the SD root during normal use.

## After updating

Check `/api/status`, runtime heartbeats, frame progression and actual MP4/JPEG
files. The UI, API errors, Telegram captions and guardian alerts are English.
The SD format confirmation token is `FORMAT`.

Wait through the startup grace before treating a quiet watchdog as proof of
healthy monitoring. Confirm Telegram responses and empty queues after tests.
Verify the configuration again after a complete boot, without changing hardware
or mount state blindly.

## Network changes

Network changes are staged, not applied directly. The camera keeps the previous
working configuration, applies the proposed settings, and waits up to 90 seconds
for confirmation. The UI exposes **Keep this connection** and **Restore now**;
`POST /api/network/confirm` and `POST /api/network/cancel` implement the same
flow. If confirmation does not arrive, the camera restores the previous settings
automatically, including after a reboot.

## Rollback

Keep prior scripts, programs and web assets outside the repository in a private
backup. Stop guardian supervision before deliberately reverting to a version
without the new heartbeats: remove its executable permission, terminate guardian,
and let the supervising loop exit. Restore the matched prior bundle atomically,
then restart through the established device startup path. Retain credentials and
your device's network configuration. Validate reachability and recording again.
