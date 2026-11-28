# Security

Report vulnerabilities privately to the repository owner. Do not put credentials,
recordings, real network configuration or device dumps in an issue or PR.
Rotate any accidentally disclosed credential before cleaning repository history.

## Boundaries

- The community autopayload used for initial access sets the public default root
  password `anyka`. Change it, including the recovery copies, before connecting
  the camera to any shared network.
- Management is LAN-only HTTP with Basic auth and CSRF protection. Credentials
  are not encrypted in transit on that LAN. Prefer VPN access from outside it.
- Root/telnet access and the vendor RTSP service have their own security properties;
  this project does not claim to secure or replace the entire vendor firmware.
- Telegram requests retain certificate and hostname verification.
- A camera cannot send an immediate offline alert while power or internet is down.
  Independent external availability monitoring remains separate.
- The preload module relies on exact native exports and guarded executable
  addresses. Verify device compatibility and recovery access before deployment.

## Repository hygiene

`make check` checks tracked text for common secret patterns and rejects firmware,
media, raw configuration and compiled artifacts. This is a guardrail, not a
complete secret scanner. Review `git diff --cached` before publishing.
Use only placeholder values in `config/examples/`.
