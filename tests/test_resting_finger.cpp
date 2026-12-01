// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Ticket 12, a finger laid on a field: the modal masses of the clamped shapes; a muted note dies fast; a finger on
// 'O' while the other hand strikes 'P' leaves the fifth singing over the octave (a harmonic, [A15] p. 38); a finger
// lifted leaves the field ringing as before; the roll's hits become lifts, fingers laid and strikes in that order (a
// harmonic one hit, its hands placed by the compiler, both hands taken), and a pattern of strikes alone compiles as
// before.
#include <cmath>
#include <cstdio>

#include "../constants/scales.hpp"
#include "../core/engine.hpp"
#include "../core/model.hpp"
#include <string>
#include <tuple>

#include "../core/pattern_compiler.hpp"
#include "../core/pattern_editor.hpp"
#include "../core/roll_geometry.hpp"
#include "support/test_report.hpp"

using namespace grmh;

namespace
{
constexpr double RATE = 48000.0;
constexpr int D4_FIELD = 4;

// the modes' amplitudes of D4 after `seconds`, struck at `at` (velocity 90), a finger first laid at `finger` if asked
std::array<double, FIELD_MODES> after(const SoundModel& sound, double seconds, FieldPoint at, bool laid,
                                      FieldPoint finger, bool lifted_at_once = false)
{
    Engine engine;
    engine.set_model(&sound);
    if (laid)
        engine.play(D_KURD[D4_FIELD], 0, TouchKind::rest, finger);
    engine.play(D_KURD[D4_FIELD], 90, TouchKind::strike, at);
    if (lifted_at_once)
        engine.play(D_KURD[D4_FIELD], 0, TouchKind::lift, finger);
    std::vector<float> block(256);
    for (int n = 0; n < (int)(seconds * RATE) / 256; ++n)
        engine.render(block.data(), 256);
    std::array<double, FIELD_MODES> a{};
    for (size_t m = 0; m < a.size(); ++m)
        a[m] = engine.amplitude(D4_FIELD, (int)m);
    return a;
}

double db(double ratio) { return 20.0 * std::log10(ratio + 1e-300); }

void check_masses(test::TestReport& report)
{
    const auto& s = FieldShapes::mass_shares();
    std::printf("  modal mass shares: %.4f %.4f %.4f %.4f %.4f\n", s[0], s[1], s[2], s[3], s[4]);
    // the mean of each shape squared over the disc, written out: (1 - r^2)^2 gives 1/5; r cos(theta) (1 - r^2)^2,
    // 1/60 over its peak squared; r^2 cos(2 theta) (1 - r^2)^2, 1/210 over its peak squared
    report.expect(std::fabs(s[0] - 0.2) < 1e-3, "the fundamental moves a fifth of the plate's mass (1/5)");
    const double octave = (1.0 / 60.0) / std::pow(0.4472135955 * 0.64, 2.0);
    const double two = (1.0 / 210.0) / std::pow(4.0 / 27.0, 2.0);
    report.expect(std::fabs(s[1] - octave) < 1e-3 && std::fabs(s[2] - octave) < 1e-3,
                  "the octave and the fifth: (1/60) over their peak squared");
    report.expect(std::fabs(s[3] - two) < 1e-3 && std::fabs(s[4] - two) < 1e-3,
                  "the (2,1) modes: (1/210) over their peak squared");
}

void check_engine(test::TestReport& report, const SoundModel& sound)
{
    const FieldPoint D{}, O = FieldShapes::octave_antinode(), P = FieldShapes::fifth_antinode();
    const FieldSound& d4 = sound.fields[D4_FIELD];
    for (size_t m = 0; m < 3; ++m)
        std::printf("  D4 mode %zu: T60 %.2f s free, %.2f s with a finger on its antinode\n", m,
                    std::log(1000.0) / d4.modes[m].decay_rate,
                    std::log(1000.0) / (d4.modes[m].decay_rate + d4.rest_decay[m]));

    const auto free = after(sound, 0.5, D, false, D);
    const auto muted = after(sound, 0.5, D, true, D);
    std::printf("  muted at 'D', 0.5 s on: the fundamental %.1f dB under the free note\n", db(muted[0] / free[0]));
    report.expect(muted[0] < 0.1 * free[0], "a muted note: the fundamental 20 dB under the free one within half a second");

    const auto open = after(sound, 0.5, P, false, O);
    const auto harmonic = after(sound, 0.5, P, true, O);
    std::printf("  struck at 'P', 0.5 s on: fifth over octave %.1f dB free, %.1f dB with a finger on 'O'; "
                "fifth over fundamental %.1f dB free, %.1f dB\n",
                db(open[2] / open[1]), db(harmonic[2] / harmonic[1]), db(open[2] / open[0]),
                db(harmonic[2] / harmonic[0]));
    report.expect(db(harmonic[2] / harmonic[1]) > db(open[2] / open[1]) + 10.0,
                  "a finger on 'O', a strike on 'P': the fifth rises far over the octave (a harmonic)");
    report.expect(harmonic[2] > 0.5 * open[2], "the fifth itself hardly touched: 'O' is on its nodal line");

    const auto lifted = after(sound, 0.5, D, true, D, true);
    report.expect(std::fabs(lifted[0] / free[0] - 1.0) < 1e-9, "a finger lifted: the field rings as if it never lay");
}

void check_compiler(test::TestReport& report)
{
    const std::vector<int> notes(D_KURD.begin(), D_KURD.end());
    Pattern plain;
    PatternHit hit;
    hit.field = 4;
    plain.hits = {hit};
    const auto strikes = PatternCompiler::compile(plain, notes, PlayerHands{});
    report.expect(strikes.size() == 1 && strikes[0].kind == TouchKind::strike, "strikes alone: compiled as before");

    Pattern muted = plain;
    muted.hits[0].kind = HitKind::muted;
    const auto m = PatternCompiler::compile(muted, notes, PlayerHands{});
    report.expect(m.size() == 3 && m[0].kind == TouchKind::lift && m[1].kind == TouchKind::rest &&
                      m[2].kind == TouchKind::strike && m[2].velocity > 0,
                  "a muted hit: what lay is lifted, the finger laid, the strike falls under it");

    // ticket 15: a harmonic is one hit, its two hands placed by the compiler wherever it is drawn (Anthony)
    const auto close = [](FieldPoint a, FieldPoint b) { return std::hypot(a.x - b.x, a.y - b.y) < 1e-12; };
    for (const auto& [kind, laid, struck, name] :
         {std::tuple{HitKind::harmonic_fifth, FieldShapes::octave_antinode(), FieldShapes::fifth_antinode(),
                     "the fifth: the finger laid on 'O', the strike on 'P'"},
          std::tuple{HitKind::harmonic_octave, FieldShapes::fifth_antinode(), FieldShapes::octave_antinode(),
                     "the octave: the finger laid on 'P', the strike on 'O'"}})
    {
        Pattern harmonic = plain;
        harmonic.hits[0].kind = kind;
        harmonic.hits[0].x = -0.7; // drawn anywhere: the place is the harmonic's own
        const auto h = PatternCompiler::compile(harmonic, notes, PlayerHands{});
        report.expect(h.size() == 3 && h[0].kind == TouchKind::lift && h[1].kind == TouchKind::rest &&
                          close(h[1].point, laid) && h[2].kind == TouchKind::strike && close(h[2].point, struck) &&
                          h[2].offset == 0.0 && h[2].velocity > 0,
                      std::string("a harmonic, one hit: ") + name);
    }
    Pattern crowded = plain;
    crowded.hits[0].kind = HitKind::harmonic_fifth;
    PatternHit other = hit;
    other.field = 2;
    report.expect(PatternEditor::add(crowded, other) < 0 && PatternEditor::hands_at(crowded, 0) == 2,
                  "a harmonic takes both hands: no other hit at its step");
    Pattern two = plain;
    PatternEditor::add(two, other);
    PatternEditor::set_kind(two, {0}, HitKind::harmonic_octave);
    report.expect(two.hits[0].kind == HitKind::strike, "a hit with a neighbour at its step cannot become a harmonic");
}
} // namespace

int main()
{
    test::TestReport report("resting finger");
    check_masses(report);
    Settings settings;
    settings.notes.assign(D_KURD.begin(), D_KURD.end());
    const Model model = Model::solve(settings, RATE, Calibration{});
    check_engine(report, model.sound());
    check_compiler(report);
    return report.finish();
}
