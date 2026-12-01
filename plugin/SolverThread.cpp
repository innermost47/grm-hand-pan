// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "SolverThread.h"

#include <cmath>
#include <exception>

#include "../constants/plugin.hpp"
#include "../constants/scales.hpp"
#include "../core/instrument.hpp"
#include "../core/layout.hpp"

SolverThread::SolverThread(juce::AudioProcessorValueTreeState& parameters, grmh::Mailbox<grmh::SoundModel>& models)
    : juce::Thread("GRM Hand Pan solver"), parameters_(parameters), models_(models)
{
}

SolverThread::~SolverThread() { stopThread(grmh::plugin::SOLVER_STOP_TIMEOUT_MS); }

grmh::Settings SolverThread::read_settings() const
{
    grmh::Settings settings;
    const int scale = juce::jlimit(0, (int)grmh::SCALES.size() - 1,
                                   (int)parameters_.getRawParameterValue(grmh::plugin::PARAM_SCALE)->load());
    settings.notes = grmh::SCALES[(size_t)scale].notes();
    settings.on_lap = parameters_.getRawParameterValue(grmh::plugin::PARAM_ON_LAP)->load() > 0.5f;
    const double width = parameters_.getRawParameterValue(grmh::plugin::PARAM_STEREO_WIDTH)->load();
    settings.stereo_width = std::round(width / grmh::plugin::STEREO_WIDTH_STEP) * grmh::plugin::STEREO_WIDTH_STEP;
    const double mistuning = parameters_.getRawParameterValue(grmh::plugin::PARAM_MISTUNING)->load();
    settings.mistuning_amount =
        std::round(mistuning / grmh::plugin::MISTUNING_STEP_PERCENT) * grmh::plugin::MISTUNING_STEP_PERCENT / 100.0;
    return settings;
}

void SolverThread::post(const grmh::SoundModel& sound)
{
    models_.post(new grmh::SoundModel(sound));
    {
        const std::lock_guard<std::mutex> lock(shown_lock_);
        shown_ = std::make_shared<const grmh::SoundModel>(sound);
    }
    ready_.store(true);
}

void SolverThread::run()
{
    while (!threadShouldExit())
    {
        models_.collect();
        const double rate = sample_rate_.load();
        const grmh::Settings settings = read_settings();
        // the instrument these settings ask for was already solved, or tried and failed: not again
        const bool attempted = rate == last_rate_ && settings.on_lap == last_settings_.on_lap &&
                               settings.instrument_seed == last_settings_.instrument_seed &&
                               settings.mistuning_amount == last_settings_.mistuning_amount &&
                               settings.notes == last_settings_.notes;
        try
        {
            if (rate > 0.0 && !attempted)
            {
                last_settings_ = settings;
                last_rate_ = rate;
                solving_.store(true);
                last_model_ = std::make_unique<grmh::Model>(grmh::solve_instrument(settings, rate));
                post(last_model_->sound());
                solving_.store(false);
            }
            else if (attempted && last_model_ != nullptr && settings.stereo_width != last_settings_.stereo_width)
            {
                // where the fields sound needs no network: a patched copy
                grmh::SoundModel sound = last_model_->sound();
                grmh::apply_layout(sound, settings.notes, settings.stereo_width);
                last_settings_.stereo_width = settings.stereo_width;
                post(sound);
            }
        }
        catch (const std::exception& e)
        {
            // the audio keeps the last model it took; these settings are not tried again
            juce::Logger::writeToLog(juce::String("GRM Hand Pan: the instrument could not be solved: ") + e.what());
            last_model_.reset(); // nothing of an older instrument to patch
            solving_.store(false);
        }
        wait(grmh::plugin::SOLVER_PERIOD_MS);
    }
}
