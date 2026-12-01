// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A scale a handpan is tuned to: its name and its notes as its makers spell them ("Bb3", "F#4"), the ding first, then
// the fields around it from the lowest up. The spelling is the one source: the MIDI notes are read from it, at compile
// time when the scale is a constant (a misspelt note does not compile).
#pragma once

#include <array>
#include <stdexcept>
#include <vector>

namespace grmh
{
constexpr int MAX_SCALE_NOTES = 12;

// "D3", "Bb3", "F#4" -> 50, 58, 66
constexpr int midi_of_spelling(const char* name)
{
    constexpr int semitone[7] = {9, 11, 0, 2, 4, 5, 7}; // A B C D E F G
    if (name == nullptr || name[0] < 'A' || name[0] > 'G')
        throw std::invalid_argument("not a note name");
    int note = semitone[name[0] - 'A'];
    int i = 1;
    if (name[i] == '#')
        ++note, ++i;
    else if (name[i] == 'b')
        --note, ++i;
    const bool below_zero = name[i] == '-';
    if (below_zero)
        ++i;
    if (name[i] < '0' || name[i] > '9')
        throw std::invalid_argument("a note name ends with its octave");
    int octave = 0;
    for (; name[i] >= '0' && name[i] <= '9'; ++i)
        octave = 10 * octave + (name[i] - '0');
    if (name[i] != '\0')
        throw std::invalid_argument("not a note name");
    return note + 12 * ((below_zero ? -octave : octave) + 1);
}

struct Scale
{
    const char* name;
    int count; // notes
    std::array<const char*, MAX_SCALE_NOTES> spelled; // the first `count`, as published

    constexpr int note(int i) const { return midi_of_spelling(spelled[(size_t)i]); }

    std::vector<int> notes() const
    {
        std::vector<int> midi;
        for (int i = 0; i < count; ++i)
            midi.push_back(note(i));
        return midi;
    }
};

// the MIDI notes of a scale of N notes, at compile time
template <int N>
constexpr std::array<int, N> notes_of(const Scale& scale)
{
    if (scale.count != N)
        throw std::invalid_argument("the scale has another number of notes");
    std::array<int, N> midi{};
    for (int i = 0; i < N; ++i)
        midi[(size_t)i] = scale.note(i);
    return midi;
}
} // namespace grmh
