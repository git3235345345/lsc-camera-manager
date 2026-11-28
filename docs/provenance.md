# Provenance and external dependencies

The repository imports the current project-specific C sources, startup scripts
and the UI from the local working prototype. Historical experiments, media,
credentials, vendor configuration and compiled artifacts are not imported.

## Initial access and community payload

The developer's verified unit was initially rooted using the community
autopayload shared in
[Thingino discussion #1043](https://github.com/themactep/thingino-firmware/discussions/1043).
That autopayload was assembled by Paffo from berobloom's
[LSC-1080p-Anyka-Decloud](https://github.com/berobloom/LSC-1080p-Anyka-Decloud),
npcosta96-tech's SD boot hijack and FluxAlchemist's flash tool; Lele81 contributed
an SD-hijack DHCP cleanup. It is a **firmware modification/flash**, not a generic
root method.

The autopayload, its firmware images, vendor binaries and the resulting root
filesystem are **not included** in this repository. Decloud is GPL-3.0; the
autopayload is described by its author as a quick edit of Decloud, so GPL-3.0
obligations may apply to it. The project-specific manager code was developed on
the resulting rooted environment. This repository is licensed under GPL-3.0;
the external payload and firmware remain separate and are not bundled.

The community payload uses the well-known default root password `anyka`. Change
it, including the recovery copies, before exposing the camera to a network.

Native function declarations and guarded RAM addresses describe the verified
vendor executable; they are not a redistributed SDK or permission to distribute
vendor firmware. Obtain any required SDK/runtime files separately under their
own terms.

Useful upstream references (compatibility must still be checked):

- [Anyka AK3918AV130 manufacturer information](https://www.anyka.com/en/article/17/26.html)
- [LSC hardware-revision discussion](https://github.com/themactep/thingino-firmware/discussions/1043)
- [Earlier Anyka research](https://github.com/VGerris/Anyka_ak3918_hacking_journey)
- [Telegram Bot API](https://core.telegram.org/bots/api)
- [GitHub checkout v6.0.2](https://github.com/actions/checkout/releases/tag/v6.0.2),
  pinned in CI to a full commit SHA, with credential persistence disabled.

FFmpeg was used in an abandoned Full HD-photo experiment. It is not required,
redistributed, built or launched by this repository. The private experiment's
third-party binary and GPL material remain outside this source import.

This repository is licensed under GPL-3.0. The external autopayload and
Decloud-derived firmware are not included and remain under their own GPL-3.0
terms; preserve the attribution in [ACKNOWLEDGEMENTS](../ACKNOWLEDGEMENTS.md).
See [root access](root-access.md) for the out-of-scope external access path.
