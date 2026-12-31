> [!IMPORTANT]
> **This project continues in [MDMM](https://github.com/inforlk/MDMM).** New versions, from 1.0.5 on, are published
> there: [download the latest one](https://github.com/inforlk/MDMM/releases/latest). Versions 1.0.0 to 1.0.4 stay here.

# MDMM-Metcha: Machinedrum and Monomachine plug-ins

A modified version of [gearmulator-md-mm](https://github.com/joelanders/gearmulator-md-mm)
by **joelanders**, which emulates the Elektron Machinedrum and Monomachine and is itself a fork
of [Gearmulator](https://github.com/dsp56300/gearmulator) by The Usual Suspects. The emulation
is their work. This fork adds **dark panels**, a **mixer**, a **startup memory**, a **kit library**,
**patterns you drag out as MIDI**, **knobs you can automate**, the **CLAP** format and **lower CPU use**.

There are two plug-ins. Your DAW shows them as **MDMM-Metcha Machinedrum** and
**MDMM-Metcha Monomachine**.

Each one has a **light** and a **dark** panel. Switch between them with a right-click, **Panel**.

### Machinedrum

![Machinedrum, light panel](doc/mdmm-metcha/machinedrum.png)

![Machinedrum, dark panel](doc/mdmm-metcha/machinedrum-dark.png)

### Monomachine

![Monomachine, light panel](doc/mdmm-metcha/monomachine.png)

![Monomachine, dark panel](doc/mdmm-metcha/monomachine-dark.png)

⬇️ **[Download for Windows](https://github.com/inforlk/MDMM-Metcha/releases/latest)**

📖 **Original project:** [README](README.gearmulator-md-mm.md) · [Downloads](https://github.com/joelanders/gearmulator-md-mm/releases)

> **No firmware is included.** It is under Elektron's copyright. This emulator is for people who
> own the original hardware. Please do not ask for firmware here or in the original project.

## What this fork changes

Version 1.0.4, based on gearmulator-md-mm `2d661110`. Changes made in December 2026. Everything
works on both machines, except where it says otherwise.

**New in 1.0.4:**

- A mixer with real level meters for every track and the main outputs, and its own button on the panel.
- No CPU peak while the plug-in loads.
- Play is no longer lost if you press it while the machine is starting.
- The startup memory of the Machinedrum works when the firmware of both machines is in the same folder.
- A smaller arrow in the submenus.

**All the changes:**

| Change | What it does |
|---|---|
| Dark panels | A black and grey panel for each machine, with menus and settings to match. |
| Mixer | Level, pan, delay, reverb (Machinedrum), mute and solo of every track in one view, with a level meter for each track and for the main outputs. It has its own button on the panel. |
| Startup memory | New plug-in instances can start with your own kits, patterns, songs and globals instead of the factory memory. Also in the standalone app. |
| Kit library | Save kits under a name and load them in any project. |
| Patterns as MIDI | Drag the current pattern out of the plug-in as a MIDI file. |
| Automatable knobs | Turn a knob on the panel and your DAW sees it move, under its real name, such as "BD Decay". |
| More on the display | Move the level and the tempo with the mouse. Double-click a control for its default value. |
| Knobs back to default | Double-click a panel knob, A to H or LEVEL. |
| Computer keys | The arrows, Enter and Escape work the panel. Hold an arrow to keep moving, as with the mouse. |
| Pattern board sliders | They move sideways or up and down, with Ctrl for precise movement. |
| MIDI channel check | If the machine's own MIDI channel is off, mute, solo and the sound sliders of the pattern board and the mixer offer to turn it on. |
| Tempo sync | Choose Internal or External (DAW) in the right-click menu. |
| Machinedrum LFO window | It takes the mouse on every track. |
| Saving without a gap | The sound no longer stops while the DAW saves the project. |
| Smaller CPU peaks | Shorter pauses on the first notes, and the machine's start is spread over several audio blocks. |
| Play while it starts | Press Play while the machine is still starting and it plays as soon as it is ready. |
| CLAP | Built next to the VST3 and the standalone app. |
| Less CPU | Faster emulation of the sound processor, and cheaper resampling when the DAW does not run at 44.1 kHz. |
| Smaller menus | The right-click menu and the settings window take less room. |
| Windows build fix | Turns ASIO off when the downloaded ASIO SDK is one that JUCE cannot compile, instead of failing the build. |

The default branch holds the original code. All the changes are in
[`claude/mdmm-metcha`](https://github.com/inforlk/MDMM-Metcha/tree/claude/mdmm-metcha). Three of
them are also kept on their own branches, to offer them to the original project:
[startup memory](https://github.com/inforlk/MDMM-Metcha/compare/release/md-mm-alpha...claude/startup-memory),
[resampler](https://github.com/inforlk/MDMM-Metcha/compare/release/md-mm-alpha...claude/resampler-cpu) and
[ASIO build fix](https://github.com/inforlk/MDMM-Metcha/compare/release/md-mm-alpha...claude/asio-sdk).

## How to use it

**Mixer.** The **Mixer** button is on the panel, between DC IN and POWER, and also in the menu. Drag the
faders and the bars; Ctrl gives precise movement and a double click the default value. It changes the
sounds of the current kit, so save the kit to keep them. The meters show each track after its level and
volume; the tails of delay and reverb only show in **MAIN**. Mute and solo are the same ones as in the
**Pattern** view.

![Mixer of the Machinedrum, with its level meters](doc/mdmm-metcha/mixer.png)

The other options are in the menu: right-click an empty part of the panel to open it.

**Dark or light panel.** Choose it in **Panel**.

**Startup memory.** In **New instances start with**, choose **Save this machine's memory as...**
to save the memory of this instance under a name. New instances start with the memory you select
there, or with **Factory memory**, which is the default. Projects saved in your DAW are not
affected: they always load their own memory.

**Kit library.** In **Kits**, choose **Save this kit as...**. Saved kits appear in the same menu.
Loading one replaces the current kit slot, and **Undo the last kit load** brings the old one back.
Kits do not carry samples or DigiPRO user waves. This needs Machinedrum OS 1.63 or Monomachine
OS 1.32b.

**Patterns as MIDI.** Open the **Pattern** view and drag the **MIDI** button to your DAW or to a
folder. It exports the tracks that are not muted, or only the selected trigs. Parameter locks and
slides are not exported. Machinedrum tracks 1 to 16 use notes 36 to 51, the ones the plug-in plays
its tracks with. Version 1.0.0 used other notes, so drag clips made with it again.

**The mouse.** Drag a knob, a control on the display or a slider of the pattern board:

| Mouse | What it does |
|---|---|
| Ctrl + drag | Precise movement. |
| Ctrl + wheel | One step at a time. |
| Shift + drag in the TEMPO window | 0.1 bpm steps. |
| Double click on a knob or on the display | The control's default value: what the machine itself starts it with. |

**The keyboard.** The arrow keys, Enter (ENTER/YES) and Escape (EXIT/NO) work the panel while the
plug-in window has the focus, and your DAW does not get them then. Switch them off in **Settings >
Computer Keyboard**.

**Mute, solo and sliders of the pattern board and the mixer.** They reach the machine over its own MIDI channel. If
it is off, the plug-in asks whether to turn it on. Answer **Yes**, wait a few seconds and click mute or
solo again. It changes the base channel in the machine's current global settings, and nothing else.

**Tempo sync.** In **Tempo sync**, **External (DAW)** makes the machine follow your DAW's tempo
while it plays. Back on **Internal**, it stays at the DAW's last tempo.

## CPU use

The resampler, measured in version 1.0.0. Machinedrum, share of one CPU core, median of 5 runs on
Linux (GCC, no PGO):

| DAW sample rate | Original | This fork |
|---|---|---|
| 44.1 kHz | about 37 % | about 37 % |
| 48 kHz | about 50 % | about 41 % |

At 44.1 kHz the machine runs at its native rate and the output is bit-identical. At 48 kHz the
largest difference in the output was 4.2e-7 (about -127 dB).

Version 1.0.3 also runs the emulation itself with less work. Playing a pattern on the Machinedrum and
notes on the Monomachine, its profile-guided (PGO) build used less CPU than the one of 1.0.2, with
bit-identical output. Windows, 48 kHz, blocks of 256 samples, i7-12700K, share of one core:

| Machine | 1.0.2 | 1.0.3 | CPU time |
|---|---|---|---|
| Machinedrum | about 29 % | about 24 % | 15 % less |
| Monomachine | about 44 % | about 37 % | 14 % less |

Version 1.0.4 uses about the same CPU while playing, and no longer has the peak while the plug-in loads.
Slowest audio block of the first 4 seconds, same PC and settings, where a block lasts 5.3 ms:

| Machine | 1.0.3 | 1.0.4 |
|---|---|---|
| Machinedrum | about 12 ms | 4 to 5 ms |
| Monomachine | about 18 ms | 4 to 5 ms |

PGO builds need your own firmware for
training and are made with `scripts/windows/build_mdmm_pgo.ps1`.

## Installing

Download [version 1.0.4](https://github.com/inforlk/MDMM-Metcha/releases/tag/v1.0.4) for Windows x64.
There are two files: the **PGO** one uses less CPU and sounds the same, so it is the recommended one.
Close your DAW, copy the files here and scan for plug-ins again:

| Format | Files | Folder |
|---|---|---|
| VST3 | `Gearmulator MD.vst3`, `Gearmulator MM.vst3` | `C:\Program Files\Common Files\VST3` |
| CLAP | `Gearmulator MD.clap`, `Gearmulator MM.clap` | `C:\Program Files\Common Files\CLAP` |
| Standalone | `Gearmulator MD.exe`, `Gearmulator MM.exe` | any folder |

The files keep their original names, so they replace the original plug-ins, and projects made with
the original VST3 open with this version. Your own firmware goes, as in the original, in the `roms`
folder of `Documents\Gearmulator Preview\Machinedrum` or `Documents\Gearmulator Preview\Monomachine`.

## Building from source

```
git clone --recurse-submodules -b claude/mdmm-metcha https://github.com/inforlk/MDMM-Metcha
```

On GitHub, open **Actions → Elektron Windows artifacts → Run workflow** and choose the branch
`claude/mdmm-metcha`. The Windows x64 VST3, CLAP and standalone apps are saved as a workflow
artifact.

## Support

Please report problems with these changes in this repository, not to joelanders, The Usual
Suspects or Elektron.

## Credits and license

- [joelanders](https://github.com/joelanders/gearmulator-md-mm): Machinedrum and Monomachine emulation.
- [The Usual Suspects](https://github.com/dsp56300/gearmulator) and contributors: Gearmulator and the DSP56300 emulator.
- **Metcha**: maintainer of this fork. The changes were written with Claude Code.

[GPL-3.0](LICENSE.md), like the original. Not affiliated with or endorsed by Elektron, joelanders
or The Usual Suspects. Elektron, Machinedrum and Monomachine are used
only to describe what is emulated.
