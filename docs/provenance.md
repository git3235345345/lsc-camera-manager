# Provenance and external dependencies

The repository imports the current project-specific C sources, startup scripts
and Dutch UI from the local working prototype. Historical experiments, media,
credentials, vendor configuration and compiled artifacts are not imported.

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

No distribution license is chosen for this private project. Decide that
explicitly, including any applicable upstream obligations, before publishing.
