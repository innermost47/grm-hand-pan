// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The finger's impact on the steel, followed in time: the finger's mass lands on its pulp, which stiffens as it is
// pressed (an exponential pulp [D16], F = a (exp(b d) - 1)), stops it, then gives back the energy it did not
// dissipate [J03] as it lets go. Loading follows the pulp's law; unloading follows the same law n times as steep from
// the deepest point, F = (F_max + a) exp(n b (d - d_max)) - a, which gives back exactly 1 / n of the energy taken in:
// n = 1 / e^2, e the restitution of the strike network. The sheet is taken as still under the finger (its point
// impedance, 8 sqrt(D rho h) = 85 N s/m for 0.93 mm of steel, moves it a few percent of the finger's speed).
//
// The force is mostly where the pulp is stiffest, near the deepest point: a peak on a soft start. Its shape changes
// with the finger's speed (a faster finger, a sharper peak, a brighter strike), which the half-sine of one shape did
// not. At the reference tap it is about 10 ms long and puts less above 1 kHz than the strike network's 3 ms half-sine
// (tests/test_pulp_impact): the pulp alone does not make the attack the recordings have.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <stdexcept>
#include <vector>

#include "../constants/core.hpp"
#include "../constants/player.hpp"
#include "../models/core.hpp"

namespace grmh
{
class PulpImpact
{
public:
    // the pulp's law: a in F = a (exp(b d) - 1), from its measured deflection at 2 N [D16] and its hardening b
    static double pulp_scale(double hardening)
    {
        return PULP_REFERENCE_FORCE / std::expm1(hardening * PULP_DEFLECTION_AT_REFERENCE_FORCE);
    }

    // the force of `strike` on the steel over its contact
    static Impact simulate(const Strike& strike)
    {
        const double v0 = strike.velocity, e = strike.restitution.value, b = strike.pulp_hardening.value;
        if (!(v0 > 0.0 && e > 0.0 && e < 1.0 && b > 0.0))
            throw std::invalid_argument("an impact needs a speed, a restitution within (0, 1) and a hardening pulp");
        const double mass = strike.impulse.value / (v0 * (1.0 + e)); // J = m v (1 + e)
        const double a = pulp_scale(b), steepness = 1.0 / (e * e);

        // half a period of the stiffest the pulp gets: a time step far finer than the contact
        const double peak_guess = b * 0.5 * mass * v0 * v0 + a;
        const double dt = PI * std::sqrt(mass / (b * peak_guess)) / STEPS_PER_HALF_PERIOD;
        double d = 0.0, v = v0, peak = 0.0, deepest = 0.0, t = 0.0;
        bool loading = true;
        const auto force = [&](double x)
        {
            if (loading)
                return a * std::expm1(b * std::max(0.0, x));
            return std::max(0.0, (peak + a) * std::exp(steepness * b * (x - deepest)) - a);
        };
        // the contact, sampled finely: the pulse is resampled on IMPACT_POINTS once its length is known
        std::vector<double> fine;
        fine.reserve(1 << 16);
        while (t < MAX_CONTACT_SECONDS)
        {
            // classic Runge-Kutta on (d, v): m dv/dt = -F(d)
            const auto accel = [&](double x) { return -force(x) / mass; };
            const double k1d = v, k1v = accel(d);
            const double k2d = v + 0.5 * dt * k1v, k2v = accel(d + 0.5 * dt * k1d);
            const double k3d = v + 0.5 * dt * k2v, k3v = accel(d + 0.5 * dt * k2d);
            const double k4d = v + dt * k3v, k4v = accel(d + dt * k3d);
            const double next_v = v + dt / 6.0 * (k1v + 2.0 * k2v + 2.0 * k3v + k4v);
            d += dt / 6.0 * (k1d + 2.0 * k2d + 2.0 * k3d + k4d);
            if (loading && next_v <= 0.0)
            {
                loading = false; // the finger stops: the pulp lets go from here
                deepest = d;
                peak = a * std::expm1(b * d);
            }
            v = next_v;
            t += dt;
            const double f = force(d);
            if (!loading && f <= 0.0)
                break;
            fine.push_back(f);
        }
        if (fine.empty() || loading)
            throw std::runtime_error("the finger's impact did not end");

        Impact impact;
        impact.duration = fine.size() * dt;
        impact.peak_force = peak;
        for (int i = 0; i < IMPACT_POINTS; ++i)
        {
            // the mean force over each of IMPACT_POINTS equal stretches: the impulse is kept whole
            const size_t from = fine.size() * (size_t)i / IMPACT_POINTS, to = fine.size() * (size_t)(i + 1) / IMPACT_POINTS;
            double sum = 0.0;
            for (size_t k = from; k < to; ++k)
                sum += fine[k];
            impact.force[(size_t)i] = to > from ? sum / (double)(to - from) : (i > 0 ? impact.force[(size_t)i - 1] : 0.0);
        }
        return impact;
    }

    // the impulse of a pulse (N s)
    static double impulse(const Impact& impact)
    {
        double sum = 0.0;
        for (double f : impact.force)
            sum += f;
        return sum * impact.duration / IMPACT_POINTS;
    }

    // the force the pulse puts at `frequency`, over its impulse (1 at 0 Hz), its length scaled by `stretch`
    static double spectrum(const Impact& impact, double frequency, double stretch = 1.0)
    {
        const double step = impact.duration * stretch / IMPACT_POINTS;
        std::complex<double> sum = 0.0;
        double area = 0.0;
        for (int i = 0; i < IMPACT_POINTS; ++i)
        {
            const double t = (i + 0.5) * step;
            sum += impact.force[(size_t)i] * std::polar(1.0, -2.0 * PI * frequency * t);
            area += impact.force[(size_t)i];
        }
        return area > 0.0 ? std::abs(sum) / area : 0.0;
    }

    // the same, averaged in energy over the uncertainty of the contact's length (log-normal, `spread` its relative
    // uncertainty): the zeros of one exact pulse are not those of a strike whose length is known within a range
    static double expected_spectrum(const Impact& impact, double frequency, double spread)
    {
        constexpr int half_width = 24; // samples of the distribution on each side
        constexpr double extent = 3.0; // sigmas covered
        double energy = 0.0, weights = 0.0;
        for (int i = -half_width; i <= half_width; ++i)
        {
            const double z = extent * i / half_width, w = std::exp(-0.5 * z * z);
            const double s = spectrum(impact, frequency, std::exp(z * spread));
            energy += w * s * s;
            weights += w;
        }
        return std::sqrt(energy / weights);
    }

private:
    static constexpr double STEPS_PER_HALF_PERIOD = 4000.0;
    static constexpr double MAX_CONTACT_SECONDS = 0.1; // far beyond any tap's contact: a safeguard
};
} // namespace grmh
