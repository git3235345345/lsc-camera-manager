# Architecture and compatibility

The project augments the existing vendor camera application. It does not replace
Linux, Wi-Fi drivers, sensor drivers or the complete firmware image.

## Verified target

- SoC: Anyka AK3918AV130; ARM926/ARMv5TE userspace.
- Sensor: GC20C3, main H.264 stream 1920×1080.
- Native executable MD5 used for compatibility identification:
  `92b653912e9c6c8819d040bdee2f13fd`.
- Linux exposes about 45 MiB usable RAM; writable CONFIG is only 256 KiB.
- Retail revision names alone are insufficient to establish compatibility.

The source calls native `ht_*`, `ak_*`, and mbedTLS exports. The video-ring patch
checks specific opcodes at known addresses before modifying private executable
RAM pages. It does **not** cryptographically check the whole executable at runtime;
verify the complete fingerprint separately before deployment. No on-flash vendor
ELF is patched by `buffer_patch.c`.

## Components

1. `boot.sh` runs from an existing, device-specific startup hook. It binds the
   original executable into the runtime directory, overlays the launcher and
   starts the web server and guardian supervision loop.
2. `launch.sh` sets `LD_PRELOAD` for the original app, with rapid-crash fallback.
3. `events.so` runs the event/recording logic and Telegram worker in the native
   process. It uses the native JPEG path, not FFmpeg.
4. `guardian` is independent of the camera process. It monitors local responses
   and heartbeats and requests bounded, targeted recovery.
5. `webd` serves the English management UI and handles settings and CSRF checks.

## Device paths

| Path | Purpose |
| --- | --- |
| `/etc/config/camera-manager` | Internal programs, settings and durable alerts |
| `/tmp/camera-manager` | Runtime executable binding, heartbeats and bounded logs |
| `/mnt/camera-project/snapshots` | SD snapshots when the card is present |
| `/mnt/DCIM/record` | Native MP4 recording files |

Video quality uses a local complete hardware INI override. The 3000 kbit/s AVBR
setting is a target/limit, not a guarantee of constant bitrate or frame rate.

The optional 25 fps profile also needs `quality.c`: encoder FPS and sensor FPS
are separate controls on this firmware. The guarded startup change preserves
all exposure/gain thresholds and the low-FPS level, and reports current sensor
FPS in runtime `quality-health`. Missing/disabled `quality.conf` preserves the
vendor profile. `boot.sh` synchronizes the effective hardware INI as well as its
source binding, because the service normally copies the source only at boot.
