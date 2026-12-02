// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "Modal.h"

#include <algorithm>
#include <cmath>

#include "../../constants/sizes.hpp"
#include "../../constants/theme.hpp"
#include "../style/HandPanLookAndFeel.h"
#include "../style/Typefaces.h"

using namespace grmh;
using namespace grmh::ui;

namespace
{
juce::Colour colour(std::uint32_t argb) { return HandPanLookAndFeel::colour(argb); }
} // namespace

Modal::Modal(const juce::String& title)
{
    setWantsKeyboardFocus(true);
    addAndMakeVisible(side_);
    title_.setText(title, juce::dontSendNotification);
    title_.setFont(Typefaces::get().title(TYPOGRAPHY.display));
    title_.setColour(juce::Label::textColourId, colour(COLORS.text));
    addAndMakeVisible(title_);
    message_.setFont(Typefaces::get().interface(TYPOGRAPHY.body));
    message_.setColour(juce::Label::textColourId, colour(COLORS.text_dim));
    message_.setJustificationType(juce::Justification::topLeft);
    addAndMakeVisible(message_);
}

void Modal::set_message(const juce::String& text)
{
    message_.setText(text, juce::dontSendNotification);
    resized();
}

juce::HyperlinkButton& Modal::add_link(const juce::String& text, const juce::URL& url)
{
    auto& link = add_row(std::make_unique<juce::HyperlinkButton>(text, url));
    link.setFont(Typefaces::get().interface(TYPOGRAPHY.body), false, juce::Justification::centredLeft);
    link.setColour(juce::HyperlinkButton::textColourId, colour(COLORS.accent));
    link.setTooltip(url.toString(false));
    return link;
}

juce::ToggleButton& Modal::add_checkbox(const juce::String& text) { return add_row(std::make_unique<juce::ToggleButton>(text)); }

juce::TextButton& Modal::add_button(const juce::String& text, std::function<void()> on_click)
{
    auto button = std::make_unique<juce::TextButton>(text);
    button->onClick = [this, on_click = std::move(on_click)]
    {
        if (on_click)
            on_click();
        dismiss();
    };
    auto& added = *button;
    addAndMakeVisible(added);
    buttons_.push_back(std::move(button));
    resized();
    return added;
}

void Modal::show(juce::Component& parent)
{
    parent.addAndMakeVisible(this);
    setBounds(parent.getLocalBounds());
    toFront(true);
    grabKeyboardFocus();
}

void Modal::dismiss()
{
    if (dismissed_)
        return;
    dismissed_ = true;
    setVisible(false);
    if (on_dismiss)
        on_dismiss();
}

bool Modal::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)
        dismiss();
    return true; // a dialog keeps the keys from the window behind it
}

int Modal::message_height(int width) const
{
    juce::AttributedString text;
    text.append(message_.getText(), message_.getFont());
    juce::TextLayout layout;
    layout.createLayout(text, (float)width);
    return (int)std::ceil(layout.getHeight());
}

// as wide as the design system's dialog, as tall as its content needs (title, message, rows, buttons)
juce::Rectangle<int> Modal::panel_bounds() const
{
    const auto& d = DIMENSIONS;
    const int width = std::min(d.modal_width, getWidth());
    const int body = width - d.modal_side - 2 * d.modal_padding;
    const int content = 2 * d.modal_padding + d.modal_title + message_height(body) + SPACING.lg +
                        (int)rows_.size() * d.modal_row + SPACING.xl + d.button_height;
    const int height = std::min(std::clamp(content, d.modal_min_height, d.modal_max_height), getHeight());
    return getLocalBounds().withSizeKeepingCentre(width, height);
}

void Modal::paint(juce::Graphics& g)
{
    g.fillAll(colour(COLORS.window).withAlpha(OPACITY.dim));
    const auto panel = panel_bounds().toFloat();
    g.setColour(colour(COLORS.panel));
    g.fillRoundedRectangle(panel, BORDERS.corner);
    g.setColour(colour(COLORS.line));
    g.drawRoundedRectangle(panel, BORDERS.corner, BORDERS.hairline);
    const float divider = panel.getX() + (float)DIMENSIONS.modal_side;
    g.drawVerticalLine((int)divider, panel.getY() + (float)SPACING.xl, panel.getBottom() - (float)SPACING.xl);
}

void Modal::resized()
{
    const auto& d = DIMENSIONS;
    auto panel = panel_bounds();
    side_.setBounds(panel.removeFromLeft(d.modal_side));
    auto body = panel.reduced(d.modal_padding);
    title_.setBounds(body.removeFromTop(d.modal_title));

    auto buttons = body.removeFromBottom(d.button_height);
    for (auto it = buttons_.rbegin(); it != buttons_.rend(); ++it)
    {
        (*it)->setBounds(buttons.removeFromRight(d.modal_button_width));
        buttons.removeFromRight(SPACING.lg);
    }
    body.removeFromBottom(SPACING.xl);
    for (auto it = rows_.rbegin(); it != rows_.rend(); ++it)
        (*it)->setBounds(body.removeFromBottom(d.modal_row));
    body.removeFromBottom(SPACING.lg);
    message_.setBounds(body);
}
