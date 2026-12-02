// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Asks GitHub, once per host process and on its own thread, for the plugin's latest release (as GRM Guitar does). A
// newer one the player has not chosen to skip is handed to the first editor that asks for it (take), which shows it.
// Shared by every instance of the plugin (juce::SharedResourcePointer): a project of ten handpans asks once. Offline,
// or without https (the Linux build has no curl), it says nothing.
#pragma once

#include <atomic>
#include <mutex>
#include <optional>
#include <string>

#include "../../models/release.hpp"
#include "../JuceHeader.h"

class UpdateChecker : private juce::Thread
{
public:
    UpdateChecker();
    ~UpdateChecker() override;

    // the newer release found, once (nothing while the check runs, nothing after it was taken)
    std::optional<grmh::Release> take();

    // "don't ask again for this version": remembered in the plugin's own settings, for every project
    void skip(const std::string& version);

    // the plugin's own version
    static std::string current_version();
    // is `candidate` ("v0.4.0", "0.4", "0.4.0-beta") later than `current`?
    static bool is_newer(const std::string& candidate, const std::string& current);
    // the latest release out of GitHub's answer (its tag_name), if it has one
    static std::optional<grmh::Release> parse(const juce::String& json);

private:
    void run() override;
    static juce::PropertiesFile::Options settings();

    std::mutex lock_;
    std::optional<grmh::Release> found_;
    std::atomic<bool> ready_{false};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UpdateChecker)
};
