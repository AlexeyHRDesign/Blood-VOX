# Make a Blood VOX mod

**Windows x64 · 0.3.2** · [Example pack](../examples/mods) · [Agent instructions](../AGENTS.md) · [На русском](MODS.ru.md)

A mod is a set of files next to `VoxBlood.exe`. VOX reads colors, text, icons and a short sound. It does not execute scripts or load DLLs from this folder. You can ship a single file.

## Make your first mod

1. Open **Mods → Open mods folder**. VOX creates the category folders beside the executable.
2. Save the following line as `dictionaries/night-shift.txt` in UTF-8. Check that Windows has not added a second extension.

   ```text
   FrameForge => frame forge | frame forge studio
   ```

3. Turn on **Enable mods**, click **Refresh** and search for **FrameForge** in **Dictionaries**. TXT entries appear under **Personal**. Start a new dictation to try the phrase “open frame forge”.
4. To remove it, disable that file or remove only `night-shift.txt` and click **Refresh** again.

## Add a theme

Save this as `themes/Night Shift.json`, refresh, then select **Night Shift** under **Theme**.

```json
{
  "accent": "#73E2BA",
  "background": "#101622",
  "panel": "#1D293C"
}
```

Use a lowercase `.json` extension and keep the file within 4 KiB. At least one recognized color must be valid. Each value uses six hexadecimal digits after the hash. Omitted or invalid colors fall back to app defaults. The recording waveform has its own controls under **Overlay**.

The initial theme filename is `theme.json`. Use a distinct name for a pack you distribute so people can keep their existing theme.

## How a pack fits together

The [included example](../examples/mods) changes the palette, replaces a Russian label and adds two terms. It also includes [Amber](../examples/mods/themes/Amber.json), the optional theme from the README demo. Merge only the parts you want into the destination below. Keep existing fixed-name files backed up outside the scanned folders.

```text
VoxBlood.exe
mods/
  themes/theme.json
  themes/Amber.json
  dictionaries/studio.txt
  languages/ru.tsv
```

VOX scans the immediate files in each category. A path such as `mods/Night Shift/themes/theme.json` will be missed. Save text files as UTF-8. The loader accepts a UTF-8 BOM.

![The example pack with a blue accent, the Russian sidebar label and both new entries](../media/mod-example.jpg)

### Dictionaries

- **TXT** accepts one spelling per line, optionally followed by `=>` and one or more aliases separated by pipes or semicolons.
- **TSV** uses exactly five columns separated by real tabs. Use category, spelling, English aliases, Russian aliases and Ukrainian aliases, in that order. Keep all four tabs even when a column is empty. Omit the header. VOX pools aliases across the three languages.
- Categories are `cg`, `ai`, `modeling`, `programming`, `vibecoding` and `personal`. Empty lines and lines beginning with `#` are ignored.

```tsv
cg	FrameForge	frame forge	фрейм фордж	фрейм фордж
```

Use lowercase `.txt` or `.tsv`. Allow at most 160 UTF-16 code units per spelling or alias, 64 aliases per term and 4,096 bytes per data line. Avoid control characters, pipes and semicolons inside names. Each file is limited to 512 KiB and 2,048 entries. The combined budget is 2 MiB and 4,096 entries.

**One invalid row can cause the whole dictionary file to be skipped.** Check for missing tabs, headers, unsupported categories and empty alias lists after `=>`. Saved personal entries have first priority, then mod files in sorted filename order, then bundled entries. The first spelling or alias to claim a name wins, ignoring case. Check hidden entries and disabled categories if a term seems missing.

### Interface text

Use `languages/en.tsv`, `languages/ru.tsv` or `languages/uk.tsv`. Each row has a numeric [label ID](../app/locale.blood), one tab and a replacement. For example, this English row renames **Dictionaries**.

```tsv
77	My terms
```

IDs run from 1 to 175 in this version. Keep the file within 128 KiB and each replacement within 512 UTF-8 bytes. Missing labels retain their built-in text. Check the result in the target language at normal window size. Merge changes by ID when a language file already exists.

### Images and sound

| Path under mods | Required format |
| --- | --- |
| `icons/mark.rgba` | 128 × 128 raw RGBA8, straight alpha, no header, exactly 65,536 bytes |
| `icons/icons.bin` | Match the [mask generator](../tests/assets.cjs) exactly. Each record has a two-byte little-endian glyph ID, a one-byte side length and a square alpha mask. Preserve every ID, size and record order. |
| `icons/vox.ico` | Windows ICO up to 1 MiB for the window and tray. The EXE icon in Explorer stays unchanged. |
| `sounds/done.wav` | Completion cue up to three seconds. Use integer PCM, mono or stereo, 8 or 16 bits, 8–48 kHz, a standard 44-byte header and no extra chunks. |

## Preview a pack

Run this in PowerShell 7 from the repository root. It uses a disposable copy of the executable and sample data. For your own mod, point `$pack` at the folder containing the category directories. The renderer starts with default preferences. To preview a named theme, copy it to `themes/theme.json` **in the disposable copy only** before the render loop.

```powershell
$ErrorActionPreference = 'Stop'
$pack = Resolve-Path 'examples/mods'
$work = New-Item -ItemType Directory -Path "build/preview-$([guid]::NewGuid())"
Copy-Item -LiteralPath 'dist/VoxBlood.exe' -Destination $work
Copy-Item -LiteralPath $pack -Destination "$work/mods" -Recurse
foreach ($name in 'baseline', 'modded') {
    $flags = if ($name -eq 'baseline') { '--no-mods ' } else { '' }
    $png = "$work/$name.png"
    $argsText = $flags + '--render dictionary-ru "' + $png + '"'
    $proc = Start-Process -FilePath "$work/VoxBlood.exe" -ArgumentList $argsText -WindowStyle Hidden -Wait -PassThru
    if ($proc.ExitCode -ne 0 -or !(Test-Path "$png.txt")) { throw "Render failed for $name" }
    Write-Output $png
    Get-Content "$png.txt"
}
```

For the included example, compare the two PNGs. Expect a blue accent, **Мои словари** and a count change from `terms=220` to `terms=222`. Both reports should show `removed=0 errors=0`. The flag `cue=1` means a WAV passed validation. It does not confirm audible playback. Change `dictionary-ru` to `dictionary` or `dictionary-uk` to check other languages.

After [building from source](../BUILD.md), run `pwsh -NoProfile -File tests/mods.ps1` for the loader regression tests. They use generated assets and their own fixtures.

## Recover or uninstall

Disable a file or select **Original** before removing a theme. Restore any original files you merged and click **Refresh**. If the window is unusable, quit VOX from the tray and launch `VoxBlood.exe --no-mods --window`. Quit again and restart normally to restore mod support.

For implementation details, see [file validation](../app/mods.blood), [discovery and refresh](../app/extensions.blood), [term validation](../app/extra.blood) and [dictionary precedence](../app/lex.blood).
