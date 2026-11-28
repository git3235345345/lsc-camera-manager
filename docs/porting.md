# Porting and exact-match installation

This project is a userspace management layer, not a flashable firmware image.
It installs a preload module, a small web server, a guardian and startup scripts
alongside the vendor application. The verified target is one AK3918AV130 /
GC20C3 camera; see [provenance](provenance.md) and [deployment](deployment.md).

## What "exact same version" means

Matching the retail model name is not enough. Verify all of the following:

- SoC and board revision, sensor, flash/RAM layout and partition table.
- Firmware build/date and the native executable fingerprint.
- Required native SDK exports and the guarded addresses used by `events.so`.
- The camera libc ABI and the cross-toolchain/libc used to build the binaries.
- A writable `/etc/config` and the vendor startup hook that can call `boot.sh`.
- Existing root access and a recovery method that you have tested yourself.

If any item differs, treat the device as a porting target and stop before
writing to flash.

## Root and recovery are prerequisites

An exact-match firmware does **not** imply root access. The verified developer
unit was initially rooted with the community autopayload from Thingino discussion
#1043, which is a firmware modification/flash based on berobloom's GPL-3.0
Decloud. That payload is not included here, is not a generic root method, and
must be obtained and reviewed separately; see [root access](root-access.md). The
well-known default root password `anyka` comes from that payload; it is public
and must be changed.

Factory units can use a per-device password, a locked telnet/SSH service, a
read-only root filesystem or a different secure-boot policy. The SD recovery
files are likewise tied to the verified vendor behavior; do not copy them onto an
unknown camera and assume they will run.

Before installing anything:

1. Obtain a root shell and confirm UID 0.
2. Establish a tested recovery path: serial console, SD recovery or a full
   flash/partition backup.
3. Back up `/etc/config`, the native application and the current network and
   credential configuration.
4. Keep the backup and recovery instructions outside the camera.

Without a recovery path, do not continue.

## Installation outline for an exact match

These are high-level steps, not an unattended installer. Review the scripts and
the device-specific hook before running them.

1. Build matching binaries locally with the camera libc; run `make check`.
2. Create `/etc/config/camera-manager` and install the build output:
   `webd`, `events.so`, `guardian`, `boot.sh`, `launch.sh` and the gzipped UI.
   The build packages the UI as `index.html.gz`, `app.js.gz` and `style.css.gz`.
3. Set modes: executables `700`, `events.so` readable, configuration `600`.
   Generate `auth.conf`, `network.conf` and `telegram.conf` from the examples;
   never reuse another camera's credentials.
4. Install the startup hook so the vendor boot sequence invokes
   `/bin/sh /etc/config/camera-manager/boot.sh`. Make the hook independent of the
   script's execute bit and keep a known-good `boot.sh.good`.
5. Reboot, then verify the management page, `/api/status`, preview, recording,
   SD access, detection and notifications. Test a recovery reboot before relying
   on the installation.
6. Keep a current configuration backup; after changes, verify the boot hook,
   root access and recovery again.

The full step-by-step procedure is in the
[installation tutorial](installation.md).

## Rollback

Keep the previous working programs, configs and boot hook outside the camera.
If the new version fails, restore them through the established recovery path.
Do not overwrite a good configuration after a partial copy, and do not leave
test bind mounts or temporary recovery hooks in place.

## Security and warranty

Management uses LAN-only HTTP with Basic auth and CSRF protection; it does not
provide HTTPS. Use a trusted network or VPN and never expose the camera directly
to the internet. Opening or modifying the device can void its warranty and may
violate the vendor's terms; only work on hardware you own and are prepared to
recover.
