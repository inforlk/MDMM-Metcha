# MDMM-Metcha: Machinedrum and Monomachine plug-ins with startup memory

A modified version of [gearmulator-md-mm](https://github.com/joelanders/gearmulator-md-mm)
by **joelanders**, which emulates the Elektron Machinedrum and Monomachine and is itself a fork
of [Gearmulator](https://github.com/dsp56300/gearmulator) by The Usual Suspects. The emulation
is their work. This fork adds three small changes: a **startup memory** for new plug-in
instances, **lower CPU use** at sample rates other than 44.1 kHz, and a **Windows build fix**.

There are two plug-ins, **Gearmulator MD** (Machinedrum) and **Gearmulator MM** (Monomachine).

**Machinedrum**

![Machinedrum panel](doc/mdmm-metcha/machinedrum.png)

**Monomachine**

![Monomachine panel](doc/mdmm-metcha/monomachine.png)

📖 **Original project:** [README](README.gearmulator-md-mm.md) · [Downloads](https://github.com/joelanders/gearmulator-md-mm/releases)

> **No firmware is included.** It is under Elektron's copyright. This emulator is for people who
> own the original hardware. Please do not ask for firmware here or in the original project.

## What this fork changes

Based on gearmulator-md-mm `2d661110`. Changes made in December 2026.

| Change | What it does | Code |
|---|---|---|
| Startup memory | New plug-in instances can start with your own kits, patterns, songs and globals instead of the factory memory. Machinedrum and Monomachine. | [`claude/startup-memory`](https://github.com/inforlk/MDMM-Metcha/compare/release/md-mm-alpha...claude/startup-memory) |
| Less CPU | Cheaper resampling when the DAW does not run at 44.1 kHz. | [`claude/resampler-cpu`](https://github.com/inforlk/MDMM-Metcha/compare/release/md-mm-alpha...claude/resampler-cpu) |
| Windows build fix | Turns ASIO off when the downloaded ASIO SDK is one that JUCE cannot compile, instead of failing the build. | [`claude/asio-sdk`](https://github.com/inforlk/MDMM-Metcha/compare/release/md-mm-alpha...claude/asio-sdk) |

The default branch holds the original code. The three changes together are in
[`claude/test-windows`](https://github.com/inforlk/MDMM-Metcha/tree/claude/test-windows). They have
been offered to the original project.

## Startup memory

Right-click an empty part of the panel in the plug-in and open **New instances start with**:

| Option | What it does |
|---|---|
| Factory memory | New instances start from the factory memory, as in the original. This is the default. Choosing it deletes the saved memory. |
| Saved memory | New instances start with the memory you saved. |
| Save this machine's memory | Saves the memory of this instance and uses it for new ones. |

Projects saved in your DAW are not affected: they always load their own memory. The Machinedrum
and the Monomachine each have their own saved memory.

## CPU use

Machinedrum, share of one CPU core, median of 5 runs on Linux (GCC, no PGO):

| DAW sample rate | Original | This fork |
|---|---|---|
| 44.1 kHz | about 37 % | about 37 % |
| 48 kHz | about 50 % | about 41 % |

At 44.1 kHz the machine runs at its native rate and the output is bit-identical. At 48 kHz the
largest difference in the output was 4.2e-7 (about -127 dB). CPU use on Windows has not been
measured yet.

## Installing

There is no published release of this fork yet. For ready-made plug-ins, use the
[original downloads](https://github.com/joelanders/gearmulator-md-mm/releases), which do not
include these changes.

## Building from source

```
git clone --recurse-submodules -b claude/test-windows https://github.com/inforlk/MDMM-Metcha
```

On GitHub, open **Actions → Elektron Windows artifacts → Run workflow** and choose the branch
`claude/test-windows`. The Windows x64 VST3 and standalone apps are saved as workflow artifacts.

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
