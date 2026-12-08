# GRM Hand Pan 0.2.3: instant start, nine-note scales, a better neighbour in your DAW

## What's new

- **Plays at once**: the instrument used to stay silent for about 15 seconds while it calibrated itself on its
  measurements. Those calibrations are now solved when the plugin is built, so the first note sounds within a second
  of loading, and the sound is exactly the same.
- **Every scale has nine notes**, the ding and eight fields. **D Integral** gains its high C5
  (D3 / A3 Bb3 C4 D4 E4 F4 A4 C5, as MAG Instruments publishes it), and **D Mixolydian** now follows HaganeNote's
  nine-note layout (D3 / A3 B3 D4 E4 F#4 G4 A4 B4). Patterns keep their fields, so a pattern written on the old
  D Mixolydian plays the new notes; hits on its old tenth field stay in the pattern, hidden and silent.
- **Space belongs to your DAW**: in a host, the space bar plays and stops the host, no longer the plugin's own
  clock. In the standalone, Space still plays and stops.
- **Ctrl + A selects the bar on screen**, ready to copy with Ctrl + C and paste into another bar with Ctrl + V. The
  **SELECT ALL** button still selects the whole pattern.
- **The pattern a MIDI key plays shows in blue**, like the song's block playing in the arranger.

## Good to know

- Formats: VST3, CLAP and Standalone on Windows, macOS and Linux, AU on macOS, LV2 on Linux.
- macOS builds are not notarised: the first time, right-click the plugin or the app and choose Open, or allow it in
  System Settings > Privacy & Security.
