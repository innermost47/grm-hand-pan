// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How each mode of a tone field moves from place to place (constants/touch.hpp): the shapes of a clamped plate
// [L69], each scaled to 1 at its antinode. (0,1) the fundamental, highest at the apex 'D'; (1,1)a the octave, one
// nodal line across the short way, its antinodes 'O' on the long axis; (1,1)b the compound fifth, its antinodes 'P'
// on the short axis; (2,1)a and (2,1)b two nodal diameters, on the axes and between them. A place off the field moves
// nothing.
#pragma once

#include <array>
#include <cmath>
#include <cstddef>

#include "../constants/core.hpp"
#include "../models/core.hpp"
#include "../models/touch.hpp"

namespace grmh
{
class FieldShapes
{
public:
    // mode `mode`'s displacement at `point`, against its antinode's (-1..1)
    static double of_mode(size_t mode, FieldPoint point)
    {
        const double r2 = point.x * point.x + point.y * point.y;
        if (r2 >= 1.0)
            return 0.0;
        const double clamp = (1.0 - r2) * (1.0 - r2); // the rim holds the plate: no motion, no slope
        switch (mode)
        {
        case 0:
            return clamp;
        case 1:
            return point.x * clamp / ONE_DIAMETER_PEAK;
        case 2:
            return point.y * clamp / ONE_DIAMETER_PEAK;
        case 3:
            return (point.x * point.x - point.y * point.y) * clamp / TWO_DIAMETERS_PEAK;
        default:
            return 2.0 * point.x * point.y * clamp / TWO_DIAMETERS_PEAK;
        }
    }

    // the share of the field's mass a mode moves as a whole: the mean of its shape squared over the field (its modal
    // mass over the plate's mass, the shape 1 at its antinode)
    static double mass_share(size_t mode)
    {
        constexpr int rings = 400, sectors = 256;
        double sum = 0.0, area = 0.0;
        for (int i = 0; i < rings; ++i)
        {
            const double r = (i + 0.5) / rings;
            for (int j = 0; j < sectors; ++j)
            {
                const double theta = 2.0 * PI * (j + 0.5) / sectors;
                const double s = of_mode(mode, {r * std::cos(theta), r * std::sin(theta)});
                sum += s * s * r;
                area += r;
            }
        }
        return sum / area;
    }

    // every mode's share, computed once
    static const std::array<double, FIELD_MODES>& mass_shares()
    {
        static const std::array<double, FIELD_MODES> shares = []
        {
            std::array<double, FIELD_MODES> s{};
            for (size_t m = 0; m < s.size(); ++m)
                s[m] = mass_share(m);
            return s;
        }();
        return shares;
    }

    // where the octave's antinode lies on the long axis ('O'), the compound fifth's on the short one ('P')
    static FieldPoint octave_antinode() { return {ONE_DIAMETER_RADIUS, 0.0}; }
    static FieldPoint fifth_antinode() { return {0.0, ONE_DIAMETER_RADIUS}; }

private:
    // r (1 - r^2)^2 is highest at r = 1 / sqrt(5); r^2 (1 - r^2)^2 at r^2 = 1 / 3
    static constexpr double ONE_DIAMETER_RADIUS = 0.4472135954999579;
    static constexpr double ONE_DIAMETER_PEAK = ONE_DIAMETER_RADIUS * 0.8 * 0.8;
    static constexpr double TWO_DIAMETERS_PEAK = (1.0 / 3.0) * (2.0 / 3.0) * (2.0 / 3.0);
};
} // namespace grmh
