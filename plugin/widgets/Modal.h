// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A dialog inside the plugin's window, in its style (as GRM Guitar's): it darkens the window, shows a panel with the
// equations of the GRM on its left (EquationsPanel), a title, a message, rows (a link, a checkbox) and buttons. Escape
// or a button closes it (it hides): on_dismiss is then called once. Its owner frees it later (not from on_dismiss:
// the click that closed it is still running).
#pragma once

#include <functional>
#include <memory>
#include <vector>

#include "../JuceHeader.h"
#include "EquationsPanel.h"

class Modal : public juce::Component
{
public:
    explicit Modal(const juce::String& title);

    void set_message(const juce::String& text);

    // the rows under the message, from the top (the dialog owns them): a link, a checkbox
    juce::HyperlinkButton& add_link(const juce::String& text, const juce::URL& url);
    juce::ToggleButton& add_checkbox(const juce::String& text);
    // a button of the bottom row, from left to right; on_click runs, then the dialog closes
    juce::TextButton& add_button(const juce::String& text, std::function<void()> on_click = nullptr);

    // covers `parent` and takes the keyboard
    void show(juce::Component& parent);
    void dismiss();

    std::function<void()> on_dismiss;
    bool dismissed() const { return dismissed_; }

    void paint(juce::Graphics& g) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;

    // for tests
    const EquationsPanel& equations() const { return side_; }
    int button_count() const { return (int)buttons_.size(); }
    juce::TextButton& button(int index) { return *buttons_[(size_t)index]; }

private:
    juce::Rectangle<int> panel_bounds() const;
    int message_height(int width) const;
    template <class Row>
    Row& add_row(std::unique_ptr<Row> row)
    {
        auto& added = *row;
        addAndMakeVisible(added);
        rows_.push_back(std::move(row));
        resized();
        return added;
    }

    EquationsPanel side_;
    juce::Label title_, message_;
    std::vector<std::unique_ptr<juce::Component>> rows_;
    std::vector<std::unique_ptr<juce::TextButton>> buttons_;
    bool dismissed_ = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Modal)
};
