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
  the expected exFAT boot signature; the physical card was not formatted.
- Isolated host tests verify card identity/mount, confirmation, locking,
  concurrent requests and mocked native shutdown/format/verification/resume,
  including a formatter that reports completion without erasing anything.
- Full physical-card format and subsequent recording/Telegram validation remain
  pending explicit user erasure. See [storage](storage.md).
