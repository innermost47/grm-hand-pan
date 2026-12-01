// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Everything the networks give for one set of settings: the tone fields, the cavity, and the sound model the audio
// thread plays. Solved on the solver thread, never on the audio thread.
#pragma once

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

#include "../constants/audio.hpp"
#include "../models/sound.hpp"
#include "biquad.hpp"
#include "cavity_network.hpp"
#include "couplings.hpp"
#include "handpan_networks.hpp"
#include "layout.hpp"
#include "mistuning.hpp"
#include "radiation.hpp"
#include "resting_finger.hpp"
#include "strike_table.hpp"

namespace grmh
{
class Model
{
public:
    // the networks' results for these settings, and the sound model at this sample rate, with what the measurements
    // calibrate (the calibrated instrument: solve_instrument in instrument.hpp)
    static Model solve(const Settings& settings, double sample_rate, const Calibration& calibration)
    {
        if (settings.notes.empty() || settings.notes.size() > (size_t)MAX_FIELDS)
            throw std::invalid_argument("a handpan has 1 to " + std::to_string(MAX_FIELDS) + " tone fields");
        if (!(sample_rate > 0.0))
            throw std::invalid_argument("the sample rate must be positive");

        Model model;
        model.cavity_ = solve_cavity(settings.on_lap ? CAVITY_RESONANCE_ON_LAP : CAVITY_RESONANCE_INTEGRAL_HANG,
                                     settings.temperature);
        for (const int note : settings.notes)
            model.fields_.push_back(solve_tone_field(note_frequency(note)));
        apply_mistuning(model.fields_, settings.instrument_seed,
                        calibration.mistuning_spread * std::max(0.0, settings.mistuning_amount));

        SoundModel& sound = model.sound_;
        sound.sample_rate = sample_rate;
        sound.field_count = (int)settings.notes.size();
        for (size_t i = 0; i < model.fields_.size(); ++i)
            sound.fields[i] = field_sound(settings.notes[i], model.fields_[i], model.cavity_.speed_of_sound,
                                          calibration.participation, sample_rate);
        find_couplings(model.fields_, calibration.coupling_rate, sample_rate, sound);
        sound.cavity = {model.cavity_.frequency.value, model.cavity_.quality_factor.value};
        const double air_density = ATMOSPHERIC_PRESSURE * M_AIR / (R_GAS * settings.temperature);
        sound.pressure_gain = air_density / (4.0 * PI * LISTENING_DISTANCE) / FULL_SCALE_PRESSURE;
        sound.contact = contact_sound(air_density, sample_rate);
        sound.contact.click_gain *= calibration.participation.click.value;
        apply_layout(sound, settings.notes, settings.stereo_width);
        return model;
    }

    static double note_frequency(int note) { return 440.0 * std::pow(2.0, (note - 69) / 12.0); }

    const std::vector<ToneField>& fields() const { return fields_; }
    const Cavity& cavity() const { return cavity_; }
    const SoundModel& sound() const { return sound_; }

private:
    // the finger on the steel: each MIDI velocity's impact (core/pulp_impact.hpp), and the pressure a force on the
    // sheet radiates. Newton: the volume the sheet sweeps accelerates by F / rho_s whatever shape it vibrates
    // in; at the click's wavelengths (above the modes, 11 cm and shorter) the 50 cm shell is a baffle:
    // p = rho0 F / (2 pi r rho_s) [KF00]. Each field hears it through its residual (FieldSound::click_residual).
    static ContactSound contact_sound(double air_density, double sample_rate)
    {
        ContactSound contact;
        contact.impacts = &impact_table();
        for (int velocity = 1; velocity < MIDI_VELOCITIES; ++velocity)
            contact.length[(size_t)velocity] =
                std::max(1, static_cast<int>(std::lround((*contact.impacts)[(size_t)velocity].duration * sample_rate)));
        const double surface_density = STEEL_DENSITY.value * SHELL_THICKNESS.value;
        contact.click_gain = air_density / (2.0 * PI * LISTENING_DISTANCE * surface_density) / FULL_SCALE_PRESSURE;
        return contact;
    }

    // a field ready to play: each mode's rotation per sample, the air it moves (the field's area times its radiation
    // factor), and the velocity each MIDI velocity's strike gives it (u = w J S(f) / M: the impact's spectrum at the
    // mode's frequency times its impulse, over the field's mass, times the mode's participation w at the sweet spot)
    static FieldSound field_sound(int note, const ToneField& field, double speed_of_sound,
                                  const Participation& participation, double sample_rate)
    {
        FieldSound sound;
        sound.note = note;
        const double radius = field.effective_radius.value;
        sound.area = PI * radius * radius;
        // the finger's click above the modes: a high-pass at the highest mode, ringing out over four of its periods
        double highest = 0.0;
        for (const Mode& m : field.modes)
            highest = std::max(highest, m.frequency.value);
        sound.click_residual = high_pass(highest, sample_rate);
        sound.click_tail = static_cast<int>(std::ceil(4.0 * sample_rate / highest));
        const double mass = STEEL_DENSITY.value * SHELL_THICKNESS.value * sound.area;
        const auto& strikes = strike_table();
        const auto& impacts = impact_table();
        for (size_t m = 0; m < field.modes.size(); ++m)
        {
            const double frequency = field.modes[m].frequency.value;
            ModeSound& mode = sound.modes[m];
            mode.angular_frequency = 2.0 * PI * frequency;
            mode.decay_rate = std::log(1000.0) / field.modes[m].t60.value; // -60 dB in T60
            const double decay = std::exp(-mode.decay_rate / sample_rate);
            const double angle = mode.angular_frequency / sample_rate;
            mode.rotation_re = decay * std::cos(angle);
            mode.rotation_im = decay * std::sin(angle);
            mode.radiating_area = sound.area * radiation_factor(field.modes[m].multipole_order,
                                                                mode.angular_frequency / speed_of_sound, radius);
            sound.rest_decay[m] =
                RestingFinger::antinode_decay(mode.angular_frequency, mass, FieldShapes::mass_shares()[m],
                                              strikes[(size_t)MIDI_VELOCITY_REFERENCE].pulp_hardening.value);
            for (int velocity = 1; velocity < MIDI_VELOCITIES; ++velocity)
            {
                const Strike& strike = strikes[(size_t)velocity];
                mode.strike_velocity[(size_t)velocity] =
                    participation.of_mode(m) * strike.impulse.value *
                    PulpImpact::expected_spectrum(impacts[(size_t)velocity], frequency, strike.contact_time.spread) /
                    mass;
            }
        }
        return sound;
    }

    std::vector<ToneField> fields_;
    Cavity cavity_{};
    SoundModel sound_;
};
} // namespace grmh
