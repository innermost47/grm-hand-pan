// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Note names to MIDI numbers: "D3", "Bb3", "F#4" -> 50, 58, 66; and back, as a musician writes them.
#pragma once

#include <stdexcept>
#include <string>

#include "../models/scale.hpp"

namespace grmh
{
inline int midi_of_name(const std::string& name)
{
    try
    {
        return midi_of_spelling(name.c_str());
    }
    catch (const std::invalid_argument&)
    {
        throw std::invalid_argument("not a note name: " + name);
    }
}

// a MIDI note's name as a musician writes it, in UTF-8, flats for the black keys (a handpan's scales are mostly
// written in flats): 58 -> "B♭3"
inline std::string name_of_midi(int midi)
{
    static const char* const names[12] = {"C", "D\xe2\x99\xad", "D", "E\xe2\x99\xad", "E", "F",
                                          "G\xe2\x99\xad", "G", "A\xe2\x99\xad", "A", "B\xe2\x99\xad", "B"};
    const int octave = midi / 12 - 1;
    return std::string(names[((midi % 12) + 12) % 12]) + std::to_string(octave);
}

// a note as its scale spells it, written as a musician does, in UTF-8: "Bb3" -> "B♭3", "F#4" -> "F♯4"
inline std::string written_name(const std::string& spelled)
{
    if (spelled.size() > 1 && spelled[1] == 'b')
        return spelled.substr(0, 1) + "\xe2\x99\xad" + spelled.substr(2);
    if (spelled.size() > 1 && spelled[1] == '#')
        return spelled.substr(0, 1) + "\xe2\x99\xaf" + spelled.substr(2);
    return spelled;
}
} // namespace grmh
