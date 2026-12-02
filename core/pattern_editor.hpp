// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The changes the roll makes to a pattern. A player has two hands, a finger each: a step never holds more than two
// hits (a second hit on the same field is a flam). Hits are added at the end of the list, so that the indices of the
// others (a selection) still hold; a gesture (a drag) is computed from the pattern as it was when it began, never
// from its own last step, so that nothing drifts.
#pragma once

#include <algorithm>
#include <vector>

#include "../constants/sequencer.hpp"
#include "../models/pattern.hpp"

namespace grmh
{
class PatternEditor
{
public:
    static int hits_at(const Pattern& pattern, int step)
    {
        return (int)std::count_if(pattern.hits.begin(), pattern.hits.end(),
                                  [step](const PatternHit& h) { return h.step == step; });
    }

    // the hands the hits of a step take (a harmonic both)
    static int hands_at(const Pattern& pattern, int step)
    {
        int hands = 0;
        for (const PatternHit& h : pattern.hits)
            hands += h.step == step ? hands_of(h.kind) : 0;
        return hands;
    }

    // every step within the pattern and taking two hands at most
    static bool playable(const Pattern& pattern)
    {
        std::vector<int> count((size_t)std::max(0, pattern.step_count()), 0);
        for (const PatternHit& h : pattern.hits)
        {
            if (h.step < 0 || h.step >= pattern.step_count())
                return false;
            if ((count[(size_t)h.step] += hands_of(h.kind)) > MAX_HITS_PER_STEP)
                return false;
        }
        return true;
    }

    static std::vector<int> all(const Pattern& pattern)
    {
        std::vector<int> indices(pattern.hits.size());
        for (size_t i = 0; i < indices.size(); ++i)
            indices[i] = (int)i;
        return indices;
    }

    // the hit's index, or -1 when it does not fit (past the pattern, or more hands than two at its step)
    static int add(Pattern& pattern, const PatternHit& hit)
    {
        if (hit.step < 0 || hit.step >= pattern.step_count() ||
            hands_at(pattern, hit.step) + hands_of(hit.kind) > MAX_HITS_PER_STEP)
            return -1;
        pattern.hits.push_back(hit);
        return (int)pattern.hits.size() - 1;
    }

    static void remove(Pattern& pattern, std::vector<int> indices)
    {
        std::sort(indices.begin(), indices.end(), std::greater<int>());
        indices.erase(std::unique(indices.begin(), indices.end()), indices.end());
        for (int i : indices)
            if (i >= 0 && i < (int)pattern.hits.size())
                pattern.hits.erase(pattern.hits.begin() + i);
    }

    // the selection `delta` louder (or softer), from the pattern as the gesture began
    static void resize(Pattern& pattern, const Pattern& base, const std::vector<int>& indices, double delta)
    {
        pattern = base;
        for (int i : indices)
            if (valid(base, i))
                pattern.hits[(size_t)i].size = std::clamp(base.hits[(size_t)i].size + delta, 0.0, 1.0);
    }

    // the selection moved, from the pattern as the gesture began: `steps` later (or earlier), (dx, dy) further on
    // their fields (in their radius), and onto `field` when it is one hit (-1: the fields stay); false, and the
    // pattern as it began, when a hit would leave the pattern or a step would hold more than two
    static bool move(Pattern& pattern, const Pattern& base, const std::vector<int>& indices, int steps, int field,
                     double dx, double dy)
    {
        Pattern moved = base;
        for (int i : indices)
        {
            if (!valid(base, i))
                continue;
            PatternHit& h = moved.hits[(size_t)i];
            h.step += steps;
            if (field >= 0 && indices.size() == 1)
                h.field = field;
            h.x = std::clamp(h.x + dx, -1.0, 1.0);
            h.y = std::clamp(h.y + dy, -1.0, 1.0);
        }
        const bool fits = playable(moved);
        pattern = fits ? moved : base;
        return fits;
    }

    static void set_hand(Pattern& pattern, const std::vector<int>& indices, HandChoice hand)
    {
        for (int i : indices)
            if (valid(pattern, i))
                pattern.hits[(size_t)i].hand = hand;
    }

    // a strike, a muted strike, or a harmonic (models/pattern.hpp); a hit left as it was when its step has no hand
    // free for it (a harmonic takes both)
    static void set_kind(Pattern& pattern, const std::vector<int>& indices, HitKind kind)
    {
        for (int i : indices)
            if (valid(pattern, i))
            {
                PatternHit& hit = pattern.hits[(size_t)i];
                const HitKind was = hit.kind;
                hit.kind = kind;
                if (!playable(pattern))
                    hit.kind = was;
            }
    }

    // the selected hits, their steps from the earliest one (a clipboard)
    static std::vector<PatternHit> copy(const Pattern& pattern, const std::vector<int>& indices)
    {
        int first = pattern.step_count();
        for (int i : indices)
            if (valid(pattern, i))
                first = std::min(first, pattern.hits[(size_t)i].step);
        return copy(pattern, indices, first);
    }

