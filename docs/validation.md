# Validation baseline

Baseline date: 22 November 2026. This records observed results on the original
verified device, not a claim that CI emulates the complete camera.

## Observed on hardware

- Four consecutive recordings retained the requested five-second pre-recording
  after the native ring was enlarged to 4 MiB; start can round back to a keyframe.
- Main H.264 video at 1920×1080, target/max 3000 kbit/s AVBR. Actual bitrate and
  frame rate vary with scene and exposure; no constant-rate guarantee was made.
- Native 640×360 JPEG capture around one second after motion; Telegram confirmed
  the exact uploaded document byte count.
- A web process paused with SIGSTOP was detected and restarted automatically;
  fault and recovery messages were confirmed. The camera worker remained active.
- A deliberately frozen heartbeat was detected; guardian restarted the camera
  app once, the extension returned and recording/snapshot worked afterwards.
- Temporary Telegram unreachability preserved a message and photo while recording
  continued. Delivery and recovery notifications succeeded after restoration.
- A queued internal message survived a complete boot and was delivered afterwards.
- Real motion after recovery produced valid MP4 files and confirmed JPEG delivery.
- Final device settings: 5 s pre-recording, 10 s post-recording; no active faults,
  no pending alerts/photos and no recorded capture errors.
- Guardian RSS was approximately 552 KiB; about 76 KiB internal CONFIG space
  remained available after the completed update.

## Not established

- Physical SD failure/removal, actual kernel hang, interrupted flash writes,
  long-duration endurance and immediate alerts during complete power loss.
- WDR image quality: it was found disabled, with native control functions present,
  but no validated WDR image comparison was made.
- Reliable direct Full HD JPEG capture during the existing native video pipeline.
  Software frame conversion worked but consumed the CPU briefly; it is not part
  of the active implementation or this source import.

Host CI checks network commit/rollback and guardian policy using isolated files.
Hardware validation remains necessary for changes to native SDK integration.

## SD format control — 23 November 2026

- Private non-media SD backup: 103 files, SHA-256 matched camera/laptop and all
  archive members fully read. A separate pre-update internal recovery bundle was
  also copied and hash-checked. Neither backup is tracked by Git.
- Native exFAT tool successfully formatted a disposable 16 MiB image and wrote
  the expected exFAT boot signature; the physical card was initially left untouched.
- Isolated host tests verify card identity/mount, confirmation, locking,
  concurrent requests and mocked native shutdown/format/verification/resume,
  including a formatter that reports completion without erasing anything.
- The user then chose real formatting. The original native progress completed
  without erasing FAT32; canary verification correctly rejected that attempt.
- The fixed workflow was deployed and successfully formatted the real 64 GB card
  as exFAT, with formatter exit zero, canary disappearance and fsynced matching
  readback. Runtime `EXPLICIT_UNMOUNT=1` confirmed that SDK deinit had left the
  independently boot-mounted card present; the new normal-unmount fallback was
  exercised successfully. The vendor formatter wrapper used for diagnosis was
  removed before this test. See [storage](storage.md).
- After the fixed workflow, a new 1920×1080 H.264/AAC MP4 was downloaded and
  parsed successfully (14.741 s). Its start timestamp was five seconds before
  the synthetic motion trigger. The corresponding JPEG was delivered to
  Telegram, the pending queue cleared, and guardian reported zero faults.
- A complete software reboot returned at the same address with the card mounted
  as exFAT, both manager workers active and no reported faults (59 s uptime).

## Optional 1080p25 profile — 23 November 2026

The guarded SDK sensor-FPS control and 4000 kbit/s encoder profile passed two
temporary recording tests and a full persistent-profile reboot. Decoded frame
counts confirmed approximately 25 fps, rather than relying on SPS/header FPS.
The post-reboot recording retained five-second pre-roll, JPEG/Telegram worked,
and no guardian faults or automatic restarts were reported. Original low-light
FPS and exposure/gain thresholds were retained. See the [quality study and
remaining physical validation](image-quality-plan.md).
