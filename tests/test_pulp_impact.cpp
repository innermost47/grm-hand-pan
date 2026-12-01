// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Ticket 12, the finger's impact followed in time on the exponential pulp of [D16]: the momentum the field takes is
// the strike network's, J = m v (1 + e); a faster finger presses harder, lets go sooner, and puts more of its impulse
// in the high frequencies. Against the strike network's half-sine (3 ms at the reference tap), the impact on the
// pulp is softer above 1 kHz: the pulp alone does not make the attack of the recordings (KANBAN, ticket 12).
#include <cmath>
#include <cstdio>

#include "../core/pulp_impact.hpp"
#include "../core/strike_network.hpp"
#include "../core/strike_table.hpp"
#include "support/test_report.hpp"

using namespace grmh;

int main()
{
    test::TestReport report("pulp impact");

    const double a = PulpImpact::pulp_scale(std::log(PULP_FORCE_RATIO) / (0.5 * (PULP_DEFLECTION_STEP_MIN +
                                                                                   PULP_DEFLECTION_STEP_MAX)));
    std::printf("  the pulp's law: a = %.2f mN\n", 1e3 * a);
    report.expect(a > 0.0 && a < 0.05, "the pulp starts soft: its force scale a few millinewtons [D16]");

    const Strike reference = solve_strike(TAP_VELOCITY_REFERENCE);
    const Impact tap = PulpImpact::simulate(reference);
    const double e = reference.restitution.value;
    const double mass = reference.impulse.value / (reference.velocity * (1.0 + e));
    std::printf("  reference tap (%.2f m/s, %.1f g): contact %.2f ms, peak %.2f N (half-sine %.2f ms, %.2f N)\n",
                reference.velocity, 1e3 * mass, 1e3 * tap.duration, tap.peak_force,
                1e3 * reference.contact_time.value, reference.peak_force.value);
    report.expect(std::fabs(PulpImpact::impulse(tap) / reference.impulse.value - 1.0) < 0.01,
                  "the field takes the strike network's momentum, m v (1 + e), within 1 %");
    report.expect(tap.duration > 2e-3 && tap.duration < 15e-3,
                  "the contact lasts milliseconds (an impact of about 10 ms at the sensor, [J03] transients under 5 ms)");

    const Strike hard = solve_strike(4.0 * TAP_VELOCITY_REFERENCE);
    const Impact slap = PulpImpact::simulate(hard);
    report.expect(slap.peak_force > 4.0 * tap.peak_force && slap.duration < tap.duration,
                  "a finger four times faster presses far harder, and lets go sooner");

    const double click = 2000.0;
    const double ours = PulpImpact::expected_spectrum(tap, click, reference.contact_time.spread);
    const double half_sine = expected_strike_spectrum(click, reference.contact_time);
    std::printf("  at 2 kHz: the impact %.1f dB, the strike network's 3 ms half-sine %.1f dB (of the impulse)\n",
                20.0 * std::log10(ours), 20.0 * std::log10(half_sine));
    const double brighter = PulpImpact::expected_spectrum(slap, click, hard.contact_time.spread);
    std::printf("  at 2 kHz, four times faster: %.1f dB of its impulse\n", 20.0 * std::log10(brighter));
    report.expect(brighter > 3.0 * ours, "a faster finger puts far more of its impulse at 2 kHz: a brighter attack");
    report.expect(std::fabs(PulpImpact::spectrum(tap, 0.0) - 1.0) < 1e-12, "the whole impulse at 0 Hz");

    // every MIDI velocity has its impact, solved once
    bool all = true;
    for (int velocity = 1; velocity < MIDI_VELOCITIES; ++velocity)
        all = all && impact_table()[(size_t)velocity].duration > 0.0;
    report.expect(all && impact_table()[100].peak_force > impact_table()[40].peak_force,
                  "every MIDI velocity has its impact, louder ones pressing harder");
    return report.finish();
}
