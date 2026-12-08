// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Ticket 16, the scales: each spelled as its maker publishes it and read into MIDI notes, the ding lowest and the
// fields rising from it, within what the engine holds; D Kurd as it always was; the names written with their flats
// and sharps; every scale solved as an instrument, its fields tuned to its notes.
#include <cmath>
#include <cstdio>

#include "../constants/scales.hpp"
#include "../core/model.hpp"
#include "../core/note_names.hpp"
#include "support/test_report.hpp"

using namespace grmh;

int main()
{
    test::TestReport report("scales");

    report.expect(D_KURD == std::array<int, 9>{50, 57, 58, 60, 62, 64, 65, 67, 69},
                  "D Kurd, read from its spelling, is the D Kurd the instrument always had");
    report.expect(midi_of_name("F#4") == 66 && midi_of_name("Eb4") == 63 && midi_of_name("C3") == 48,
                  "spellings read: F#4 66, Eb4 63, C3 48");
    bool refused = false;
    try
    {
        midi_of_name("H3");
    }
    catch (const std::invalid_argument&)
    {
        refused = true;
    }
    report.expect(refused, "a misspelt note is refused");
    report.expect(written_name("Bb3") == "B\xe2\x99\xad" "3" && written_name("F#4") == "F\xe2\x99\xaf" "4" &&
                      written_name("D3") == "D3",
                  "names written as a musician does: B♭3, F♯4, D3");

    bool rising = true, held = true;
    for (const Scale& scale : SCALES)
    {
        const auto notes = scale.notes();
        held = held && scale.count == (int)notes.size() && scale.count == SCALE_NOTES && scale.count <= MAX_FIELDS;
        for (size_t i = 1; i < notes.size(); ++i)
            rising = rising && notes[i] > notes[i - 1];
    }
    report.expect(rising, "every scale: the ding lowest, the fields rising from it");
    report.expect(held, "every scale: nine notes, the ding and eight fields, within what the engine holds");
    report.expect(SCALES[1].note(8) == 72 && std::string(SCALES[1].name).find("Amara") != std::string::npos,
                  "Celtic minor and Amara, one scale (its high C5)");

    // every scale is an instrument: its fields tuned to its notes, from C3 to D5
    bool tuned = true;
    for (const Scale& scale : SCALES)
    {
        Settings settings;
        settings.notes = scale.notes();
        settings.mistuning_amount = 0.0;
        const Model model = Model::solve(settings, 48000.0, Calibration{});
        for (int i = 0; i < scale.count; ++i)
        {
            const double f = model.fields()[(size_t)i].modes[0].frequency.value;
            tuned = tuned && std::fabs(f / Model::note_frequency(scale.note(i)) - 1.0) < 1e-6 &&
                    model.sound().fields[(size_t)i].note == scale.note(i);
        }
        std::printf("  %-24s %d fields, %s to %s\n", scale.name, scale.count, scale.spelled[0],
                    scale.spelled[(size_t)scale.count - 1]);
    }
    report.expect(tuned, "every scale solves as an instrument, each field on its note");
    return report.finish();
}
