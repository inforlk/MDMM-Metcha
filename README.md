# MDMM-Metcha: Machinedrum and Monomachine plug-ins

A modified version of [gearmulator-md-mm](https://github.com/joelanders/gearmulator-md-mm)
by **joelanders**, which emulates the Elektron Machinedrum and Monomachine and is itself a fork
of [Gearmulator](https://github.com/dsp56300/gearmulator) by The Usual Suspects. The emulation
is their work. This fork adds **dark panels**, a **startup memory**, a **kit library**,
**patterns you drag out as MIDI**, **knobs you can automate**, the **CLAP** format and **lower CPU use** at sample rates
other than 44.1 kHz.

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

Version 1.0.1, based on gearmulator-md-mm `2d661110`. Changes made in December 2026. Everything
works on both machines, except where it says otherwise.

| Change | What it does |
|---|---|
| Dark panels | A black and grey panel for each machine, with menus and settings to match. |
| Startup memory | New plug-in instances can start with your own kits, patterns, songs and globals instead of the factory memory. |
| Kit library | Save kits under a name and load them in any project. |
| Patterns as MIDI | Drag the current pattern out of the plug-in as a MIDI file. |
| Automatable knobs | Turn a knob on the panel and your DAW sees it move, under its real name, such as "BD Decay". |
| More on the display | Move the level and the tempo with the mouse. Double-click a control for its default value. |
| Tempo sync | Choose Internal or External (DAW) in the right-click menu. |
| Machinedrum LFO window | It takes the mouse on every track. |
| CLAP | Built next to the VST3 and the standalone app. |
| Less CPU | Cheaper resampling when the DAW does not run at 44.1 kHz. |
| Smaller menus | The right-click menu and the settings window take less room. |
| Windows build fix | Turns ASIO off when the downloaded ASIO SDK is one that JUCE cannot compile, instead of failing the build. |

The default branch holds the original code. All the changes are in
[`claude/mdmm-metcha`](https://github.com/inforlk/MDMM-Metcha/tree/claude/mdmm-metcha). Three of
them are also kept on their own branches, to offer them to the original project:
[startup memory](https://github.com/inforlk/MDMM-Metcha/compare/release/md-mm-alpha...claude/startup-memory),
[resampler](https://github.com/inforlk/MDMM-Metcha/compare/release/md-mm-alpha...claude/resampler-cpu) and
[ASIO build fix](https://github.com/inforlk/MDMM-Metcha/compare/release/md-mm-alpha...claude/asio-sdk).

## How to use it

Right-click an empty part of the panel to open the menu.

![Menu with the kit library](doc/mdmm-metcha/kits-menu.png)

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

**The mouse.** Drag a knob, or a control on the display:

| Mouse | What it does |
|---|---|
| Ctrl + drag | Precise movement. |
| Ctrl + wheel | One step at a time. |
| Shift + drag in the TEMPO window | 0.1 bpm steps. |
| Double click on the display | The control's default value: what the machine itself starts it with. |

**Tempo sync.** In **Tempo sync**, **External (DAW)** makes the machine follow your DAW's tempo
while it plays. Back on **Internal**, it stays at the DAW's last tempo.

## CPU use

Machinedrum, share of one CPU core, median of 5 runs on Linux (GCC, no PGO):

| DAW sample rate | Original | This fork |
|---|---|---|
| 44.1 kHz | about 37 % | about 37 % |
| 48 kHz | about 50 % | about 41 % |

At 44.1 kHz the machine runs at its native rate and the output is bit-identical. At 48 kHz the
largest difference in the output was 4.2e-7 (about -127 dB).

On Windows, the profile-guided (PGO) build of 1.0.1 used 6.4 % less CPU time on the Machinedrum and
7.0 % less on the Monomachine than the normal build of the same code, with bit-identical output.
Median of 3 runs of the VST3 at 48 kHz on an i7-12700K, with a DAW open in the background. PGO builds need your own firmware for
training and are made with `scripts/windows/build_mdmm_pgo.ps1`.

## Installing

Download [version 1.0.1](https://github.com/inforlk/MDMM-Metcha/releases/tag/v1.0.1) for Windows x64.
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
- The changes in this fork were written with Claude Code.

[GPL-3.0](LICENSE.md), like the original. Not affiliated with or endorsed by Elektron, joelanders
or The Usual Suspects. Elektron, Machinedrum and Monomachine are used
only to describe what is emulated.
