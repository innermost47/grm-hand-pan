// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where a finger meets a tone field. Source:
//   [A15]  E. Alon, "Analysis and synthesis of the handpan sound", MSc by research, University of York (2015),
//          section 2.1.6 and figure 2.15 (p. 37-38): "The sweetspot for mode 1, marked as 'D', coincides with the apex
//          of the dimple, and intersection of nodal lines for mode 2, and mode 3"; strikes to the sweet spots 'O' and
//          'P' "are expected to emphasise the octave and perfect fifth frequencies respectively" (section 4.3, p. 84).
//          Measured on the F#3 of instrument 1, against a strike at 'D', the highest peak (the fundamental) at 0 dB:
//          at 'O' the octave's initial magnitude "has increased by approximately 5 dB" (p. 86), at 'P' the perfect
//          fifth's "by approximately 7 dB" (p. 89). One field, one instrument, a mechanism whose repeatability was
//          confirmed for one strike position only (p. 89): approximate figures.
//   [L69]  A. W. Leissa, "Vibration of plates", NASA SP-160 (1969), chapter 2: the clamped circular plate. Its
//          Rayleigh-Ritz trial functions (1 - r^2)^2 and r cos(theta) (1 - r^2)^2 vanish with their slope at the rim,
//          as a clamped mode does: the shapes of the fundamental and of the one-diameter modes used here.
// The octave's nodal line crosses the field's short way, its antinodes lie on the long axis; the compound fifth's on
// the short axis (the harmonic isolations Anthony played, 26/11/2026, and [A15] p. 38). 'O' and 'P' are placed at the
// antinodes of those shapes.
#pragma once

namespace grmh
{
// a strike at 'O' over one at 'D': the octave this much louder; at 'P': the compound fifth [A15]
constexpr double OCTAVE_GAIN_AT_O_DB = 5.0;
constexpr double FIFTH_GAIN_AT_P_DB = 7.0;
} // namespace grmh
