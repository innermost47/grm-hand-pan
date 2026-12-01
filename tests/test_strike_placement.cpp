// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Ticket 12, the place of a strike: the shapes of a field's modes (their nodes and antinodes), the octave 5 dB louder
// struck at 'O', the compound fifth 7 dB louder at 'P' [A15], nothing changed at 'D'; the place drawn on the roll
// reaches the engine.
#include <cmath>
#include <cstdio>

#include "../constants/scales.hpp"
#include "../constants/touch.hpp"
#include "../core/model.hpp"
#include "../core/engine.hpp"
#include "../core/pattern_compiler.hpp"
#include "support/test_report.hpp"

using namespace grmh;

namespace
{
constexpr double RATE = 48000.0;
const FieldPoint D{0.0, 0.0};

bool near(double a, double b, double tolerance = 1e-9) { return std::fabs(a - b) <= tolerance; }

void check_shapes(test::TestReport& report)
{
    const FieldPoint O = FieldShapes::octave_antinode(), P = FieldShapes::fifth_antinode();
    report.expect(near(FieldShapes::of_mode(0, D), 1.0) && near(FieldShapes::of_mode(0, {1.0, 0.0}), 0.0),
                  "the fundamental: highest at the apex 'D', still at the rim");
    report.expect(near(FieldShapes::of_mode(1, D), 0.0) && near(FieldShapes::of_mode(2, D), 0.0),
                  "'D' lies on the nodal lines of the octave and of the fifth [A15]");
    report.expect(near(FieldShapes::of_mode(1, O), 1.0) && near(FieldShapes::of_mode(1, P), 0.0) &&
                      near(FieldShapes::of_mode(2, P), 1.0) && near(FieldShapes::of_mode(2, O), 0.0),
                  "'O' the octave's antinode on the long axis, 'P' the fifth's on the short one");
    report.expect(FieldShapes::of_mode(1, {0.3, 0.0}) < 1.0 && FieldShapes::of_mode(1, {0.6, 0.0}) < 1.0,
                  "the octave moves most at 'O', less on either side of it");
    report.expect(near(FieldShapes::of_mode(3, D), 0.0) && near(FieldShapes::of_mode(4, {0.5, 0.0}), 0.0),
                  "the untuned (2,1) modes still on their nodal diameters");
    report.expect(FieldShapes::of_mode(0, {0.8, 0.8}) == 0.0, "a place off the field moves nothing");
}

void check_gains(test::TestReport& report)
{
    const FieldPoint O = FieldShapes::octave_antinode(), P = FieldShapes::fifth_antinode();
    bool same_at_d = true;
    for (size_t m = 0; m < (size_t)FIELD_MODES; ++m)
        same_at_d = same_at_d && near(StrikePlacement::mode_gain(m, D), 1.0);
    report.expect(same_at_d, "at 'D' every mode as the recordings calibrate it");
    report.expect(near(20.0 * std::log10(StrikePlacement::mode_gain(1, O)), OCTAVE_GAIN_AT_O_DB, 1e-9),
                  "at 'O' the octave 5 dB louder [A15]");
    report.expect(near(20.0 * std::log10(StrikePlacement::mode_gain(2, P)), FIFTH_GAIN_AT_P_DB, 1e-9),
                  "at 'P' the fifth 7 dB louder [A15]");
    report.expect(near(StrikePlacement::mode_gain(1, P), 1.0) && near(StrikePlacement::mode_gain(2, O), 1.0),
                  "each on the other's nodal line: unchanged");
    report.expect(near(StrikePlacement::mode_gain(1, {-O.x, 0.0}), StrikePlacement::mode_gain(1, O)),
                  "the octave's two antinodes alike");
    report.expect(near(StrikePlacement::mode_gain(0, O), 1.0) && near(StrikePlacement::mode_gain(3, P), 1.0),
                  "the fundamental and the untuned modes keep their participation");
}

void check_engine(test::TestReport& report)
{
    Settings settings;
    settings.notes.assign(D_KURD.begin(), D_KURD.end());
    const Model model = Model::solve(settings, RATE, Calibration{});
    const auto octave_after = [&](FieldPoint point)
    {
        Engine engine;
        engine.set_model(&model.sound());
        engine.play(D_KURD[4], 90, TouchKind::strike, point);
        return engine.amplitude(4, 1);
    };
    const double ratio = octave_after(FieldShapes::octave_antinode()) / octave_after(D);
    std::printf("  D4 struck at 'O': its octave %.2f dB louder than at 'D'\n", 20.0 * std::log10(ratio));
    report.expect(near(20.0 * std::log10(ratio), OCTAVE_GAIN_AT_O_DB, 1e-6), "the engine strikes where it is asked");

    Pattern pattern;
    PatternHit hit;
    hit.x = 0.4;
    hit.y = -0.2;
    pattern.hits = {hit};
    const auto strikes = PatternCompiler::compile(pattern, settings.notes, PlayerHands{});
    report.expect(strikes.size() == 1 && strikes[0].point == FieldPoint{0.4, -0.2} &&
                      strikes[0].kind == TouchKind::strike,
                  "a hit drawn on the roll is struck where it was drawn");
}
} // namespace

int main()
{
    test::TestReport report("strike placement");
    check_shapes(report);
    check_gains(report);
    check_engine(report);
    return report.finish();
}
