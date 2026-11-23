# Image quality study

Target: the verified AK3918AV130 / GC20C3 camera. Preserve local recording,
five-second pre-recording, Telegram, preview and guardian operation.

## Baseline

- Main H.264 Main / Level 4.0, 1920×1080, 15 fps, target/max 3000 kbit/s AVBR.
- GOP 30, min/max QP 28/43; native sensor FPS profile has both levels at 15.
- Compressed pre-record ring 4 MiB. Exposure, noise reduction and WDR unchanged.
- No active faults; approximately 23 MiB available memory before the trial.
- A baseline RTSP sample had a transport gap. Treat RTSP packet loss separately
  from actual SD frame counts; SPS/header FPS alone does not prove output speed.

## Plan and acceptance

1. Save the complete current hardware INI privately outside Git. Measure stream
   cadence, a completed SD recording, memory and system activity.
2. Trial 25 fps / 4000 kbit/s in RAM with a timed rollback. The native app reads
   `/etc/config/_ht_hw_settings.ini`; the source under `/usr/local` is copied
   there by `service.sh` only during boot. An app restart alone did not refresh
   that copy in the original integration; the updated boot hook also verifies
   and atomically synchronizes the effective INI. Reboot restores the previous persisted configuration during trials.
3. Verify actual sensor FPS and decoded SD frame counts. Initial testing confirmed
   that changing encoder FPS alone changed the RTSP header to 25 but SD still
   contained about 15 fps. The SDK sensor-FPS profile is a separate constraint.
4. Test the SDK high-FPS level at 25 while retaining its original low-FPS level
   and exposure/gain thresholds. Use matched get/set ABI and a separate temporary
   preload with automatic rollback before integrating any permanent change.
5. Require valid Full HD MP4 files with approximately 25 actual frames/s,
   verified pre-recording, delivered JPEG and clear queues. Compare memory,
   frame gaps and guardian faults. Test with preview active. Persist only a
   configuration that passes; recheck after a complete boot.
6. Exposure, WDR and noise-reduction adjustments require separate daylight,
   motion and night comparisons. Do not alter unverified ISP structures or
   assume static desk images establish moving-face quality. These later checks
   can use real movement when the owner is present.

## Scope and limits

A synthetic trigger validates recording and notification plumbing, not physical
motion detection or moving-face sharpness. Bitrate figures are targets/caps in
AVBR configuration; instantaneous encoder output can vary. Higher FPS or bitrate
must not silently reduce pre-recording. Keep private captures and device files
outside the repository. No firmware flashing is needed for this study.

## Verified temporary trial — 23 November 2026

The native SDK two-level profile was read using its matched nine-word ABI.
The high FPS entry changed from 15 to 25; the low entry stayed at 15 and every
exposure/gain threshold was preserved. Two completed SD recordings decoded to
25.071 and 25.104 actual frames/s, at approximately 3.84 Mbit/s. Their durations
were 14.878 and 15.177 s. A filename indicated four seconds of pre-recording in
one sample, but its first visible OSD frame was 15:38:03 against native trigger
15:38:08, confirming five seconds of captured pre-roll. Filenames are not a
substitute for examining the recording. Both JPEG documents reached Telegram.

Available memory stayed around 23 MiB. One concurrent RTSP/recording/preview/
Telegram sample reported 43.9% system busy time through `/proc/stat`; this is not
an isolated idle-versus-idle benchmark. Process CPU counters on this vendor
kernel were not consistent with system totals, so do not infer exact process
utilization from them. No guardian fault or automatic camera restart occurred.

## Optional persistent control

`quality.conf` with `MAX_FPS=25` enables a one-time startup adjustment in
`quality.c`. The default, missing file or `MAX_FPS=0` leaves the sensor profile
untouched. It requires the known 4 MiB executable guard, H.264 1080p25 INI,
bounded bitrate in the effective `/etc/config` INI and the observed two-level
15/15 SDK profile. SDK errors trigger
best-effort restoration. Unsupported profiles are left untouched. Runtime
`quality-health` reports current sensor FPS, applied target and errors.

The low-light profile is retained and the control does not repeatedly force FPS
against automatic exposure. A full day/night calibration-profile cycle remains
to be tested; no guarantee is made that every scene maintains 25 fps. Full HD
Telegram conversion, ISP binary edits and speculative noise-reduction changes
are outside this trial. Native 640×360 snapshots remain active.

The first integrated reboot exposed a vendor-INI parsing mismatch: spaced
`key = value` fields were rejected by the strict manager-settings parser. The
quality guard retained 15 fps rather than applying an unverified profile. The
video guard now parses vendor whitespace/comments, rejects duplicate numeric
fields, and is tested with the actual private hardware INI as well as fixtures.
The SDK adjusts the maximum exposure time for the selected frame rate; its
automatic exposure control remains active.

## Persistent-profile reboot result

After a complete reboot, the effective hardware INI matched the internal source
and the integrated controller reported `TARGET=25`, `APPLIED=1`, `ERROR=0`,
`SENSOR_FPS=25`. The deployed module SHA-256 matched the local build. A fresh
Full HD H.264 Main recording decoded to 381 frames over 15.194 s (25.076 fps),
with about 3.409 Mbit/s average video bitrate and five seconds of filename
pre-roll. Its JPEG reached Telegram, all queues cleared, available memory was
24,656 KiB and guardian reported no faults or automatic restarts.

Exposure/WDR/noise-reduction tuning and real moving-face/night validation remain
separate later phases. The conservative 25 fps target is selected for this trial;
30 fps and HEVC are not enabled. Original settings, programs and all captures are
retained in a private laptop backup outside Git.

A quiet video-only RTSP sample after startup contained 495 packets over 19.753 s,
measuring 25.009 fps with 40 ms median spacing, 99 ms maximum spacing and no
packet gaps above 200 ms. Earlier short RTSP startup/stress captures had gaps;
the completed SD files and steady sample are the basis for the FPS result.

All 495 packets decoded successfully with the original millisecond timebase;
input timestamps were strictly increasing. To revert the quality profile, set
`MAX_FPS=0`, restore the previous complete hardware INI and reboot. The new
module can remain installed with its optional control disabled.
