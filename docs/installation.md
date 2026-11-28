# Installation tutorial

This is a **manual exact-match installation** for an already rooted LSC camera.
It is not a firmware image and not a one-click installer. The project installs a
management layer alongside the vendor application.

> **A stock camera cannot start here.** You need root access and a tested recovery
> path first. The original access route used an external community payload that is
> **not included** in this repository; see
> [root access](root-access.md) and [porting](porting.md). Do not install this on
> a device you do not own or cannot recover.

## 0. What you need

- The verified hardware/firmware combination (AK3918AV130 / GC20C3), or a
  completed port with a matching fingerprint.
- A root shell (UID 0) and a recovery method you have tested.
- A full backup of the current configuration and native application.
- A Linux host with a POSIX shell, Git, Python 3, Node.js and a compatible ARM
  cross-toolchain plus the camera's `libc.so.0` for building.
- A free `/etc/config` area large enough for the binaries, gzip UI and settings.
- No active network test, reboot or SD formatting job during installation.

Read [build](build.md), [deployment](deployment.md) and [security](../SECURITY.md)
before starting.

## 1. Build the bundle on the host

```sh
git clone https://github.com/git3235345345/lsc-camera-manager.git
cd lsc-camera-manager
make check
```

Build with the toolchain and camera libc that match the device. The exact
cross-prefix can differ; see [build](build.md).

```sh
CROSS_COMPILE=arm-linux-gnueabi- \
SDK_LIBC=/path/to/camera/libc.so.0 \
make build
```

The output is in `build/camera-manager/`:

```text
webd
events.so
guardian
boot.sh
launch.sh
index.html.gz
app.js.gz
style.css.gz
```

Do not proceed if `make check` fails.

## 2. Preflight on the camera

From the root shell, record the identity before changing anything:

```sh
id
uname -a
cat /proc/cpuinfo
sha256sum /usr/bin/anyka_ipc
sha256sum /lib/libc.so.0
df -h /etc/config
grep -n 'camera-manager/boot.sh' /etc/config/customSettings.conf
```

Compare these values with your known-good device. If the native application
hash, SoC, partition layout or boot hook differs, stop and treat it as a porting
target. Do not continue on a guess.

Check that no maintenance is active:

```sh
cat /tmp/camera-manager/network.pending 2>/dev/null
ls -l /tmp/camera-manager/reboot-pending 2>/dev/null
```

Both should be absent. Do not mix this installation with an SD format or a
network change.

## 3. Back up

Prefer the SD card for the backup. If the card is not mounted at `/mnt`, copy the
archive to the host immediately.

```sh
mkdir -p /mnt/camera-project
tar cf /mnt/camera-project/config-backup-$(date +%s).tar \
  -C /etc/config camera-manager customSettings.conf shadow
sync
sha256sum /mnt/camera-project/config-backup-*.tar
```

Also copy the archive to your host and verify the hash. Keep the archive outside
the camera; a backup that only exists on the device is not a recovery.

If there is no SD card, use `/tmp` (RAM), transfer the archive to the host, and
confirm it arrived before rebooting.

## 4. Package and transfer

Create the install archive on the host:

```sh
tar cf camera-manager-install.tar -C build/camera-manager \
  webd events.so guardian boot.sh launch.sh \
  index.html.gz app.js.gz style.css.gz
sha256sum camera-manager-install.tar
```

Transfer it to the camera. The exact `nc` syntax varies between systems; use
`nc -l -p 9000` on systems that require it.

```sh
# host
nc -l 9000 < camera-manager-install.tar

# camera, root shell
nc HOST_IP 9000 > /tmp/camera-manager-install.tar
```

Verify the hash on both sides before extracting. Then:

```sh
mkdir -p /tmp/camera-manager-install
tar xf /tmp/camera-manager-install.tar -C /tmp/camera-manager-install
cd /tmp/camera-manager-install
sha256sum webd events.so guardian index.html.gz app.js.gz style.css.gz
```

## 5. Install the files

Do not overwrite existing credentials or network configuration blindly. Preserve
`settings.conf`, `image.conf`, `auth.conf`, `network.conf`, `telegram.conf`,
`root.shadow`, `factory.ini` and `video-hw.ini` if they already exist.

```sh
mkdir -p /etc/config/camera-manager
cd /tmp/camera-manager-install

cp webd guardian boot.sh launch.sh /etc/config/camera-manager/
cp events.so /etc/config/camera-manager/
cp index.html.gz app.js.gz style.css.gz /etc/config/camera-manager/

chmod 700 /etc/config/camera-manager/webd \
          /etc/config/camera-manager/guardian \
          /etc/config/camera-manager/boot.sh \
          /etc/config/camera-manager/launch.sh
chmod 644 /etc/config/camera-manager/events.so \
          /etc/config/camera-manager/*.gz
```

Create the enable flag and the known-good boot copy:

```sh
: > /etc/config/camera-manager/enabled
cp /etc/config/camera-manager/boot.sh /etc/config/camera-manager/boot.sh.good
chmod 700 /etc/config/camera-manager/boot.sh.good
```

The `factory.ini` is required by `boot.sh`. If the manager does not have one yet,
copy the vendor file from its actual location (the example below uses the
verified path; verify it first, and do not invent or partially overwrite it):

```sh
[ -f /etc/config/camera-manager/factory.ini ] || \
  cp /etc/config/factory.ini /etc/config/camera-manager/factory.ini
```

