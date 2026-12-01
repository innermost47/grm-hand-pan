// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The Hand Pan Roll's defaults and the way a drawn hit becomes a strike. They are choices, not measurements, for
// Anthony's ear to tune, except where a source is given. On the balance of the two hands, the sources found
// (26/11/2026) do not settle a default:
//   [P89]  Petersen et al., "Grip strength and hand dominance: challenging the 10% rule", Am. J. Occup. Ther. (1989),
//          abstract, 310 subjects: the dominant hand grips 12.72 % harder in right-handers, -0.08 % in left-handers.
//   [F06]  Fujii et al., "Tapping speed asymmetry in drummers for single-hand tapping with a stick" (2006), PubMed
//          17037670, abstract, 13 right-handed drummers against 13 non-drummers: the drummers' hands are less unequal.
//   (volumes and pages not checked: PubMed refused the automated reading)
// A grip is not a tap, and a trained player's hands grow alike [F06]: both hands strike alike unless the player says
// otherwise (Anthony, 26/11/2026).
#pragma once

namespace grmh
{
// ---- the grid
constexpr int TIME_SIGNATURE_NUMERATOR_DEFAULT = 4;
constexpr int TIME_SIGNATURE_DENOMINATOR_DEFAULT = 4;
constexpr int STEPS_PER_BEAT_DEFAULT = 4; // sixteenths in 4/4

// ---- the plugin's own clock (when no host gives a tempo)
constexpr double TEMPO_DEFAULT = 90.0; // BPM
constexpr double TEMPO_MIN = 30.0;
constexpr double TEMPO_MAX = 240.0;

// ---- the most strikes one audio block can hold (two hands, flams, a long block at a fast tempo: far above)
constexpr int MAX_BLOCK_STRIKES = 256;

// ---- the signatures the roll offers: numerator, denominator, steps in a beat (sixteenths)
constexpr int SIGNATURES[][3] = {{4, 4, 4}, {3, 4, 4}, {2, 4, 4}, {5, 4, 4},
                                 {6, 8, 2}, {7, 8, 2}, {9, 8, 2}, {12, 8, 2}};

// ---- a hit's circle (0..1) is a MIDI velocity, from the lightest to the hardest
constexpr double HIT_SIZE_DEFAULT = 0.5;
constexpr int HIT_VELOCITY_MIN = 1;
constexpr int HIT_VELOCITY_MAX = 127;

// ---- two hands, a finger each: no more hits at one step
constexpr int MAX_HITS_PER_STEP = 2;

// ---- the patterns: banks (A, B, C, D) of patterns each, the bar counts a pattern can have
constexpr int BANKS = 4;
constexpr int PATTERNS_PER_BANK = 16;
constexpr int BAR_CHOICES[] = {1, 2, 3, 4, 6, 8, 12, 16};

// ---- the arrangement: the most times a block plays (or bars it rests)
constexpr int BLOCK_COUNT_MAX = 16;

// ---- the changes the roll can undo
constexpr int HISTORY_LIMIT = 200;

// ---- drawing a hit: the pixels of a vertical drag that take its circle from the smallest to the biggest
constexpr double HIT_SIZE_DRAG_PIXELS = 160.0;

// ---- a flam: the second finger lands this long after the first (each grace this much earlier than the next)
constexpr double FLAM_GAP = 0.03; // s

// ---- the weaker hand's fingertip speed, relative to the stronger one: 1 both alike (see [P89] [F06] above)
constexpr double WEAK_HAND_SPEED_DEFAULT = 1.0;

// ---- the roll's drawing: each column outwards shrinks a field's circle this much (of the ding's), the arc lifts the
// middle of a line this much (of a line's height, design/gemini.jpg), a circle fills this much of its room
constexpr double ROLL_CIRCLE_SHRINK = 0.1;
constexpr double ROLL_ARC_LIFT = 0.9;
constexpr double ROLL_CIRCLE_FILL = 0.46;
// a hit's circle inside its field, from the smallest to the biggest (of the field's radius)
constexpr double HIT_RADIUS_MIN = 0.22;
constexpr double HIT_RADIUS_MAX = 0.8;
// taking a hit: within this share of its radius, its body (a drag moves it); beyond, up to a few pixels past its
// circle, its rim (a drag up or down sets how loud) (Anthony, 01/12/2026)
constexpr double ROLL_HIT_BODY_SHARE = 0.6;
constexpr double ROLL_HIT_RIM_MARGIN = 4.0; // px
// a harmonic's figure (5 or 8) fills this share of its circle's height
constexpr float HARMONIC_LABEL_SHARE = 0.7f;
// a hit put this close to a sweet spot ('D', 'O', 'P'; of the field's radius) lands on it
constexpr double ROLL_SNAP_DISTANCE = 0.08;
// the sweet spots drawn in a field: a dash this long (of the field's radius), on circles at least this big
constexpr double ROLL_ZONE_MARK = 0.14;
constexpr double ROLL_ZONE_MIN_RADIUS = 9.0; // px

// ---- the roll's wheel (core/wheel_gestures.hpp), in JUCE's wheel units: a touchpad's gesture asks for its bar once
// its deltas add up to this; a pause this long ends it; deltas that fell this many times under their peak, then rose
// this many times above their trough, start another (a new swipe over the inertia of the one before)
constexpr double WHEEL_GESTURE_THRESHOLD = 0.04;
constexpr double WHEEL_GESTURE_GAP_MS = 80.0;
constexpr double WHEEL_GESTURE_RISE = 2.0;
// the roll glides to the bar asked for: the part of the way left that remains after a second (exp(-rate))
constexpr double ROLL_SCROLL_RATE = 32.0; // 1/s

// ---- a field this close to the middle (stereo position, core/layout.hpp) is on neither side: the ding, the field in
// front of the player, the one at the back
constexpr double CENTRE_POSITION_TOLERANCE = 1e-6;
} // namespace grmh