    // the selected hits, their steps from `origin` (a clipboard: a bar's, from its first step, keeps its rests)
    static std::vector<PatternHit> copy(const Pattern& pattern, const std::vector<int>& indices, int origin)
    {
        std::vector<PatternHit> clip;
        for (int i : indices)
            if (valid(pattern, i))
            {
                clip.push_back(pattern.hits[(size_t)i]);
                clip.back().step -= origin;
            }
        return clip;
    }

    // the selected hits, their steps from the start of the bar of the earliest (a clipboard that keeps their place in
    // their bar: pasted into another bar, they fall on the same steps of it)
    static std::vector<PatternHit> copy_in_bar(const Pattern& pattern, const std::vector<int>& indices)
    {
        int first = pattern.step_count();
        for (int i : indices)
            if (valid(pattern, i))
                first = std::min(first, pattern.hits[(size_t)i].step);
        const int per_bar = pattern.steps_per_bar();
        return copy(pattern, indices, first / per_bar * per_bar);
    }

    // a clipboard put from the first step of each of these bars, over what they hold; the indices of the hits that fit
    static std::vector<int> paste_into_bars(Pattern& pattern, const std::vector<PatternHit>& clip,
                                            const std::vector<int>& bars)
    {
        std::vector<int> added;
        for (int bar : bars)
            if (bar >= 0 && bar < pattern.bars)
            {
                const auto put = paste(pattern, clip, bar * pattern.steps_per_bar());
                added.insert(added.end(), put.begin(), put.end());
            }
        return added;
    }

    // the hits of these bars
    static std::vector<int> in_bars(const Pattern& pattern, const std::vector<int>& bars)
    {
        const int per_bar = pattern.steps_per_bar();
        std::vector<int> indices;
        for (size_t i = 0; i < pattern.hits.size(); ++i)
            if (std::find(bars.begin(), bars.end(), pattern.hits[i].step / per_bar) != bars.end())
                indices.push_back((int)i);
        return indices;
    }

    // these bars' hits, their steps from the first of them (a clipboard)
    static std::vector<PatternHit> copy_bars(const Pattern& pattern, const std::vector<int>& bars)
    {
        if (bars.empty())
            return {};
        return copy(pattern, in_bars(pattern, bars), *std::min_element(bars.begin(), bars.end()) * pattern.steps_per_bar());
    }

    // the hits of these bars removed
    static void clear_bars(Pattern& pattern, const std::vector<int>& bars) { remove(pattern, in_bars(pattern, bars)); }

    // a clipboard put from the first step of each of these bars, in place of what they held (a bar copied onto
    // another is that bar again); the indices of the hits that fit
    static std::vector<int> paste_bars(Pattern& pattern, const std::vector<PatternHit>& clip, const std::vector<int>& bars)
    {
        clear_bars(pattern, bars);
        return paste_into_bars(pattern, clip, bars);
    }

    // these bars again, as they lie, right after the last of them, in place of what those held; `filled` the bars
    // they now hold (within the pattern); the indices of the hits that fit
    static std::vector<int> clone_bars(Pattern& pattern, const std::vector<int>& bars, std::vector<int>& filled)
    {
        filled.clear();
        if (bars.empty())
            return {};
        const auto [first, last] = std::minmax_element(bars.begin(), bars.end());
        const int span = *last - *first + 1, after = *last + 1;
        for (int bar : bars)
            if (bar + span < pattern.bars)
                filled.push_back(bar + span);
        const auto clip = copy_bars(pattern, bars);
        clear_bars(pattern, filled);
        return paste(pattern, clip, after * pattern.steps_per_bar());
    }

    // a clipboard put from `step` on; the indices of the hits that fit (the others are left out)
    static std::vector<int> paste(Pattern& pattern, const std::vector<PatternHit>& clip, int step)
    {
        std::vector<int> added;
        for (PatternHit h : clip)
        {
            h.step += step;
            const int index = add(pattern, h);
            if (index >= 0)
                added.push_back(index);
        }
        return added;
    }

    // the selection again, right after itself; the indices of the copies that fit
    static std::vector<int> clone(Pattern& pattern, const std::vector<int>& indices)
    {
        int last = -1;
        for (int i : indices)
            if (valid(pattern, i))
                last = std::max(last, pattern.hits[(size_t)i].step);
        if (last < 0)
            return {};
        return paste(pattern, copy(pattern, indices), last + 1);
    }

    static void clear(Pattern& pattern) { pattern.hits.clear(); }

    // `bars` bars long (one at least); the hits past the new end are removed
    static void set_bars(Pattern& pattern, int bars)
    {
        pattern.bars = std::max(1, bars);
        const int end = pattern.step_count();
        pattern.hits.erase(std::remove_if(pattern.hits.begin(), pattern.hits.end(),
                                          [end](const PatternHit& h) { return h.step >= end; }),
                           pattern.hits.end());
    }

    // in another signature (its steps a beat with it); the hits past the new end are removed
    static void set_signature(Pattern& pattern, TimeSignature signature, int steps_per_beat)
    {
        pattern.signature = signature;
        pattern.steps_per_beat = std::max(1, steps_per_beat);
        set_bars(pattern, pattern.bars);
    }

private:
    static bool valid(const Pattern& pattern, int i) { return i >= 0 && i < (int)pattern.hits.size(); }
};
} // namespace grmh
