# Root access and the external autopayload

This page is a provenance and acknowledgement note, **not a rooting guide**.
This repository does not provide a root exploit, firmware image, flashing tool,
recovery image or vendor SDK.

The verified developer unit was initially rooted with the community autopayload
shared in [Thingino discussion #1043](https://github.com/themactep/thingino-firmware/discussions/1043).
The discussion describes it as an assembly/quick edit of:

- [berobloom/LSC-1080p-Anyka-Decloud](https://github.com/berobloom/LSC-1080p-Anyka-Decloud)
  (GPL-3.0), the Decloud base;
- npcosta96-tech's SD boot hijack;
- FluxAlchemist's flash tool;
- Lele81's SD-hijack DHCP cleanup.

That autopayload is a **firmware modification/flash**, not a generic root method.
It is not included in this repository; its files, firmware and root filesystem
remain subject to their authors' terms. Decloud is GPL-3.0, so review the
GPL-3.0 obligations before redistributing any derived payload or firmware.

The payload uses the public default root password `anyka`. Change it, including
the recovery copies, before connecting the camera to a shared network.

A stock camera cannot install this management layer directly. Root access and a
tested recovery path are prerequisites; obtain them separately and at your own
risk. Use this project only on hardware you own or are explicitly authorized to
modify. See [acknowledgements](../ACKNOWLEDGEMENTS.md) and
[porting](porting.md) for the rest of the installation requirements.
