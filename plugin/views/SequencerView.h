// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The Hand Pan Roll (design/README.md): one line a step, read from the bottom (played first) up, a bar on screen; on
// each line the instrument's fields in an arc, the ding in the middle, the others in satellite right and left; on
// them the hits, in the colour of the hand that strikes them, as big as they are loud; a hit glows when it plays,
// then fades. The lines of the bar's first beat, of the beats and of the off-beats stand out, to read the rhythm. On
// the left the bars and beats, on the right a LED a step (vermilion: the step playing); under the arcs the fields'
// names; above, the editing buttons and the left-hander's switch (the roll mirrored). The wheel scrolls through the
// bars, a bar a gesture however hard: a touchpad's swipe, a wheel spun in one go, or each notch turned slowly
// (core/wheel_gestures.hpp); while playing the view follows
// the playhead. What moves is refreshed at the screen's rhythm (VBlankAttachment).
//
// Drawing (Anthony, 26/11/2026, 01/12/2026): a click on a field puts a hit there, a drag up or down sets how loud; a
// hit taken by its body moves the selection (onto a sweet spot it comes close to), by its rim a drag up or down makes
// the selection louder or softer (the cursor tells which); each field shows its sweet spots 'D', 'O' and 'P' (named
// by a tooltip); Ctrl + drag from elsewhere draws a selection rectangle, Ctrl + click on a hit adds it to the selection or takes it out; a double-click removes a hit;
// a right click chooses the hand, and what the hit does: a strike, a muted strike (the finger stays: a bar across
// it) or a harmonic, both hands placed by themselves (marked 5 the fifth, 8 the octave; Anthony, 01/12/2026). A second hit on a field at a step is a flam; a third hit at a step is refused (two
// hands). A hit drawn while the transport is still is heard. A click on the gutter of the bars' numbers selects the
// bar whole, Ctrl + click adds another (or takes it out): Ctrl + C copies the bars as they lie, rests included;
// Ctrl + V puts them in the bar on screen (in each bar selected, when several are), in place of what it held, so that
// a bar is pasted bar after bar as the roll scrolls; Ctrl + D puts them right after the last, then selects those, so
// that Ctrl + D again goes on filling the pattern (Anthony, 01/12/2026). Ctrl + A selects the bar on screen, as its
// number clicked (Anthony, 08/12/2026: the button Select all keeps the whole pattern). The usual shortcuts: Ctrl + C,
// X, V, D (clone), Z, Shift + Z or Y, Delete, Escape.
#pragma once

#include <functional>
#include <vector>

#include "../../core/history.hpp"
#include "../../core/roll_geometry.hpp"
#include "../../core/wheel_gestures.hpp"
#include "../HandPanProcessor.h"
#include "../JuceHeader.h"
#include "../widgets/RollToolbar.h"

class SequencerView : public juce::Component, public juce::TooltipClient
{
public:
	explicit SequencerView(HandPanProcessor& processor);

	void paint(juce::Graphics& g) override;
	void resized() override;
	void mouseMove(const juce::MouseEvent& event) override;
	juce::String getTooltip() override; // the sweet spot under the mouse
	void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;
	void mouseDown(const juce::MouseEvent& event) override;
	void mouseDrag(const juce::MouseEvent& event) override;
	void mouseUp(const juce::MouseEvent& event) override;
	void mouseDoubleClick(const juce::MouseEvent& event) override;
	bool keyPressed(const juce::KeyPress& key) override;

	// at every frame (VBlankAttachment): follows the pattern, the playhead, the glows
	void refresh();
	// asks for `bars` bars up (later steps) or down from the bar last asked for, within the pattern: the roll glides
	// there, and a request made while it glides counts from where it goes (the wheel's way)
	void scroll_bars(int bars);

	// the editing commands (buttons and shortcuts); with bars selected (the gutter of their numbers clicked), copy takes
	// them as they lie, paste puts them in each selected bar, clone puts them right after the last, clear empties them
	void select_bar(int bar, bool add); // its hits selected; `add`: toggled among the bars already selected
	void select_all();
	void copy();
	void cut();
	void paste(); // into the bar on screen, on the steps the clipboard had in its bar
	void clone(); // the selection again, right after itself
	void clear(); // the selection, or the whole pattern when nothing is selected
	void remove_selection();
	void undo();
	void redo();

