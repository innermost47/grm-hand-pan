// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "EquationsPanel.h"

#include <BinaryData.h>

#include "../../constants/plugin.hpp"
#include "../../constants/sizes.hpp"
#include "../../constants/theme.hpp"
#include "../style/HandPanLookAndFeel.h"
#include "../style/Typefaces.h"

using namespace grmh;
using namespace grmh::ui;

EquationsPanel::EquationsPanel() : link_("grm-core", juce::URL(plugin::GRM_CORE_PAGE))
{
    equations_ = juce::Drawable::createFromImageData(BinaryData::grmequations_svg, BinaryData::grmequations_svgSize);
    if (equations_ != nullptr)
        equations_->replaceColour(juce::Colours::black, HandPanLookAndFeel::colour(COLORS.text));
    link_.setFont(Typefaces::get().interface(TYPOGRAPHY.small), false, juce::Justification::centred);
    link_.setColour(juce::HyperlinkButton::textColourId, HandPanLookAndFeel::colour(COLORS.text_dim));
    link_.setTooltip("The GRM engine that brought these equations up from a network of known physics");
    addAndMakeVisible(link_);
}

void EquationsPanel::paint(juce::Graphics& g)
{
    if (equations_ == nullptr)
        return;
    const auto area = getLocalBounds().withTrimmedBottom(DIMENSIONS.modal_row).reduced(SPACING.xl).toFloat();
    equations_->drawWithin(g, area, juce::RectanglePlacement::centred, OPACITY.equations);
}

void EquationsPanel::resized() { link_.setBounds(getLocalBounds().removeFromBottom(DIMENSIONS.modal_row)); }
