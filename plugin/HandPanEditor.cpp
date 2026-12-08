// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HandPanEditor.h"

#include "../constants/sizes.hpp"
#include "../constants/theme.hpp"

using namespace grmh::ui;

HandPanEditor::HandPanEditor(HandPanProcessor& processor)
    : juce::AudioProcessorEditor(processor), top_bar_(processor), roll_(processor), bank_(processor), song_(processor),
      processor_(processor)
{
    setWantsKeyboardFocus(true);
    setLookAndFeel(&look_);
    for (juce::Component* c : {(juce::Component*)&top_bar_, (juce::Component*)&patterns_,
                               (juce::Component*)&sequencer_, (juce::Component*)&arranger_})
        addAndMakeVisible(c);
    sequencer_.addAndMakeVisible(roll_);
    patterns_.addAndMakeVisible(bank_);
    arranger_.addAndMakeVisible(song_);
    setSize(DIMENSIONS.editor_width, DIMENSIONS.editor_height);
}

HandPanEditor::~HandPanEditor() { setLookAndFeel(nullptr); }

// Space plays and stops the plugin's own clock only where the plugin is the application (standalone); in a host it is
// left unconsumed, so the host's window receives it and plays or stops the host itself
bool HandPanEditor::keyPressed(const juce::KeyPress& key)
{
    if (!processor_.standalone() || key != juce::KeyPress(juce::KeyPress::spaceKey))
        return false;
    grmh::Transport& transport = processor_.transport();
    if (transport.shown_playing())
        transport.stop();
    else
        transport.play();
    return true;
}

void HandPanEditor::paint(juce::Graphics& g) { g.fillAll(HandPanLookAndFeel::colour(COLORS.window)); }

void HandPanEditor::resized()
{
    auto area = getLocalBounds();
    top_bar_.setBounds(area.removeFromTop(DIMENSIONS.top_bar_height));
    area.reduce(SPACING.xl, SPACING.xl);
    patterns_.setBounds(area.removeFromLeft(DIMENSIONS.side_column));
    area.removeFromLeft(SPACING.xl);
    arranger_.setBounds(area.removeFromRight(DIMENSIONS.side_column));
    area.removeFromRight(SPACING.xl);
    sequencer_.setBounds(area);
    roll_.setBounds(sequencer_.content_area());
    bank_.setBounds(patterns_.content_area());
    song_.setBounds(arranger_.content_area());
    if (dialog_ != nullptr)
        dialog_->setBounds(getLocalBounds());
}

// at every frame: a dialog closed is freed (never from its own button, still running), a newer release shown once
void HandPanEditor::refresh()
{
    retired_dialog_.reset();
    if (dialog_ != nullptr && dialog_->dismissed())
        retired_dialog_ = std::move(dialog_);
    if (dialog_ == nullptr)
        if (const auto release = updates_->take())
            show_update(*release);
}

void HandPanEditor::show_update(const grmh::Release& release)
{
    const juce::String version(release.version);
    auto dialog = std::make_unique<Modal>("A new GRM Hand Pan is out");
    dialog->set_message("GRM Hand Pan " + version + " is available (this one is " +
                        juce::String(UpdateChecker::current_version()) +
                        "). Its release page tells what is new and has the downloads for every system.");
    dialog->add_link("Get GRM Hand Pan " + version, juce::URL(release.url));
    auto& again = dialog->add_checkbox("Don't ask me again for this version");
    dialog->add_button("Close");
    dialog->on_dismiss = [this, &again, version]
    {
        if (again.getToggleState())
            updates_->skip(version.toStdString());
    };
    if (dialog_ != nullptr)
    {
        dialog_->dismiss();
        retired_dialog_ = std::move(dialog_);
    }
    dialog_ = std::move(dialog);
    dialog_->show(*this);
}
