<h1 align="center">Blood VOX</h1>
<p align="center"><strong>Offline dictation for Windows, written in Blood.</strong><br>
English · Russian · Ukrainian</p>
<p align="center"><a href="https://github.com/AlexeyHRDesign/Blood-VOX/releases/download/v0.3.0/VOX-Blood-D3D12-0.3.0-Windows-x64.zip"><strong>Download for Windows x64</strong></a> &nbsp; · &nbsp; v0.3.0 &nbsp; · &nbsp; 34.9 MiB &nbsp; · &nbsp; <a href="#quick-start">Quick start</a></p>

![A cursor enters Try dictation. Holding the middle mouse button brings up the waveform and the sentence appears as VOX recognizes it.](media/quick-start.gif)

<details>
<summary>View the full-resolution screenshot and demo notes</summary>

![Blood VOX showing a dictated sentence and the floating recording waveform](media/dictation.png)

*Recorded in the built-in editor with an English speech sample and live TinyASR output. The cursor and button labels are annotations.*

</details>

I started Blood VOX with a question. Could I write an entire Windows dictation app in [Blood](https://github.com/anomalyco/blood) and use it in the editors I already work in?

This is my personal experiment. I wrote the app in Blood, from the global shortcut and tray icon to the Direct3D 12 interface. [TinyASR](https://github.com/dkaraush/tinyasr) handles speech recognition locally. The model comes in the ZIP, so you can unplug the network before you say your first word.

[Explore the Blood source](app) · [Build from source](BUILD.md) · [Make a mod](docs/MODS.md)

## Quick start

1. Extract the Windows ZIP or open [dist](dist) in a downloaded copy of this repository. Keep **models** and **licenses** next to **VoxBlood.exe**.
2. Run **VoxBlood.exe**. Click its system tray icon to open settings and choose your speech language.
3. Click in a text field, hold the **middle mouse button**, and speak. Release to finish or press **Esc** to cancel.

Try **“Let’s move the design review to Thursday morning.”** in the built-in editor first. If you use the middle button to pan in a 3D viewport, choose a keyboard shortcut under **General**. Switch from **Hold** to **Press** to start and stop with two taps.

## While you speak

Turn on **Live typing** to see words appear at the caret. As the recognition changes, VOX checks the text before the caret and updates the part that changed. Keep the cursor in place until you finish.

| Teach VOX your vocabulary | Keep the waveform in sight |
| --- | --- |
| ![Dictionary with Blender, ComfyUI and Geometry Nodes](media/terms.png) | ![Wave color, size, opacity and timer settings](media/overlay.png) |
| Add spellings for tools and project names. Switch entire categories on or off. | Drag the preview where you want it. Choose a color, change the size or hide the timer. |

### A 12-second tour

![Five demo screens showing shortcuts, overlay settings, terms, categories and dictation](media/tour.gif)

*Demo screens rendered by Blood VOX with sample data.*

### When an editor behaves differently

Some custom editors and elevated windows can prevent insertion. If the text never arrives, right-click the tray icon to open or copy the last undelivered result. Under **Applications**, you can block dictation in a specific app or allow recording before VOX finds a text field.

Closing the window keeps VOX in the tray. To stop it completely, quit from the tray menu.

## Make it yours

Give VOX a different color palette, teach it the names your team uses or change a label in the sidebar. Open **Mods → Open mods folder** to get started. You can make these changes with a text editor, without compiling Blood.

[Modding guide](docs/MODS.md) · [Example files](examples/mods) · [Instructions for coding agents](AGENTS.md) · [Русская инструкция](docs/MODS.ru.md)

## Credits

Thanks to [Anomaly](https://github.com/anomalyco) for [Blood](https://github.com/anomalyco/blood), and to [Dmytro Karaush](https://github.com/dkaraush) and the [Telegram team](https://huggingface.co/TelegramMessenger/TinyASR) for making TinyASR available to developers. [Pavel Durov wrote about the project here](https://t.me/durov/585). [Silero VAD](https://github.com/snakers4/silero-vad) detects speech.

The interface uses [Tabler Icons](https://github.com/tabler/tabler-icons). Blood VOX is an independent personal project.
