# Monitoring and Telegram faults

The existing vendor watchdog keeps ownership of `/dev/watchdog`. This project
adds an independent guardian and a shell loop that relaunches it after exit.
It does not install a second hardware-watchdog feeder.

## Detection and recovery

| Check | Policy |
| --- | --- |
| Web server | Loopback HTTP response every 5 s; 3 failures; restart at most once/minute |
| Event worker | Monotonic heartbeat older than 30 s across 3 checks |
| Main stream | Independent shared-ring reader; frame progress older than 30 s across 3 checks |
| Telegram worker | Heartbeat older than 180 s across 3 checks |
| SD card | Missing while recording enabled; write probe about once/minute; below 100 MiB free |
| Recording | After event end, allow 30 s for a matching finalized MP4 with H.264 metadata, media data and plausible timing |
| Snapshot | Observe capture and file/notification-marker write failure |
| Telegram delivery | Missing configuration, failures lasting 120 s or a photo waiting over 5 minutes |

Camera checks have a 120 s startup grace and require device uptime above 150 s.
A camera-app recovery also starts a grace period; fault recovery messages can
therefore arrive later than the first returning preview. Two healthy checks clear
a fault. An app PID change produces an informational message.

Camera-app recovery is limited to 3 attempts/hour, with 5 minutes between attempts.
The budget survives a guardian restart within the same device boot. The launcher
separately stops injecting the extension after 3 rapid starts within 120 seconds.
SD absence, insufficient space and delivery errors alone do not restart the app.

## Queue and delivery

- `sendMessage` carries faults and recovery; `sendDocument` carries original JPEGs.
- Fault notifications remain enabled when the motion-photo checkbox is off.
- The durable internal queue holds at most 24 text messages. A fault transition
  is emitted once, followed by one recovery message. Overflow preserves current
  fault state and later emits a summary rather than growing indefinitely.
- Retries use 30/60/120/240 s delays and respect `retry_after` up to one hour.
- TLS hostname and certificate verification remain enabled.
- Messages are removed only after a successful Telegram response. A connection
  lost around acknowledgement can still cause duplicate delivery.

A camera without power or connectivity cannot immediately announce that outage.
An external uptime monitor is required for independent offline alerts.

## Diagnosis

Runtime files: `health`, `telegram-health`, `guardian-health`, `guardian.log`.
`/api/status` includes `watchdog_ok`, `faults`, `watchdog_restarts`,
`telegram_pending`, `alert_pending`, `telegram_error`, and `last_record_ok`.

Fault bits 0–8 respectively represent: web, event worker, frames, Telegram worker,
SD missing, SD writes, SD space, recording/snapshot, and Telegram delivery.
This repository includes no production logs or live device identifiers.
