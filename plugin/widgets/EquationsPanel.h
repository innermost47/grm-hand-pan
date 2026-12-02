// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The left column of every dialog, as in GRM Guitar: discreet, the chain of relations through which a GRM network
// of known physics brought up S * E_quant = E_stock, and under it the link to grm-core, where that story is told.
#pragma once

#include <memory>

#include "../JuceHeader.h"

class EquationsPanel : public juce::Component
{
public:
    EquationsPanel();

    void paint(juce::Graphics& g) override;
    void resized() override;

    // false when the equations are missing from the binary data (for tests)
    bool has_equations() const { return equations_ != nullptr; }
    const juce::HyperlinkButton& link() const { return link_; }

private:
    std::unique_ptr<juce::Drawable> equations_;
    juce::HyperlinkButton link_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EquationsPanel)
};
