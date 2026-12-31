# Making Blood VOX mods with a coding agent

These instructions apply to mod requests for Blood VOX 0.3.2 on Windows. For application development, start with [BUILD.md](BUILD.md).

1. Read [the modding guide](docs/MODS.md) and inspect [the example pack](examples/mods). Choose the smallest set of data files that implements the request. If it requires a new action, shortcut or executable code, explain the limitation before proposing an app change.
2. Work in a new folder such as `build/my-pack/mods/`. Keep every supported file directly under its category. Avoid an extra pack-name folder inside `mods`. Do not change the app, bundled examples, installed mods or user profile to create a pack.
3. Use UTF-8, literal tabs in TSV and unique filenames for dictionaries and named themes. Check the target version in [app/package.blood](app/package.blood). Look up label IDs in [app/locale.blood](app/locale.blood). Verify format questions against [mods.blood](app/mods.blood) and [extensions.blood](app/extensions.blood).
4. Follow the [isolated preview procedure](docs/MODS.md#preview-a-pack) with your own staging folder. Compare with mods disabled. Check visible labels, contrast, term counts and relevant flags. A render cannot prove recognition quality, audio playback or tray behavior. State what you actually tested.
5. Deliver the `mods/` tree with a short list of changed files, conflicts, expected result, installation and rollback steps. Preserve existing entries in fixed-name files. Ask before overwriting a user file or installing into a live app. Never include profile data, credentials, recordings, executables or model files in a mod pack.

## Example request

> Make a Blood VOX 0.3.2 mod called Night Shift. Use a dark navy panel and a mint accent. Add “FrameForge” with “frame forge” as a spoken variant. Keep the existing interface language. Stage the pack separately, preview it against the default app, and tell me how to install and remove it. Leave my current installation untouched.
