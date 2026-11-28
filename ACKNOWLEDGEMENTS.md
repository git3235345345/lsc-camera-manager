# Acknowledgements and provenance

This project is **not a Thingino firmware fork**. Thingino targets Ingenic SoCs;
the verified camera here is an Anyka AK3918AV130.

The developer's verified unit was initially rooted with the community autopayload
shared in [Thingino discussion #1043](https://github.com/themactep/thingino-firmware/discussions/1043).
The thread describes it as an assembly/quick edit of:

- [berobloom/LSC-1080p-Anyka-Decloud](https://github.com/berobloom/LSC-1080p-Anyka-Decloud)
  (GPL-3.0) — the Decloud base;
- npcosta96-tech's SD boot hijack;
- FluxAlchemist's flash tool;
- Lele81's SD-hijack DHCP cleanup contribution.

The autopayload, firmware images, vendor binaries, root filesystem and recovery
files are **not distributed in this repository**. They remain subject to their
own authors' terms. In particular, Decloud is GPL-3.0, and the autopayload is
described as a quick edit of it; review the GPL-3.0 obligations before
redistributing any derived payload or firmware. This repository's own license is
still undecided and must not be assumed to be MIT/Apache-2.0 until that review is
complete.

The payload uses the public default root password `anyka`. Change it on the
camera and in every recovery copy before network exposure.

The manager code, UI, tests and documentation in this repository are the
project's own work; the community payload was the initial access route, not a
bundled code dependency.
