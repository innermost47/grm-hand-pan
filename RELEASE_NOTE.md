# GRM Hand Pan 0.2.0: scales, playing gestures, and where you strike

GRM Hand Pan is a handpan whose sound is solved, not sampled: every number it needs comes out of a GRM network
solved against published measurements. This release gives it seven scales, a finger that strikes where you draw it
and with an impact followed in time, muted notes and harmonics, and a roll that is quicker to write with.

![GRM Hand Pan playing](docs/images/hand-pan-roll.png)

## Scales

- **Seven scales**, chosen in the top bar and saved with your project: **D Kurd**, **D Celtic minor (Amara)**,
  **F Pygmy**, **D Hijaz**, **D Integral**, **D Mixolydian** and **C Aegean**. Each is spelled as a maker
  publishes it (the sources are in `constants/scales.hpp`), and the roll names its fields with their flats and
  sharps. Patterns keep their fields when you change the scale.

## The strike

- **Where you strike counts.** Each field shows its sweet spots, faintly: the middle for the fundamental, the
  marks on its left and right where the octave rings louder (up to 5 dB), above and below where the fifth does (up
  to 7 dB), as measured on a real handpan.
- **The finger's impact is followed in time**, sample by sample, on a fingertip pulp that hardens as it is pressed
  (measured by MRI): a faster finger presses harder, lets go sooner and sounds brighter.
- **Muted notes**: the finger stays on the field and stops it ringing.
- **Harmonics**: one finger laid where it damps, the other striking where it rings, placed for you. Choose
  **fifth (5)** or **octave (8)** from a strike's right-click menu.
- **Mistuning (M)**: how far the instrument's overtones stray, from 0 % (every overtone on its ratio) to 300 %;
  100 % is the mistuning measured on real handpans.

## The Hand Pan Roll

- **Take a strike by its body to move it** (it lands on a sweet spot it comes close to), **by its rim to make it
  louder or softer**; the cursor tells which.
- **Copy and paste, bar after bar**: copy strikes (Ctrl + C or COPY), scroll, paste (Ctrl + V or PASTE): they land
  in the bar on screen, on the same steps. Click a bar's number to select it whole (Ctrl + click for more): pasted,
  it replaces what the bar held. **Ctrl + D** clones it into the next bar, again and again.
- **Scrolling** moves one bar per swipe of the touchpad or turn of the wheel, however hard, with no waiting between
  swipes.

## Fixed

- In Bitwig, Play after Stop could stay silent until the track was clicked: the plugin now tells the host it may
  ring at any time (an endless tail, as GRM Guitar), so that the host does not put it to sleep.
- A touchpad swipe jumped from the first bar to the last.
- A strike was heard a little off the place it was drawn on.
- Changing "Follow playhead" from the host's automation could compile the patterns on the audio thread.

## New

- **A new version is told inside the plugin**, as in GRM Guitar: once per session, the plugin asks GitHub for its
  latest release and, when a newer one is out, says so in a dialog with the GRM's equations on its side ("Don't ask
  me again for this version" is remembered).

## Good to know

- The first time it loads, the instrument calibrates itself (about 15 seconds of silence); changing the scale, the
  lap or the mistuning solves the instrument again in a moment, with a loader under its name.
- Notes under the shell (the bottom notes some makers add) are not modelled yet.
- The finger's attack is still softer than in the recordings the model is compared with: more recordings of finger
  strikes are needed to tell why.

## For developers

GRM Hand Pan is built like [GRM Guitar](https://github.com/innermost47/grm-guitar-vst): to build your own instrument
on the GRM, start with
**[GRM Guitar's developer documentation](https://github.com/innermost47/grm-guitar-vst/tree/main/docs)**. The GRM
engine, [cppgrm](https://github.com/innermost47/cppgrm), now has `discover.hpp` (`hidden_node`), ported from pygrm
with the same numbers. Build instructions and the tests are in the [README](README.md).

## License

AGPL-3.0-or-later. Hang® is a registered trademark of PANArt Hangbau AG; this project is not affiliated with or
endorsed by PANArt.
