# Local configuration

Files in `examples/` contain placeholders or non-sensitive defaults. Copy and edit
them under the ignored `local/` directory; protect real credentials with mode 0600.
Never upload a configured file, `customSettings.conf`, `root.shadow`, or backups.

The camera currently uses `/etc/config/camera-manager` for settings and its
internal fault queue. Existing installations already have credentials and startup
integration. Preserve them when updating. Example files are not install-ready.

The full vendor hardware INI is deliberately excluded. Produce a local override
from your own original hardware configuration with
`scripts/prepare-video-config.py`; do not install a partial hardware INI.
The Telegram CA certificate is also a local deployment dependency, not a secret
or repository-provided SDK file.
