// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A finger laid on a tone field: a muted note (the finger that struck stays), a harmonic (a finger on one antinode
// while the other hand strikes another, [A15] p. 38). The finger is held still by the hand; its pulp, pressed lightly
// (constants/player.hpp), follows the steel under it and loses PULP_ENERGY_DISSIPATED of the energy it stores at
// each cycle [J03]. A mode moving the steel by A phi (phi its shape at the finger, 1 at its antinode) stores
// M w^2 A^2 / 2 in itself, k (A phi)^2 / 2 in the pulp: it loses eta = D k phi^2 / (M w^2) of its energy a cycle, and
// decays a = eta f / 2 = D k phi^2 / (4 pi M w) faster (M its modal mass, w its angular frequency). A finger on a
// mode's nodal line leaves it ringing: on 'O' it damps the octave and lets the fifth sing, on 'P' the reverse.
#pragma once

#include <array>
#include <cmath>

#include "../constants/core.hpp"
#include "../constants/player.hpp"
#include "../models/sound.hpp"
#include "field_shapes.hpp"

namespace grmh
{
class RestingFinger
{
public:
    // the decay rate (1/s) a finger on mode `mode`'s antinode adds, the mode at `angular_frequency` moving
    // `mass_share` of a plate of `field_mass` (kg), the pulp hardening by `pulp_hardening` (1/m)
    static double antinode_decay(double angular_frequency, double field_mass, double mass_share, double pulp_hardening)
    {
        const double pulp_stiffness = pulp_hardening * FINGER_REST_FORCE;
        const double modal_mass = field_mass * mass_share;
        return PULP_ENERGY_DISSIPATED * pulp_stiffness / (4.0 * PI * modal_mass * angular_frequency);
    }

    // what is left of each mode of `field` after one sample with a finger laid at `point` (1: undamped)
    static std::array<double, FIELD_MODES> keep_per_sample(const FieldSound& field, FieldPoint point, double sample_rate)
    {
        std::array<double, FIELD_MODES> keep{};
        for (size_t m = 0; m < keep.size(); ++m)
        {
            const double shape = FieldShapes::of_mode(m, point);
            keep[m] = std::exp(-field.rest_decay[m] * shape * shape / sample_rate);
        }
        return keep;
    }
};
} // namespace grmh
