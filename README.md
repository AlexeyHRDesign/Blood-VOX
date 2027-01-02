<h1 align="center">Blood VOX</h1>
<p align="center"><strong>Offline dictation for Windows, written in Blood.</strong><br>
English · Russian · Ukrainian</p>
<p align="center"><a href="https://github.com/AlexeyHRDesign/Blood-VOX/releases/download/v0.3.6/VOX-Blood-D3D12-0.3.6-Windows-x64.zip"><strong>Download for Windows x64</strong></a> &nbsp; · &nbsp; v0.3.6 &nbsp; · &nbsp; 66.7 MiB &nbsp; · &nbsp; <a href="#quick-start">Quick start</a></p>

![VOX transcribes a sentence in its built-in editor while the middle mouse button is held down.](media/quick-start.gif)

You can also dictate straight into a text editor. Here I'm adding a follow-up to my meeting notes in Notepad++.

![Live dictation in Notepad++ with the VOX waveform below the text.](media/notepad.gif)

<details>
<summary>Full-resolution screenshot and demo notes</summary>

![Blood VOX with the dictation editor and floating waveform](media/dictation.png)

I used English speech samples for both dictation demos. TinyASR produced the text you see, including the corrections. The cursor and click indicators are annotations.

</details>

I built Blood VOX as a personal experiment. I wanted to see how far I could get writing a Windows app in [Blood](https://github.com/anomalyco/blood), right down to the global shortcut and the tray icon. The interface runs on Direct3D 12. [TinyASR](https://github.com/dkaraush/tinyasr) runs on your computer, and the ZIP includes both speech models. You can dictate offline from the first launch.

[Browse the Blood source](app) · [Build from source](BUILD.md) · [Make a mod](docs/MODS.md)

## Quick start

1. Extract the Windows ZIP. If you downloaded the whole repository, open [dist](dist). Keep the **models** and **licenses** folders next to **VoxBlood.exe**.
2. Run **VoxBlood.exe** and click the tray icon. Choose your speech language under **Dictation**.
3. Click in **Try dictation** or in your editor. Hold the **middle mouse button** and say "Let's move the design review to Thursday morning." Release to finish or press **Esc** to cancel.

If you already use the middle button to pan in a 3D viewport, pick a keyboard shortcut under **General**. In **Press** mode, tap once to start and again to finish. **Hold** is the default.

In Windows 11 File Explorer, press **Ctrl+L** or click the empty part of the address bar before dictating. If the current path is selected, VOX waits until you finish before replacing it. Press **Enter** yourself to navigate.

Close the window to keep VOX in the tray with the speech model ready. If you use a keyboard shortcut, VOX leaves the mouse alone. With the middle button, VOX checks for a text field when you switch windows or move focus. To quit, use the tray menu.

To see when you can dictate, enable **Show icon in dictation-ready fields** under **Overlay**. Choose **Island position → Near cursor** with the recording overlay enabled. The round microphone expands into a live waveform while you record and shrinks back when you finish.

### Speech models

[RU-IT v2](https://huggingface.co/alesha-pro/TinyASR-RU-IT) by alesha-pro is the default. It was fine-tuned for Russian speech with English technical terms. You can switch back to Telegram's original **en-ru-uk.tzf** under **Dictation → Transcription model**. Both models work offline and support Russian, English and Ukrainian.

VOX checks word timing against the recorded audio to reduce extra words during pauses. Live typing uses the same recognition pass.

### Updates

From 0.3.3, 0.3.4 or 0.3.5, open **About → Check for updates**, then click **Install and restart**. VOX installs both models from one ZIP. If you used the default in 0.3.3, VOX starts with RU-IT v2. If you selected a custom model, VOX keeps your selection.

Open **About** to check your version, contact me or visit the repository. Starting with 0.3.3, VOX checks GitHub when it starts, at most once a day. It downloads new releases in the background. A dot next to **About** means an update is ready. Click **Install and restart** when you're done dictating.

You can turn off **Download updates automatically** and use **Check for updates** instead. Dictation works offline. Update checks contact GitHub without sending your audio or transcripts.

## While you speak

With **Live typing** on, words appear at the cursor. Watch how "latest video" becomes "latest version" in the Notepad++ demo. VOX checks the text before the cursor and replaces just the part that changed. Leave the cursor in place until you finish.

| Dictionaries | Overlay |
| --- | --- |
| ![Dictionary entries for Blender, ComfyUI and Geometry Nodes](media/terms.png) | ![Wave color, size, opacity and timer settings](media/overlay.png) |
| Add the names of your tools and projects. You can turn whole categories on or off. | Drag the preview to position the waveform. Adjust its size and color or hide the timer. |

### A 12-second tour

![VOX demo screens with sample data showing shortcuts, overlay settings, terms, categories and dictation](media/tour.gif)

### If the text doesn't appear

Some custom editors and apps running as administrator can block text insertion. Right-click the tray icon and choose **Show last result** or copy the last undelivered transcript.

Under **Applications**, you can block dictation in a specific app or let VOX start recording before it finds a text field.

## Make it yours

Open **Mods** and choose a theme. The colors change as soon as you make a selection.

![The Mods tab switches from Original to Ocean, Mint and Amber, then back to Original.](media/themes.gif)

Original, Ocean and Mint come with VOX. I made [Amber](examples/mods/themes/Amber.json) for this demo. It's a JSON file with three colors.

To try it, click **Open mods folder**, save [the raw JSON](https://raw.githubusercontent.com/AlexeyHRDesign/Blood-VOX/main/examples/mods/themes/Amber.json) as `themes/Amber.json` and click **Refresh**. Select **Amber** under **Theme**. You can also use a text editor to add terms to a dictionary or rename a sidebar label without rebuilding VOX.

[Modding guide](docs/MODS.md) · [Example files](examples/mods) · [Instructions for coding agents](AGENTS.md) · [Русская инструкция](docs/MODS.ru.md)

## Credits

Thanks to [Anomaly](https://github.com/anomalyco) for [Blood](https://github.com/anomalyco/blood) and to [Dmytro Karaush](https://github.com/dkaraush) and the [Telegram team](https://huggingface.co/TelegramMessenger/TinyASR) for sharing TinyASR. [Pavel Durov's post](https://t.me/durov/585) gives some background on the speech model.

VOX uses [Silero VAD](https://github.com/snakers4/silero-vad) to detect speech and [Tabler Icons](https://github.com/tabler/tabler-icons) for the interface.
