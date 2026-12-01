// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The fingers on the steel: the force pulses under way, each an impact on the pulp (core/pulp_impact.hpp) stretched
// over its contact. Below a field's highest mode, the sheet's answer to that force is in the modes the voices play;
// above it, the sheet answers as an infinite plate does on average (the mean-value theorem of Skudrzyk; Cremer &
// Heckl): each pulse is heard through a high-pass at its field's highest mode, the residual of the modes. A fixed
// number of pulses at once (a roll of the fastest hands overlaps a few), nothing allocated: when every slot is busy,
// the pulse nearest its end gives its place.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

#include "../constants/core.hpp"
#include "../models/core.hpp"
#include "biquad.hpp"

namespace grmh
{
class FingerContacts
{
public:
    static constexpr int MAX_CONTACTS = 32;

    // a finger lands: its pulp pushes with `impact`'s force, stretched over `length` samples, heard through `residual`
    // (none: the whole force) for `tail` samples more once the finger has left, from where its field sits (gains).
    // `impact` must outlive the pulse (the impacts are solved once and never freed)
    void press(int length, const Impact* impact, const BiquadCoefficients* residual = nullptr, int tail = 0,
               double left_gain = 1.0, double right_gain = 1.0)
    {
        if (length <= 0 || impact == nullptr || impact->peak_force <= 0.0)
            return;
        Pulse* slot = &pulses_[0];
        for (Pulse& p : pulses_)
        {
            if (p.remaining() <= 0)
            {
                slot = &p;
                break;
            }
            if (p.remaining() < slot->remaining())
                slot = &p;
        }
        *slot = {};
        slot->length = length;
        slot->end = length + (residual != nullptr ? tail : 0);
        slot->impact = impact;
        // a copy: the model the coefficients came from may be replaced, and freed, while the pulse still rings
        slot->filtered = residual != nullptr;
        if (residual != nullptr)
            slot->residual = *residual;
        slot->left_gain = left_gain;
        slot->right_gain = right_gain;
    }

    // the force on the steel the listener hears during this sample (N), then one sample on; the same force from where
    // each finger landed is added to `left` and `right`
    double step(double& left, double& right)
    {
        double force = 0.0;
        for (Pulse& p : pulses_)
            if (p.remaining() > 0)
            {
                const double f = p.position < p.length ? p.force_at(p.position) : 0.0;
                const double heard = p.filtered ? p.filter.process(p.residual, f) : f;
                force += heard;
                left += p.left_gain * heard;
                right += p.right_gain * heard;
                ++p.position;
            }
        return force;
    }

    double step()
    {
        double left = 0.0, right = 0.0;
        return step(left, right);
    }

    bool idle() const
    {
        for (const Pulse& p : pulses_)
            if (p.remaining() > 0)
                return false;
        return true;
    }

    void release() { pulses_ = {}; }

private:
    struct Pulse
    {
        int position = 0, length = 0, end = 0;
        const Impact* impact = nullptr;
        double left_gain = 1.0, right_gain = 1.0;
        bool filtered = false;
        BiquadCoefficients residual;
        Biquad filter;
        int remaining() const { return end - position; }

        // the impact's force at the middle of sample `n`, read between its points (each point the middle of its
        // stretch; the ends held)
        double force_at(int n) const
        {
            const double at = (n + 0.5) * IMPACT_POINTS / length - 0.5;
            const int below = (int)std::floor(at);
            const double share = at - below;
            const auto point = [&](int i) { return impact->force[(size_t)std::clamp(i, 0, IMPACT_POINTS - 1)]; };
            return point(below) + share * (point(below + 1) - point(below));
        }
    };
    std::array<Pulse, MAX_CONTACTS> pulses_{};
};
} // namespace grmh