If no suitable vendor `factory.ini` exists, stop. The boot script needs the
complete device-specific file.

Only install `video-hw.ini` if you have a complete, matching hardware INI. It is
optional; without it the vendor video profile is left untouched.

## 6. Configuration

### Web login

`webd` requires `auth.conf` containing a Basic authorization header. Generate it
on the host, not on a public command line, and transfer it with mode `600`:

```sh
# host; use a long, unique web password
printf '%s' 'WEB_USER:WEB_PASSWORD' | openssl base64 -A
```

On the camera:

```sh
printf 'AUTH=Basic BASE64_VALUE\n' > /etc/config/camera-manager/auth.conf
chmod 600 /etc/config/camera-manager/auth.conf
```

Do not reuse the root password for the web UI.

### Preserve root access

Copy the current root shadow into the manager's guard file. Do not install a
generic default hash.

```sh
cp /etc/config/shadow /etc/config/camera-manager/root.shadow
chmod 600 /etc/config/camera-manager/root.shadow
```

The guard in `boot.sh` re-applies this file to `/etc/config/shadow` every 60
seconds. If you change the root password later, update this copy too.

### Settings

If the manager already has `settings.conf` and `image.conf`, keep them. For a new
installation, start from the examples in `config/examples/` on the host, edit
them, and transfer the results with the same `nc`/`scp` method. Do not copy the
example files over an existing provisioned configuration, and never commit real
credentials.

At minimum, the defaults should enable recording and use a sensible detection
mode. Confirm `ENABLED=1` in `settings.conf`.

`network.conf` and `telegram.conf` are optional for booting, but the corresponding
UI pages need them. If they do not exist, create them from the examples with your
own values. Do not change the network during the installation itself.

## 7. Install the boot hook

The vendor startup hook is **device-specific**. Back it up and inspect it before
editing:

```sh
cp /etc/config/customSettings.conf \
   /mnt/camera-project/customSettings.conf.before-install
grep -n 'camera-manager/boot.sh' /etc/config/customSettings.conf
```

On the verified firmware the hook is a single line. Replace it with a
mode-independent invocation so a lost execute bit cannot disable management:

```sh
CM_BOOT_SCRIPT=/etc/config/camera-manager/boot.sh; [ -f "$CM_BOOT_SCRIPT" ] || cp /etc/config/camera-manager/boot.sh.good "$CM_BOOT_SCRIPT" 2>/dev/null; chmod 700 "$CM_BOOT_SCRIPT" 2>/dev/null; [ ! -f "$CM_BOOT_SCRIPT" ] || /bin/sh "$CM_BOOT_SCRIPT"
```

If the same hook exists in `custom.before-netfix` or `custom.before-network`,
update those copies too. Do not add a generic hook to an unknown firmware; if the
vendor hook is missing or different, stop and port it first.

## 8. Reboot and verify

```sh
sync
reboot
```

Wait at least 90 seconds. The first boot may take longer while the network and
root guard settle.

Check the management endpoint:

```sh
curl -u 'WEB_USER:WEB_PASSWORD' http://CAMERA_IP:8081/api/status
```

Verify:

- `worker_ok` and `watchdog_ok` are `true`;
- `faults` is `0`;
- `record_enabled` and `record_status` are `1`;
- `clock_ready` and `sd` are `true`;
- `/api/storage` reports `supported: true` and a card token;
- the web UI loads over `http://CAMERA_IP:8081/`;
- the auth realm is English and the preview updates;
- root login still works.

Then test:

1. a test event (snapshot, recording, Telegram if configured);
2. a detection test;
3. a second reboot and the same checks.

Do not call the installation complete until the second boot also passes.

## 9. Rollback and troubleshooting

### 8081 does not open

Check `auth.conf`, file modes, the gzip UI files and `/tmp/camera-manager/web.log`.
`webd` exits if `auth.conf` is missing or malformed.

### The native app restarts or crashes

Check the fingerprint of `/usr/bin/anyka_ipc`, `/tmp/camera-manager/launch-window`
and `boot.log`. A mismatched `events.so` must not be used. Remove the extension
and reboot if necessary.

### Storage reports unsupported

`/api/storage` rejects the card when more than one mount references the SD
device. Check `mount | grep mmcblk0p1`; remove test bind mounts before relying on
formatting or file listing.

### Root login fails

Use your tested recovery path. The manager's `root.shadow` must contain the same
line as the working `/etc/config/shadow`; a bad copy can lock you out. Do not
overwrite either file without a backup.

### No space left

Remove old uncompressed UI files and unused build artifacts. Keep only the
compressed UI and the required binaries. Stage new files in `/tmp`; do not fill
`/etc/config` with a partial upload.

## 10. Security

- Change the public default root password (`anyka`) immediately.
- Use a unique web password.
- Management is HTTP Basic over the LAN, not HTTPS. Use a trusted network or VPN
  and never expose the camera directly to the internet.
- Keep the recovery files and configuration backups outside the camera.
- Review the external root-access payload's own security and license terms; it is
  not included here.

## 11. License and provenance

This repository is GPL-3.0. The external community autopayload and its
Decloud-derived firmware are not bundled; see
[ACKNOWLEDGEMENTS](../ACKNOWLEDGEMENTS.md), [provenance](provenance.md) and
[root access](root-access.md).
