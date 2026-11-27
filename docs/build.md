# Build and checks

## Safe local checks

```sh
make check
```

Needs a POSIX shell, Git, Python 3, Node.js and a host C compiler (`cc`). Tests use
unique temporary directories, synthetic credentials and documentation IPs.
`CAMERA_HOST_TEST` changes only host ABI typedefs. `CAMERA_NETWORK_TEST` bypasses
real network application, including commands that would alter Wi-Fi or routes.
Tests do not start production daemons or connect to a camera.

## Native ARM build

Obtain the camera's matching `libc.so.0` legally from your own backup and keep it
outside Git, for example under `vendor/local/`. Install a compatible ARMv5
soft-float cross-toolchain separately.

```sh
CROSS_COMPILE=arm-linux-gnueabi- \
SDK_LIBC="$PWD/vendor/local/libc.so.0" make build
```

`CC` and `STRIP` can override compiler and strip commands. A toolchain requiring
host runtime libraries can use its documented `LD_LIBRARY_PATH`; no personal
machine paths are embedded in the build script.

Output is under ignored `build/camera-manager/`. The build packages the web UI
as `index.html.gz`, `app.js.gz` and `style.css.gz`; `webd` serves those with
`Content-Encoding: gzip` when the browser advertises gzip support. Keep the
compressed assets together with `webd`; the uncompressed sources remain in
`web/` for review. The binaries intentionally link
against the camera uClibc ABI. The shared module resolves native SDK exports from
the already-installed camera app. A successful link alone does not verify SDK
compatibility; inspect imported symbols and verify the hardware fingerprint.

The build never installs, flashes, reboots, copies credentials or contacts a device.

## Optional local video override

```sh
python3 scripts/prepare-video-config.py \
  local/original-hardware.ini build/camera-manager/video-hw.ini --kbps 3000
```

Use the complete original vendor INI, not an example fragment. The script checks
main geometry/binding and changes only main target/max bitrate. It preserves the
rest of the input but is not a full vendor-configuration validator. The original
and generated file remain ignored. Review before using on hardware.

For the verified 1080p25/4000 profile, use `--kbps 4000 --fps 25`. Changing the
encoder INI alone does not raise actual sensor FPS on this firmware. The optional
`quality.conf` sensor control is also required; see [quality study](image-quality-plan.md).
Keep other models on their verified defaults. This is not an unattended installer.
