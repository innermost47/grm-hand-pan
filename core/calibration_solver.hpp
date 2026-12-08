// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the measurements calibrate, solved: the participation of the modes from the recordings [MUMT22], the coupling g
// and the instrument's mistuning from [A15]. Their inputs are all compiled in (recordings' levels, sourced constants,
// the networks' code), so they are solved once, when the plugin is built (tools/solve_calibration), and never when
// it starts; core/instrument.hpp gives what that build solved.
#pragma once

#include "participation_network.hpp"
#include "sympathy_network.hpp"

namespace grmh
{
inline Calibration solve_calibration() { return {participation(), coupling_rate().value, instrument_mistuning()}; }
} // namespace grmh
