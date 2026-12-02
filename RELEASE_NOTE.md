# GRM Hand Pan 0.2.1: macOS and Linux

GRM Hand Pan is a handpan whose sound is solved, not sampled: every number it needs comes out of a GRM network
solved against published measurements. This release changes nothing in the sound or the editor: it brings the
instrument to **macOS** and **Linux**, built and tested the same way as on Windows. Everything new in 0.2.0 (seven
scales, sweet spots, muted notes and harmonics, copy and paste bar after bar) is described in the
[0.2.0 release](https://github.com/innermost47/grm-hand-pan/releases/tag/v0.2.0).

![GRM Hand Pan playing](https://raw.githubusercontent.com/innermost47/grm-hand-pan/main/docs/images/hand-pan-roll.png)

## Downloads: macOS and Linux, for the first time

- **macOS**: VST3, **Audio Unit** and the standalone app, for Apple silicon and Intel (macOS 11 or later). They are
  not notarized by Apple yet: after copying them, lift the quarantine once in a terminal, for example
  `xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/VST3/GRM Hand Pan.vst3"` (and the same for
  `GRM Hand Pan.component` in `/Library/Audio/Plug-Ins/Components` and `GRM Hand Pan.app`).
- **Linux**: VST3 (copy the `GRM Hand Pan.vst3` folder to `~/.vst3`) and the standalone, zipped so that it keeps its
  permission to run. Built on Ubuntu 22.04, so it also runs on older distributions.
- **Windows**: VST3 (copy the `GRM Hand Pan.vst3` folder to `C:\Program Files\Common Files\VST3`) and the
  standalone `.exe`.
- Every release is now built and tested automatically on the three platforms, with the same file names:
  `GRM-Hand-Pan-<platform>-vst3.zip`, `GRM-Hand-Pan-<platform>-standalone`, and `GRM-Hand-Pan-macos-au.zip`.

## Good to know

- The first time it loads, the instrument calibrates itself (about 15 seconds of silence); changing the scale, the
  lap or the mistuning solves the instrument again in a moment, with a loader under its name.
- If you have 0.2.0, the plugin tells you about this version once, in a dialog.

## For developers

GRM Hand Pan is built like [GRM Guitar](https://github.com/innermost47/grm-guitar-vst): to build your own instrument
on the GRM, start with
**[GRM Guitar's developer documentation](https://github.com/innermost47/grm-guitar-vst/tree/main/docs)**. Releases
are built by GitHub Actions (`.github/workflows/release.yml`): a push on `main` whose version in `CMakeLists.txt` has
no release yet builds Windows, Linux and macOS, runs the tests and publishes the release with `RELEASE_NOTE.md`. Build
instructions and the tests are in the [README](https://github.com/innermost47/grm-hand-pan#build).

## License

AGPL-3.0-or-later. Hang® is a registered trademark of PANArt Hangbau AG; this project is not affiliated with or
endorsed by PANArt.
