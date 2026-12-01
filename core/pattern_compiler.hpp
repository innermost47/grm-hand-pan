// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A pattern as it is played, solved off the audio thread: each hit on its beat, struck by its hand, at the velocity
// of its circle and of that hand, where it was drawn; the strikes that share a field and a step are a flam, the
// loudest on the beat, each softer one a FLAM_GAP before the next. A muted hit strikes and leaves its finger on the
// field; a harmonic lays a finger on one sweet spot and strikes another; a finger laid stays until the field is
// touched again (lifted first, even by itself on the next loop).
#pragma once

#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>

#include "../constants/audio.hpp"
#include "../models/pattern.hpp"
#include "hand_assignment.hpp"
#include "roll_geometry.hpp"

namespace grmh
{
class PatternCompiler
{
public:
    // the MIDI velocity of a hit's circle (0..1)
    static int hit_velocity(double size)
    {
        const double share = std::clamp(size, 0.0, 1.0);
        return HIT_VELOCITY_MIN + (int)std::lround(share * (HIT_VELOCITY_MAX - HIT_VELOCITY_MIN));
    }

    // the velocity struck by `hand`: the weak hand's fingertip is slower, and a MIDI velocity is a fingertip speed
    // (an octave of speed every MIDI_VELOCITY_STEPS_PER_DOUBLING steps, constants/audio.hpp)
    static int hand_velocity(int velocity, Hand hand, const PlayerHands& player)
    {
        if (hand == strong_hand(player.handedness) || player.weak_hand_speed <= 0.0)
            return velocity;
        const double shift = MIDI_VELOCITY_STEPS_PER_DOUBLING * std::log2(player.weak_hand_speed);
        return std::clamp(velocity + (int)std::lround(shift), HIT_VELOCITY_MIN, HIT_VELOCITY_MAX);
    }

    // the strikes of `pattern` on an instrument of these notes (the ding first), by beat; a hit on a field the
    // instrument does not have, or past the pattern's end, is not played
    static std::vector<ScheduledStrike> compile(const Pattern& pattern, const std::vector<int>& notes,
                                                const PlayerHands& player)
    {
        const std::vector<Hand> hands = HandAssignment::assign(pattern, notes, player.handedness);
        const auto& hits = pattern.hits;
        std::vector<size_t> order;
        for (size_t i = 0; i < hits.size(); ++i)
            if (hits[i].field >= 0 && hits[i].field < (int)notes.size() && hits[i].step >= 0 &&
                hits[i].step < pattern.step_count())
                order.push_back(i);
        std::stable_sort(order.begin(), order.end(),
                         [&](size_t a, size_t b)
                         {
                             if (hits[a].step != hits[b].step)
                                 return hits[a].step < hits[b].step;
                             if (hits[a].field != hits[b].field)
                                 return hits[a].field < hits[b].field;
                             return hits[a].size > hits[b].size; // the loudest first: on the beat
                         });

        // each hit's place in its flam: the hits before it on the same field and step
        std::vector<int> grace(hits.size(), 0);
        for (size_t k = 0; k < order.size(); ++k)
            for (size_t j = k; j-- > 0 && same_place(hits[order[j]], hits[order[k]]);)
                ++grace[order[k]];

        // a field touched at a step: what lay on it is lifted first (at the earliest grace; only on the fields where
        // a finger may lie), then the fingers that stay are laid, then the strikes fall
        std::vector<bool> may_rest(notes.size(), false);
        for (size_t i : order)
            may_rest[(size_t)hits[i].field] = may_rest[(size_t)hits[i].field] || hits[i].kind != HitKind::strike;
        std::vector<ScheduledStrike> strikes;
        strikes.reserve(3 * order.size());
        for (size_t first = 0; first < order.size();)
        {
            size_t end = first;
            int earliest = 0;
            while (end < order.size() && same_place(hits[order[end]], hits[order[first]]))
                earliest = std::max(earliest, grace[order[end++]]);
            const PatternHit& lead = hits[order[first]];
            if (may_rest[(size_t)lead.field])
                strikes.push_back(
                    touch(lead, pattern, notes, hands[order[first]], -earliest * FLAM_GAP, TouchKind::lift));
            for (size_t k = first; k < end; ++k)
                if (hits[order[k]].kind != HitKind::strike)
                {
                    ScheduledStrike laid = touch(hits[order[k]], pattern, notes, hands[order[k]],
                                                 -grace[order[k]] * FLAM_GAP, TouchKind::rest);
                    laid.point = finger_place(hits[order[k]]);
                    strikes.push_back(laid);
                }
            for (size_t k = first; k < end; ++k)
            {
                ScheduledStrike s = touch(hits[order[k]], pattern, notes, hands[order[k]], -grace[order[k]] * FLAM_GAP,
                                          TouchKind::strike);
                s.point = strike_place(hits[order[k]]);
                s.velocity = hand_velocity(hit_velocity(hits[order[k]].size), s.hand, player);
                strikes.push_back(s);
            }
            first = end;
        }
        return strikes;
    }

    // where a hit strikes: where it is drawn; a harmonic on the sweet spot of the mode it brings out ('P' the fifth,
    // 'O' the octave)
    static FieldPoint strike_place(const PatternHit& hit)
    {
        switch (hit.kind)
        {
        case HitKind::harmonic_fifth:
            return FieldShapes::fifth_antinode();
        case HitKind::harmonic_octave:
            return FieldShapes::octave_antinode();
        default:
            return RollGeometry::field_place(hit.x, hit.y, hit.size); // where the player sees it
        }
    }

    // where its finger stays: a muted strike's where it struck; a harmonic's on the sweet spot of the mode it damps
    static FieldPoint finger_place(const PatternHit& hit)
    {
        switch (hit.kind)
        {
        case HitKind::harmonic_fifth:
            return FieldShapes::octave_antinode();
        case HitKind::harmonic_octave:
            return FieldShapes::fifth_antinode();
        default:
            return strike_place(hit);
        }
    }

private:
    static bool same_place(const PatternHit& a, const PatternHit& b) { return a.step == b.step && a.field == b.field; }

    static ScheduledStrike touch(const PatternHit& hit, const Pattern& pattern, const std::vector<int>& notes, Hand hand,
                                 double offset, TouchKind kind)
    {
        ScheduledStrike s;
        s.beat = hit.step * pattern.step_beats();
        s.offset = offset;
        s.note = notes[(size_t)hit.field];
        s.hand = hand;
        s.kind = kind;
        return s;
    }
};
} // namespace grmh
