// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Ticket 11k-b: a touchpad's scroll cut into gestures, a bar each. A swipe, however hard, with its inertia, is one bar;
// swipes in a row are each a bar, the next one taken over the inertia of the one before; a turn back is a bar the
// other way at once; a pause ends a gesture; a slow swipe whose deltas wobble stays one bar.
#include <vector>

#include "../core/wheel_gestures.hpp"
#include "support/test_report.hpp"

using namespace grmh;

namespace
{
constexpr double FRAME_MS = 10.0; // a touchpad's events, about every frame

// a swipe: deltas rising to `peak`, then the inertia falling away from it (as the touchpad's driver sends them)
std::vector<double> swipe(double peak, int direction = 1)
{
    std::vector<double> deltas;
    for (double d = 0.2 * peak; d < peak; d *= 1.6)
        deltas.push_back(direction * d);
    for (double d = peak; d > 0.002; d *= 0.85)
        deltas.push_back(direction * d);
    return deltas;
}

// the bars asked for by these deltas, an event a frame from `time_ms` (moved on past them)
int bars(WheelGestures& wheel, const std::vector<double>& deltas, double& time_ms)
{
    int asked = 0;
    for (double d : deltas)
    {
        asked += wheel.feed(d, time_ms);
        time_ms += FRAME_MS;
    }
    return asked;
}

std::vector<double> joined(std::vector<double> first, const std::vector<double>& then)
{
    first.insert(first.end(), then.begin(), then.end());
    return first;
}
} // namespace

int main()
{
    test::TestReport report("wheel gestures");
    double time_ms = 0.0;

    {
        WheelGestures wheel;
        report.expect(bars(wheel, swipe(0.05), time_ms) == 1, "a light swipe: a bar");
    }
    {
        WheelGestures wheel;
        report.expect(bars(wheel, swipe(2.0), time_ms) == 1, "a hard swipe, its long inertia included: a bar, no more");
    }
    {
        WheelGestures wheel;
        const auto three = joined(joined(swipe(0.5), swipe(0.5)), swipe(0.5));
        report.expect(bars(wheel, three, time_ms) == 3, "three swipes in a row, no pause between: three bars");
    }
    {
        // each new swipe lands while the inertia of the one before is still strong (a third of its peak)
        WheelGestures wheel;
        std::vector<double> early;
        for (int s = 0; s < 4; ++s)
        {
            const auto one = swipe(0.5);
            size_t cut = 0;
            while (cut < one.size() && !(one[cut] < 0.5 / 3.0 && cut > 0 && one[cut] < one[cut - 1]))
                ++cut;
            early.insert(early.end(), one.begin(), one.begin() + (long)cut);
        }
        report.expect(bars(wheel, early, time_ms) == 4, "four quick swipes over each other's inertia: four bars");
    }
    {
        WheelGestures wheel;
        report.expect(bars(wheel, joined(swipe(0.5), swipe(0.5, -1)), time_ms) == 0,
                      "up then down at once: a bar up, a bar down, each taken");
        WheelGestures down;
        report.expect(bars(down, swipe(0.5, -1), time_ms) == -1, "a swipe down: a bar down");
    }
    {
        WheelGestures wheel;
        bars(wheel, swipe(0.3), time_ms);
        time_ms += 2.0 * WHEEL_GESTURE_GAP_MS;
        report.expect(bars(wheel, {0.01, 0.02, 0.03}, time_ms) == 1, "after a pause, a new gesture: another bar");
    }
    {
        // a slow swipe: its deltas wobble around a level, never falling to half their peak
        WheelGestures wheel;
        std::vector<double> slow;
        for (int i = 0; i < 40; ++i)
            slow.push_back(i % 2 == 0 ? 0.02 : 0.013);
        report.expect(bars(wheel, slow, time_ms) == 1, "a slow swipe that wobbles: a single bar");
    }
    {
        WheelGestures wheel;
        report.expect(bars(wheel, {0.01, 0.01}, time_ms) == 0, "a touch, under the threshold: nothing");
    }
    {
        // ticket 14: a mouse's notches (0.234 in JUCE's units on Windows), spun in one go or turned one by one
        constexpr double NOTCH = 60.0 / 256.0;
        WheelGestures wheel;
        report.expect(bars(wheel, std::vector<double>(8, NOTCH), time_ms) == 1, "a wheel spun in one go: one bar");
        int slow = 0;
        for (int i = 0; i < 3; ++i)
        {
            time_ms += 2.0 * WHEEL_GESTURE_GAP_MS;
            slow += wheel.feed(NOTCH, time_ms);
        }
        report.expect(slow == 3, "three notches turned one by one: three bars");
    }
    return report.finish();
}
