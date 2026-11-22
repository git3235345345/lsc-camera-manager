# Contributing

1. Start from the current `main` and create a short-lived branch. For work done
   with Codex, use the `codex/` prefix.
2. Make a focused change and run `make check`. If native behavior changes, also
   cross-build with the verified SDK library and test on matching hardware.
3. Use a Conventional Commit subject: `feat:`, `fix:`, `docs:`, `test:`,
   `build:`, `ci:`, `refactor:` or `chore:`. Explain why in the body when useful.
4. Open a pull request with the problem, behavior, validation, hardware impact
   and rollback plan. Keep network changes and binary patches separately reviewable.
5. Review CI, secrets checks and device results before merging. Squash related
   work and remove the feature branch after merging.

Keep runtime credentials in ignored local files. Use documentation-only IP
addresses (192.0.2.0/24) and placeholders in examples and tests.
Do not add SDK binaries, firmware images, media or production logs.

The original prototype sources are preserved with minimal semantic changes in
this import. Use `.editorconfig`; avoid mixing large formatting-only rewrites
with behavior changes. C readability improvements can be reviewed separately.

Branch protection and required CI checks should be configured when the account's
GitHub plan supports them; files in the repository do not enable server-side
branch protection automatically. Do not bypass protection with force pushes.
