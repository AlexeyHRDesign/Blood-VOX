# Building Blood VOX on Windows x64

The app lives in [app](app). Start at [main.blood](app/main.blood) for startup, [worker.blood](app/worker.blood) for recognition and [delivery.blood](app/delivery.blood) for live typing. [graphics.blood](app/graphics.blood) draws the window and waveform. [idle.blood](app/idle.blood) handles focus changes and timers. [mouse.blood](app/mouse.blood) runs the middle-button hook on a separate thread. [splash.c](app/splash.c) and [chrome.c](app/chrome.c) handle native window startup and the title bar. The four linker directives in [exports.c](app/exports.c) expose Windows callbacks implemented in Blood. The C++ files under tests are external integration harnesses.

## Prepare dependencies

Use PowerShell 7 with Visual Studio Build Tools (Desktop development with C++ and a Windows SDK), Node.js, Git and Rust with the x64 MSVC toolchain. Run commands from the repository root.

1. Extract [Blood 0.0.28 for Windows](https://github.com/anomalyco/blood/releases/tag/v0.0.28) so that `tools/bin/blood.exe` and `tools/LICENSE` exist. Put [LLVM 20.1.8](https://github.com/llvm/llvm-project/releases/tag/llvmorg-20.1.8) at `tools/llvm/bin/clang.exe`. The renderer profile checks the exact locked upstream sources before applying changes to a local build copy.
2. The repository includes a ready-to-run [dist](dist) folder. A normal build replaces its executable. Use `-StageOnly` to keep the bundled executable intact. If your source archive lacks models, copy the **models** folder from the [Windows release](https://github.com/AlexeyHRDesign/Blood-VOX/releases/tag/v0.3.5) to `dist/models`. Keep TinyASR-RU-IT-v2.tzf, en-ru-uk.tzf and silero_vad.onnx. The packaging script checks their SHA-256 hashes.
3. Install the icon renderer and build the TinyASR static library.

```powershell
npm install --prefix tools --no-save @resvg/resvg-js@2.6.2
git clone https://github.com/dkaraush/tinyasr.git vendor/tinyasr
git -C vendor/tinyasr checkout c2e03f26442ab2e4b9e14c3919a85eede2f86d84
cargo build --manifest-path vendor/tinyasr/Cargo.toml --release --lib --features c-api
New-Item -ItemType Directory -Force app/lib
Copy-Item vendor/tinyasr/target/release/tinyasr.lib app/lib/
```

## Compile and run

```powershell
pwsh -NoProfile -File build.ps1 -Fetch
.\dist\VoxBlood.exe --window
```

The first build fetches the dependencies in [package.lock](app/package.lock). Omit `-Fetch` on subsequent offline builds. The script checks the package, runs the Blood VM tests, builds a native executable, embeds assets and verifies the embedded catalog. Run `pwsh -NoProfile -File package.ps1` to create a portable archive.

For a reproducible preview without a microphone, run the following from PowerShell.

```powershell
Start-Process -FilePath "$PWD/dist/VoxBlood.exe" -WindowStyle Hidden -Wait -ArgumentList "--no-mods --render dictionary `"$PWD/build/dictionary.png`""
```

Other scenes include `dictation`, `general`, `overlay` and `dictionary-groups`. The optional desktop tests use extra fixtures. The speech smoke test expects [a Russian sample](https://cdn.chatwm.opensmodel.sberdevices.ru/GigaAM/example.wav) at `build/ru.wav`. The comparison script needs a separate reference executable passed via `-Original`.


## Release updates

[The asset builder](tests/assets.cjs) reads the version from [package.blood](app/package.blood). The executable embeds it as resource 104. Publish a stable tag such as `v0.3.5` with the ZIP produced by the packaging script. Keep the eight paths in [installer.blood](app/installer.blood) consistent with the portable archive.

[About](app/about.blood) starts a [separate process](app/release.blood) for [GitHub requests](app/release_http.blood). Installation requires a writable app directory, Windows tar.exe and internet access to verify the SHA-256 digest against GitHub again. The installer checks the staged executable before replacing files. The previous release goes in `.vox-update/previous`. Keep that directory out of release archives.

Version 0.3.3 extracts seven files and runs the new executable with `--verify`. The new verifier extracts RU-IT v2 from the same ZIP into staging, checks the pinned model digest and leaves the file pending until the new app starts. The first launch checks it again and moves it into the models folder. New installers include both models in their normal transaction.

To test the transition with the published 0.3.3 ZIP and a locally built 0.3.5 ZIP, run `pwsh -NoProfile -File tests/upgrade033.ps1 -OldZip VOX-Blood-D3D12-0.3.3-Windows-x64.zip`. This reproduces the old file list and uses disposable profiles on a private desktop.
