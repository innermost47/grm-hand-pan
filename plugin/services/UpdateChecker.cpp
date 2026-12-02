// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "UpdateChecker.h"

#include <vector>

#include "../../constants/plugin.hpp"

using namespace grmh;

UpdateChecker::UpdateChecker() : juce::Thread("GRM Hand Pan update check") { startThread(juce::Thread::Priority::low); }

UpdateChecker::~UpdateChecker() { stopThread(plugin::UPDATE_TIMEOUT_MS + 1000); }

std::optional<Release> UpdateChecker::take()
{
    if (!ready_.load())
        return std::nullopt;
    std::lock_guard<std::mutex> guard(lock_);
    ready_.store(false);
    auto release = found_;
    found_.reset();
    return release;
}

void UpdateChecker::skip(const std::string& version)
{
    juce::PropertiesFile file(settings());
    file.setValue(plugin::SKIPPED_VERSION_KEY, juce::String(version));
    file.saveIfNeeded();
}

std::string UpdateChecker::current_version() { return JucePlugin_VersionString; }

bool UpdateChecker::is_newer(const std::string& candidate, const std::string& current)
{
    // the numbers of a version, whatever surrounds them ("v0.4.0", "0.4", "0.4.0-beta")
    const auto numbers = [](const std::string& version)
    {
        std::vector<int> parts;
        const auto tokens = juce::StringArray::fromTokens(juce::String(version).trimCharactersAtStart("vV"), ".", "");
        for (const auto& token : tokens)
        {
            parts.push_back(token.getIntValue());
            if (!token.containsOnly("0123456789"))
                break; // "0-beta": its leading number, and nothing after it
        }
        return parts;
    };
    const auto a = numbers(candidate), b = numbers(current);
    for (size_t k = 0; k < std::max(a.size(), b.size()); ++k)
    {
        const int x = k < a.size() ? a[k] : 0, y = k < b.size() ? b[k] : 0;
        if (x != y)
            return x > y;
    }
    return false;
}

std::optional<Release> UpdateChecker::parse(const juce::String& json)
{
    const auto answer = juce::JSON::parse(json);
    const auto tag = answer.getProperty("tag_name", {}).toString();
    if (tag.isEmpty())
        return std::nullopt;
    return Release{tag.toStdString(), plugin::RELEASES_PAGE};
}

juce::PropertiesFile::Options UpdateChecker::settings()
{
    juce::PropertiesFile::Options options;
    options.applicationName = plugin::SETTINGS_NAME;
    options.folderName = plugin::SETTINGS_NAME;
    options.filenameSuffix = ".settings";
    options.osxLibrarySubFolder = "Application Support";
    return options;
}

void UpdateChecker::run()
{
    const auto stream = juce::URL(plugin::RELEASES_API)
                            .createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                                                   .withConnectionTimeoutMs(plugin::UPDATE_TIMEOUT_MS)
                                                   .withExtraHeaders(juce::String("User-Agent: ") +
                                                                     plugin::HTTP_USER_AGENT +
                                                                     "\r\nAccept: application/vnd.github+json"));
    if (stream == nullptr || threadShouldExit())
        return; // offline, or no https on this system: say nothing
    const auto release = parse(stream->readEntireStreamAsString());
    if (!release || !is_newer(release->version, current_version()))
        return;
    const juce::PropertiesFile file(settings());
    if (file.getValue(plugin::SKIPPED_VERSION_KEY) == juce::String(release->version))
        return;
    std::lock_guard<std::mutex> guard(lock_);
    found_ = release;
    ready_.store(true);
}
