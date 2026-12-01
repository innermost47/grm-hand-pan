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
#include "../core/roll_geometry.hpp"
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
    // ticket 15: where its circle's centre is seen, (x, y) being in the room the circle has inside the field
    const double room = 1.0 - RollGeometry::hit_fraction(hit.size);
    report.expect(strikes.size() == 1 && strikes[0].point == FieldPoint{0.4 * room, -0.2 * room} &&
                      strikes[0].kind == TouchKind::strike,
                  "a hit drawn on the roll is struck where its circle's centre is seen");
    const RollPoint at_o = RollGeometry::room_place(FieldShapes::octave_antinode(), 0.3);
    const FieldPoint back = RollGeometry::field_place(at_o.x, at_o.y, 0.3);
    report.expect(near(back.x, FieldShapes::octave_antinode().x) && near(back.y, 0.0),
                  "a circle put on 'O' is struck on 'O' (the room's place and the field's, each the other's inverse)");
    // a circle this big cannot centre on 'O' without leaving its field: it stops at the rim, as drawn
    const RollPoint too_far = RollGeometry::room_place(FieldShapes::octave_antinode(), 0.9);
    const FieldPoint kept_in = RollGeometry::field_place(too_far.x, too_far.y, 0.9);
    report.expect(near(too_far.x, 1.0) && near(kept_in.x, 1.0 - RollGeometry::hit_fraction(0.9)),
                  "a loud hit's big circle stays inside its field, short of 'O'");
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