	// for tests: the step at the bottom line, the one it glides to, a hit's light (0 dark, 1 just struck), the selection, where a field's
	// circle or a hit is in the view
	double bottom_step() const { return bottom_; }
	double target_step() const { return target_bottom_; }
	float glow(size_t hit) const { return hit < glow_.size() ? glow_[hit] : 0.0f; }
	const std::vector<int>& selection() const { return selection_; }
	const std::vector<int>& selected_bars() const { return selected_bars_; }
	juce::Point<float> field_point(int step, int field) const;
	juce::Point<float> gutter_point(int step) const; // in the gutter of the bars' numbers, at a step's line
	juce::Point<float> hit_point(int hit) const;
	juce::Point<float> hit_rim_point(int hit) const; // on a hit's rim, on its right
	juce::Point<float> field_spot(int step, int field, grmh::FieldPoint place) const; // a place of a field's circle

private:
	enum class Drag
	{
		none,
		size,
		move,
		rectangle
	};

	void reload(); // the pattern or the hands changed
	void scroll_to(double bottom);
	int playing_step() const; // -1: none
	grmh::RollGeometry geometry() const;
	void light_step(int step); // the hits of a step that starts playing
	bool fade(double seconds); // true while something still glows
	float rhythm_mark(int step) const;

	grmh::RollPoint roll_point(juce::Point<float> view) const; // in the roll's area
	int hit_under(grmh::RollPoint point) const;                // -1: none
	bool field_under(grmh::RollPoint point, int& step, int& field) const;
	int column_of(int field) const;
	bool is_selected(int hit) const;
	void select_only(int hit);
	void toggle(int hit);
	void apply(const grmh::Pattern& pattern);                        // to the processor, no history
	void commit(const std::function<void(grmh::Pattern&)>& change); // a change of its own, undoable
	void hear(const grmh::PatternHit& hit);
	void show_hand_menu();
	void add_hit(grmh::RollPoint point, int step, int field);
	bool on_rim(int hit, grmh::RollPoint point) const; // the hit taken by its rim (how loud), not its body (where)
	void drag_move(grmh::RollPoint point);

	void paint_gutters(juce::Graphics& g, const grmh::RollGeometry& geometry, grmh::StepRange range) const;
	void paint_fields(juce::Graphics& g, const grmh::RollGeometry& geometry, grmh::StepRange range) const;
	void paint_hits(juce::Graphics& g, const grmh::RollGeometry& geometry, grmh::StepRange range) const;
	void paint_sweet_spots(juce::Graphics& g, grmh::RollPoint centre, double radius) const;
	void paint_names(juce::Graphics& g, const grmh::RollGeometry& geometry) const;

	HandPanProcessor& processor_;
	RollToolbar toolbar_;
	juce::ToggleButton left_handed_;
	juce::Rectangle<int> roll_area_, left_gutter_, right_gutter_, names_area_;

	int shown_version_ = -1;
	grmh::SlotId shown_slot_; // the pattern shown: another one starts a history and a selection of its own
	std::vector<int> columns_;          // each field's column
	std::vector<grmh::Hand> hit_hands_; // each hit's hand
	double bottom_ = 0.0;               // the step at the bottom line, gliding to the target
	double target_bottom_ = 0.0;        // the first step of the bar asked for
	grmh::WheelGestures wheel_;         // a touchpad's swipes, a bar each
	int shown_step_ = -1;               // the step playing, as last drawn
	std::vector<float> glow_;           // each hit's light
	double last_frame_ms_ = 0.0;


	std::vector<int> selection_;     // the selected hits' indices
	std::vector<int> selected_bars_; // the bars selected as wholes (their hits in the selection), in the order chosen
	bool bars_clipboard_ = false;    // the clipboard holds whole bars (pasted in place of what a bar holds)
	int shown_bar() const;           // the bar on screen (the one the roll glides to)
	int bar_under(float y) const;    // the bar of the line nearest to a height, within the pattern
	void paint_selected_bars(juce::Graphics& g, const grmh::RollGeometry& geometry) const;
	std::vector<grmh::PatternHit> clipboard_;
	grmh::History<grmh::Pattern> history_;
	Drag drag_ = Drag::none;
	grmh::Pattern before_gesture_, drag_base_; // the pattern before the gesture (undo), the one it computes from
	int anchor_ = -1;                          // the hit the gesture began on
	float down_y_ = 0.0f;
	juce::Rectangle<float> rectangle_; // the selection rectangle, in the roll's area

	juce::VBlankAttachment vblank_{ this, [this] { refresh(); } };

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SequencerView)
};
