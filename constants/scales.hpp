// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The scales the handpan can be tuned to, as their makers publish them, the ding first (top fields only: the notes
// under the shell some makers add are left out). Scale names are makers' names, not music theory's, and a scale's
// notes vary a little from maker to maker: each is taken from one published instrument. Sources (01/12/2026):
//   D Kurd                  the most common handpan scale; Sela Harmony D Kurd, "D3 A3 Bb3 C4 D4 E4 F4 G4 A4"
//                           (guitarcenter.com, Sela Harmony Handpan D Kurd with Bag).
//   D Celtic minor (Amara)  Sela Harmony D Amara, "D3 A3 C4 D4 E4 F4 G4 A4 C5" (guitarcenter.com); Sound Sculpture,
//                           "the D-Celtic Minor scale (also known as D-Amara)" (sound-sculpture.de, Complete Guide to
//                           Handpan Scales): one scale, one entry (Anthony, 01/12/2026).
//   F Pygmy                 Meinl Sensory F Pygmy, "F3 / G3, Ab3, C4, Eb4, F4, G4, Ab4, C5" (and Db3, Eb3 under the
//                           shell) (scan.co.uk); X8 Drums F Low Pygmy, the same tones (guitarcenter.com).
//   D Hijaz                 Terre Moon II Hijaz D, "D3, A3, D4, D#4, F#4, G4, A4, C5, D5" (thomann.de), D#4 spelled
//                           Eb4 as the scale's minor second.
//   D Integral              Schlagwerk HP8DI, "D/A, Bb, C, D, E, F, A" (guitarcenter.com): no octaves published,
//                           taken rising from D3.
//   D Mixolydian            PureSMusic, "D3 Mixolydian: D3-A3 C4 D4 E4 F#4 G4 A4 C5 D5" (puresmusic.com).
//   C Aegean                Handpan C Aegean 9, "C | E G B C E F# G B" (miloscispokoj.pl/en/aegean-scale-handpan,
//                           found by Anthony, 01/12/2026): no octaves published, taken rising from C3.
#pragma once

#include <array>

#include "../models/scale.hpp"

namespace grmh
{
constexpr std::array<Scale, 7> SCALES{{
    {"D Kurd", 9, {"D3", "A3", "Bb3", "C4", "D4", "E4", "F4", "G4", "A4"}},
    {"D Celtic minor (Amara)", 9, {"D3", "A3", "C4", "D4", "E4", "F4", "G4", "A4", "C5"}},
    {"F Pygmy", 9, {"F3", "G3", "Ab3", "C4", "Eb4", "F4", "G4", "Ab4", "C5"}},
    {"D Hijaz", 9, {"D3", "A3", "D4", "Eb4", "F#4", "G4", "A4", "C5", "D5"}},
    {"D Integral", 8, {"D3", "A3", "Bb3", "C4", "D4", "E4", "F4", "A4"}},
    {"D Mixolydian", 10, {"D3", "A3", "C4", "D4", "E4", "F#4", "G4", "A4", "C5", "D5"}},
    {"C Aegean", 9, {"C3", "E3", "G3", "B3", "C4", "E4", "F#4", "G4", "B4"}},
}};
constexpr int SCALE_DEFAULT = 0; // D Kurd

// D Kurd as MIDI notes, for what is measured or rendered on it (the sympathy probe, the tools, the tests)
constexpr std::array<int, 9> D_KURD = notes_of<9>(SCALES[SCALE_DEFAULT]);
constexpr const char* D_KURD_NAME = SCALES[SCALE_DEFAULT].name;
} // namespace grmh
