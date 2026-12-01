// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The top of the editor (design/maquette.png): on the left the plugin's name (a loader under it while the instrument
// is being solved), the volume (V), the stereo width (W), the instrument's mistuning (M) and the instrument on
// the lap; in the middle the transport (play, pause, stop: the host's own transport when it plays), where the song is
// (bar.beat.step), the pattern's signature and its length in bars, and the tempo (the plugin's own in the standalone, the host's otherwise);
// on the right the scale (constants/scales.hpp). What moves is refreshed at the screen's rhythm (VBlankAttachment).
#pragma once

#include "../HandPanProcessor.h"
#include "../JuceHeader.h"
#include "../widgets/Knob.h"
#include "../widgets/LoadingIndicator.h"
#include "../widgets/TransportButton.h"

class TopBar : public juce::Component
{
public:
	explicit TopBar(HandPanProcessor& processor);

	void paint(juce::Graphics& g) override;
	void resized() override;
	void refresh(); // at every frame (VBlankAttachment)
	const LoadingIndicator& loader() const { return loader_; } // for tests

private:
	using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
	using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
	using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

	void choose_signature();
	void choose_bars();
	void show_pattern(); // the signature and the bars of the pattern being edited

	HandPanProcessor& processor_;
	Knob volume_{ "V" }, width_{ "W" }, mistuning_{ "M" };
	juce::ToggleButton on_lap_;
	juce::ToggleButton follow_playhead_;
	TransportButton play_{ TransportButton::Sign::play, "Play" };
	TransportButton pause_{ TransportButton::Sign::pause, "Pause" };
	TransportButton stop_{ TransportButton::Sign::stop, "Stop: back to the start" };
	juce::Label position_, tempo_shown_;
	juce::Slider tempo_{ juce::Slider::LinearBarVertical, juce::Slider::TextBoxLeft };
	juce::ComboBox signature_, bars_, scale_;
	LoadingIndicator loader_; // under the name, while the instrument is being solved
	int shown_version_ = -1;
	juce::Rectangle<int> title_area_; // where the plugin's name is written
	std::unique_ptr<SliderAttachment> volume_attachment_, width_attachment_, mistuning_attachment_, tempo_attachment_;
	std::unique_ptr<ButtonAttachment> on_lap_attachment_, follow_attachment_;
	std::unique_ptr<ComboBoxAttachment> scale_attachment_;
	juce::VBlankAttachment vblank_{ this, [this] { refresh(); } };

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TopBar)
};
