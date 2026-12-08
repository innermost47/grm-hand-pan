// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The instrument as it is played: the model of these settings, its modes excited as the recordings say, its fields
// singing together as [A15] measured. The calibrations are the ones solved when the plugin was built
// (core/calibration_solver.hpp, tools/solve_calibration): nothing to wait for when it starts.
#pragma once

#include "model.hpp"
#include "solved_calibration.hpp"

namespace grmh
{
// what the measurements calibrate, as the build solved it
inline Calibration calibration()
{
    const auto measured = [](const double (&m)[2]) { return Measured{m[0], m[1]}; };
    Calibration c;
    c.participation = {measured(solved::OCTAVE), measured(solved::FIFTH), measured(solved::UNTUNED),
                       measured(solved::CLICK)};
    c.coupling_rate = solved::COUPLING_RATE;
    c.mistuning_spread = solved::MISTUNING_SPREAD;
    return c;
}

inline Model solve_instrument(const Settings& settings, double sample_rate)
{
    return Model::solve(settings, sample_rate, calibration());
}
} // namespace grmh
