// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The editor as a host opens it: its size, its widgets tied to the parameters (a knob moved is the parameter moved,
// the parameter moved is the knob moved), the signature chosen is the pattern's, the transport's buttons drive the
// plugin's clock.
#include <cstdio>

#include "../constants/plugin.hpp"
#include "../constants/scales.hpp"
#include "../constants/sizes.hpp"
#include "../core/pattern_compiler.hpp"
#include "../core/pattern_editor.hpp"
#include "../plugin/HandPanEditor.h"
#include "support/test_report.hpp"

using namespace grmh;

namespace
{
template <class T>
T* find_child(juce::Component& parent, const std::function<bool(T&)>& matches)
{
    for (auto* child : parent.getChildren())
    {
        if (auto* t = dynamic_cast<T*>(child); t != nullptr && matches(*t))
            return t;
        if (auto* deeper = find_child<T>(*child, matches))
            return deeper;
    }
    return nullptr;
}

// a mouse event on `c` at `at`, pressed at `down`
juce::MouseEvent mouse(juce::Component& c, juce::Point<float> at, juce::Point<float> down, juce::ModifierKeys mods,
                       bool dragged, int clicks = 1)
{
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), at, mods,
                            juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation,
                            juce::MouseInputSource::defaultRotation, juce::MouseInputSource::defaultTiltX,
                            juce::MouseInputSource::defaultTiltY, &c, &c, now, down, now, clicks, dragged);
}

const juce::ModifierKeys LEFT{juce::ModifierKeys::leftButtonModifier};
const juce::ModifierKeys COMMAND{juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::commandModifier};

void click(SequencerView& roll, juce::Point<float> at, juce::ModifierKeys mods = LEFT)
{
    roll.mouseDown(mouse(roll, at, at, mods, false));
    roll.mouseUp(mouse(roll, at, at, mods, false));
}

void drag(SequencerView& roll, juce::Point<float> from, juce::Point<float> to, juce::ModifierKeys mods = LEFT)
{
    roll.mouseDown(mouse(roll, from, from, mods, false));
    roll.mouseDrag(mouse(roll, to, from, mods, true));
    roll.mouseUp(mouse(roll, to, from, mods, true));
}

// the roll glides at the screen's rhythm: frames until it rests where it was asked to
void settle(SequencerView& roll)
{
    for (int frame = 0; frame < 60 && roll.bottom_step() != roll.target_step(); ++frame)
    {
        juce::Thread::sleep(16);
        roll.refresh();
    }
}

// ticket 11k-c: a bar selected whole from the gutter of its number, copied as it lies (its rests too), pasted into
// other bars, cloned on and on, emptied alone
void check_bar_copy(test::TestReport& report, HandPanProcessor& processor, SequencerView& roll)
{
    Pattern four = processor.pattern();
    four.bars = 4;
    four.hits.clear();
    PatternHit hit;
    hit.field = 2;
    for (int step : {1, 3})
    {
        hit.step = step;
        four.hits.push_back(hit);
    }
    processor.set_pattern(four);
    roll.refresh();
    roll.scroll_bars(-10);
    settle(roll);
    const int per_bar = four.steps_per_bar();
    const auto steps = [&]
    {
        std::vector<int> s;
        for (const PatternHit& h : processor.pattern().hits)
            s.push_back(h.step);
        std::sort(s.begin(), s.end());
        return s;
    };

    click(roll, roll.gutter_point(per_bar / 2));
    report.expect(roll.selected_bars() == std::vector<int>{0} && roll.selection().size() == 2,
                  "a click on the gutter of the bars' numbers: the bar selected, its two hits with it");
    roll.keyPressed(juce::KeyPress('c', juce::ModifierKeys::commandModifier, 0));
    roll.select_bar(2, false);
    roll.select_bar(3, true);
    report.expect(roll.selected_bars() == std::vector<int>{2, 3}, "Ctrl + click: another bar added");
    roll.keyPressed(juce::KeyPress('v', juce::ModifierKeys::commandModifier, 0));
    const int b2 = 2 * per_bar, b3 = 3 * per_bar;
    report.expect(steps() == std::vector<int>{1, 3, b2 + 1, b2 + 3, b3 + 1, b3 + 3},
                  "Ctrl + V: the bar in each bar selected, its rest on the first step kept");

    roll.select_bar(0, false);
    roll.keyPressed(juce::KeyPress('d', juce::ModifierKeys::commandModifier, 0));
    report.expect(roll.selected_bars() == std::vector<int>{1} && roll.selection().size() == 2 &&
                      PatternEditor::hits_at(processor.pattern(), per_bar + 1) == 1,
                  "Ctrl + D on a bar: the bar right after it, now selected");
    roll.keyPressed(juce::KeyPress('d', juce::ModifierKeys::commandModifier, 0));
    report.expect(PatternEditor::hits_at(processor.pattern(), b2 + 1) == 1 &&
                      PatternEditor::in_bars(processor.pattern(), {2}).size() == 2,
                  "Ctrl + D again: the next bar, in place of what it held (no flam over it)");

    roll.keyPressed(juce::KeyPress('z', juce::ModifierKeys::commandModifier, 0));
    roll.select_bar(1, false);
    roll.clear();
    report.expect(steps() == std::vector<int>{1, 3, b2 + 1, b2 + 3, b3 + 1, b3 + 3}, "Clear on a bar: that bar alone");
    roll.clear();
    report.expect(processor.pattern().hits.size() == 6, "Clear on a bar left empty: the pattern untouched");
    roll.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
    report.expect(roll.selected_bars().empty(), "Escape: no bar selected");

    // ticket 17: a bar copied, then pasted bar after bar as the roll scrolls (Ctrl + C, scroll, Ctrl + V...), each
    // paste in place of what the bar held
    Pattern other = processor.pattern();
    PatternHit lone;
    lone.field = 6;
    lone.step = 3 * per_bar + 5;
    other.hits.push_back(lone);
    processor.set_pattern(other);
    roll.refresh();
    roll.scroll_bars(-10);
    settle(roll);
    click(roll, roll.gutter_point(per_bar / 2));
    roll.keyPressed(juce::KeyPress('c', juce::ModifierKeys::commandModifier, 0));
    const auto bar_steps = [&](int bar)
    {
        std::vector<int> s;
        for (int i : PatternEditor::in_bars(processor.pattern(), {bar}))
            s.push_back(processor.pattern().hits[(size_t)i].step - bar * per_bar);
        std::sort(s.begin(), s.end());
        return s;
    };
    for (int bar = 1; bar <= 3; ++bar)
    {
        roll.scroll_bars(1);
        settle(roll);
        roll.keyPressed(juce::KeyPress('v', juce::ModifierKeys::commandModifier, 0));
    }
    report.expect(bar_steps(1) == std::vector<int>{1, 3} && bar_steps(2) == std::vector<int>{1, 3} &&
                      bar_steps(3) == std::vector<int>{1, 3},
                  "a bar copied, Ctrl + V on each bar the roll scrolls to: the bar there, its own hits gone");

    // ticket 23: Ctrl + A selects the bar on screen, not the whole pattern; Ctrl + C, scroll, Ctrl + V copies it
    Pattern sparse = processor.pattern();
    sparse.hits.clear();
    for (int step : {per_bar + 2, per_bar + 7})
    {
        hit.step = step;
        sparse.hits.push_back(hit);
    }
    hit.step = 0;
    sparse.hits.push_back(hit);
    processor.set_pattern(sparse);
    roll.refresh();
    roll.scroll_bars(-10);
    settle(roll);
    roll.scroll_bars(1);
    settle(roll);
    roll.keyPressed(juce::KeyPress('a', juce::ModifierKeys::commandModifier, 0));
    report.expect(roll.selected_bars() == std::vector<int>{1} && roll.selection().size() == 2,
                  "Ctrl + A on bar 2: that bar selected, its two hits, not the first bar's");
    roll.keyPressed(juce::KeyPress('c', juce::ModifierKeys::commandModifier, 0));
    roll.scroll_bars(2);
    settle(roll);
    roll.keyPressed(juce::KeyPress('v', juce::ModifierKeys::commandModifier, 0));
    report.expect(bar_steps(3) == std::vector<int>{2, 7} && bar_steps(0) == std::vector<int>{0} &&
                      bar_steps(1) == std::vector<int>{2, 7} && bar_steps(2).empty(),
                  "Ctrl + A, Ctrl + C, scroll two bars, Ctrl + V: bar 2 copied onto bar 4, the others as they were");
    roll.select_all();
    report.expect(roll.selection().size() == 5 && roll.selected_bars().empty(),
                  "the button Select all: still the whole pattern");
    roll.scroll_bars(-10);
    settle(roll);
    processor.set_pattern(Pattern{}); // the pattern as the checks after these expect it: empty, one bar
    roll.refresh();
}

// the roll's gestures and shortcuts, as Anthony validated them (26/11/2026)
void check_drawing(test::TestReport& report, HandPanProcessor& processor, SequencerView& roll)
{
    processor.transport().stop();
    processor.set_pattern(Pattern{});
    roll.refresh();
    click(roll, roll.field_point(0, 5));
    const auto& hits = [&]() -> const std::vector<PatternHit>& { return processor.pattern().hits; };
    report.expect(hits().size() == 1 && hits()[0].step == 0 && hits()[0].field == 5 &&
                      roll.selection() == std::vector<int>{0},
                  "a click on a field: a hit there, selected");

    drag(roll, roll.field_point(2, 4), roll.field_point(2, 4) - juce::Point<float>(0.0f, 80.0f));
    report.expect(hits().size() == 2 && hits()[1].size > 0.9, "a hit drawn with a drag up: loud");

    const double before = hits()[0].size;
    const auto rim = roll.hit_rim_point(0);
    drag(roll, rim, rim + juce::Point<float>(0.0f, 40.0f));
    report.expect(hits()[0].size < before && hits().size() == 2 && hits()[0].step == 0,
                  "a hit taken by its rim, dragged down: softer, at any time, and still in place");

    // ticket 15: taken by its body, a hit moves (and comes onto a sweet spot it nears)
    const PatternHit kept = hits()[0];
    drag(roll, roll.hit_point(0), roll.field_point(1, 5));
    report.expect(hits()[0].step == 1 && hits()[0].field == 5 && hits()[0].size == kept.size,
                  "a hit taken by its body, dragged: moved a step, its loudness kept");
    report.expect(std::fabs(hits()[0].x) < 1e-12 && std::fabs(hits()[0].y) < 1e-12,
                  "dropped near the middle of its field: on 'D'");
    drag(roll, roll.hit_point(0), roll.field_point(0, 5));
    report.expect(hits()[0].step == 0 && hits()[0].field == 5, "and back");

    click(roll, roll.hit_point(1), COMMAND);
    report.expect(roll.selection().size() == 2, "Ctrl + click on a hit: added to the selection");
    drag(roll, roll.hit_point(1), roll.field_point(6, 4), COMMAND);
    report.expect(hits()[0].step == 4 && hits()[1].step == 6 && hits()[0].field == 5,
                  "Ctrl + drag: the selection moved four steps later, each on its field");

    roll.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
    drag(roll, roll.field_point(15, 0) + juce::Point<float>(-400.0f, -10.0f),
         roll.field_point(5, 0) + juce::Point<float>(400.0f, 30.0f), COMMAND);
    report.expect(roll.selection() == std::vector<int>{1}, "Ctrl + drag elsewhere: a rectangle selects what it covers");

    click(roll, roll.field_point(6, 2));
    click(roll, roll.field_point(6, 7));
    report.expect(hits().size() == 3 && PatternEditor::hits_at(processor.pattern(), 6) == 2,
                  "a third hit at a step: refused (two hands)");

    roll.keyPressed(juce::KeyPress('a', juce::ModifierKeys::commandModifier, 0));
    roll.keyPressed(juce::KeyPress(juce::KeyPress::deleteKey));
    report.expect(hits().empty(), "Ctrl + A, Delete: the pattern emptied");
    roll.keyPressed(juce::KeyPress('z', juce::ModifierKeys::commandModifier, 0));
    report.expect(hits().size() == 3, "Ctrl + Z: back");
    roll.keyPressed(juce::KeyPress('z', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier, 0));
    report.expect(hits().empty(), "Ctrl + Shift + Z: emptied again");
    roll.undo();

    // ticket 19: hits copied (SELECT, COPY), the roll scrolled to the next bar, PASTE: the same steps of that bar
    // (Anthony, 02/12/2026: they fell shifted, from the step last clicked)
    Pattern two = processor.pattern();
    two.bars = 2;
    processor.set_pattern(two);
    roll.refresh();
    roll.select_all();
    roll.copy();
    roll.scroll_bars(1);
    settle(roll);
    roll.paste();
    const int per_bar = two.steps_per_bar();
    std::vector<int> first, second;
    for (const PatternHit& h : hits())
        (h.step < per_bar ? first : second).push_back(h.step % per_bar);
    std::sort(first.begin(), first.end());
    std::sort(second.begin(), second.end());
    report.expect(hits().size() == 6 && roll.selection().size() == 3 && first == second,
                  "SELECT, COPY, the next bar on screen, PASTE: the three hits on the same steps of that bar, selected");

    roll.mouseDoubleClick(mouse(roll, roll.hit_point(5), roll.hit_point(5), LEFT, false, 2));
    report.expect(hits().size() == 5, "a double-click on a hit: removed");
    roll.scroll_bars(-1);
    settle(roll);
    click(roll, roll.hit_point(0));
    roll.clear();
    report.expect(hits().size() == 4, "Clear with a hit selected: that hit");
    roll.clear();
    report.expect(hits().empty(), "Clear with nothing selected: the whole pattern");

    // ticket 15: a hit dropped near 'O' lands on it, and is struck on it
    const FieldPoint o = FieldShapes::octave_antinode();
    click(roll, roll.field_spot(3, 4, {o.x + 0.03, 0.02}));
    const auto compiled = PatternCompiler::compile(processor.pattern(), processor.notes(), PlayerHands{});
    report.expect(hits().size() == 1 && compiled.size() == 1 &&
                      std::hypot(compiled[0].point.x - o.x, compiled[0].point.y - o.y) < 1e-9,
                  "a hit put near 'O': on 'O', exactly, as heard");
    roll.clear();
    check_bar_copy(report, processor, roll);
}

// the banks, a pattern's length, and the session saved then loaded into another plugin
void check_patterns(test::TestReport& report, HandPanProcessor& processor, HandPanEditor& editor)
{
    PatternsView& bank = editor.patterns_view();
    SequencerView& roll = editor.sequencer_view();
    click(roll, roll.field_point(1, 3));
    report.expect(processor.library().used({0, 0}), "a hit drawn: the pattern A1 is used");

    bank.show_bank(1);
    bank.choose(4);
    roll.refresh();
    report.expect(processor.library().current() == SlotId{1, 4} && processor.pattern().hits.empty() &&
                      roll.selection().empty(),
                  "B5 chosen: an empty pattern edited, nothing selected");
    click(roll, roll.field_point(0, 0));
    roll.keyPressed(juce::KeyPress('z', juce::ModifierKeys::commandModifier, 0));
    roll.keyPressed(juce::KeyPress('z', juce::ModifierKeys::commandModifier, 0));
    report.expect(processor.pattern().hits.empty(), "its history is its own: undo stops at its first change");
    click(roll, roll.field_point(0, 0));

    auto* bars = find_child<juce::ComboBox>(editor, [](juce::ComboBox& c) { return c.getText() == "1 bar"; });
    report.expect(bars != nullptr, "the pattern's length shows: 1 bar");
    if (bars != nullptr)
    {
        bars->setText("4 bars", juce::sendNotificationSync);
        report.expect(processor.pattern().bars == 4 && processor.pattern().step_count() == 64,
                      "4 bars chosen: the pattern is four bars long");
    }
    PatternSlot named = processor.library().slot({1, 4});
    named.name = "Groove";
    named.pattern.hits[0].kind = HitKind::muted; // ticket 12: what a hit does is saved too
    processor.set_slot({1, 4}, named);

    juce::MemoryBlock saved;
    processor.getStateInformation(saved);
    HandPanProcessor reloaded;
    reloaded.setStateInformation(saved.getData(), (int)saved.getSize());
    report.expect(reloaded.library() == processor.library(),
                  "saved and loaded again, bit for bit: every pattern, its name, length and hits, the one edited");
    report.expect(reloaded.hands().handedness == processor.hands().handedness &&
                      reloaded.pattern().hits.size() == 1 && reloaded.library().name({1, 4}) == "Groove",
                  "the hands too, and B5 'Groove' is the one edited");

    bank.show_bank(0);
    bank.choose(0);
    report.expect(processor.library().current() == SlotId{0, 0} && processor.pattern().hits.size() == 1,
                  "back to A1: its hit is still there");
}

// ticket 21: where the plugin is the application (standalone), Space plays and stops its own clock
void check_standalone_space(test::TestReport& report)
{
    juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
    HandPanProcessor processor;
    juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Undefined);
    processor.setPlayConfigDetails(0, 2, 48000.0, 512);
    processor.prepareToPlay(48000.0, 512);
    HandPanEditor editor(processor);
    juce::AudioBuffer<float> block(2, 512);
    juce::MidiBuffer none;
    processor.processBlock(block, none);
    const bool consumed = editor.keyPressed(juce::KeyPress(juce::KeyPress::spaceKey));
    processor.processBlock(block, none);
    const bool played = processor.transport().shown_playing();
    editor.keyPressed(juce::KeyPress(juce::KeyPress::spaceKey));
    processor.processBlock(block, none);
    report.expect(processor.standalone() && consumed && played && !processor.transport().shown_playing() &&
                      processor.transport().shown_beat() == 0.0,
                  "standalone: Space plays, Space again stops (back to the start)");
}

// the arranger: blocks added, turned, repeated, moved, removed; the song saved; Song played, the roll following it
void check_arranger(test::TestReport& report, HandPanProcessor& processor, HandPanEditor& editor)
{
    ArrangerView& song = editor.arranger_view();
    song.add_edited();                // A1
    song.add_rest();                  // a bar of silence
    song.drop_pattern(1 * PATTERNS_PER_BANK + 4, 1); // B5 dropped between them
    song.refresh();
    const auto& blocks = [&]() -> const std::vector<ArrangementBlock>& { return processor.arrangement().blocks; };
    report.expect(song.row_count() == 3 && blocks()[0].slot == SlotId{0, 0} && blocks()[1].slot == SlotId{1, 4} &&
                      blocks()[2].rest,
                  "+ Pattern (A1), + Rest, and B5 dropped between them");
    report.expect(song.row(1).name().startsWith("Groove") && song.row(1).name().contains("B5"),
                  "a block shows its pattern's name and place: Groove (B5)");
    song.change_count(0, 1);
    song.next_variation(0);
    report.expect(blocks()[0].count == 2 && blocks()[0].slot == SlotId{1, 0}, "A1 played twice, then turned to B1");
    song.next_variation(0);
    song.next_variation(0);
    song.next_variation(0);
    song.move(2, 0);
    report.expect(blocks()[0].rest && blocks()[1].slot == SlotId{0, 0}, "the silence moved first; the block back to A1");
    song.set_rest_signature(0, {7, 8});
    report.expect(blocks()[0].signature == TimeSignature{7, 8}, "the silence's bars in 7/8");
    song.remove(0);
    report.expect(song.row_count() == 2 && !blocks()[0].rest, "the silence removed");
    song.keyPressed(juce::KeyPress('z', juce::ModifierKeys::commandModifier, 0));
    report.expect(song.row_count() == 3 && blocks()[0].rest && blocks()[0].signature == TimeSignature{7, 8},
                  "Ctrl + Z in the arranger: the silence back, in 7/8");
    song.keyPressed(juce::KeyPress('y', juce::ModifierKeys::commandModifier, 0));
    report.expect(song.row_count() == 2, "Ctrl + Y: removed again");
    song.undo();
    song.undo();
    report.expect(blocks()[0].signature == TimeSignature{}, "undone once more: the silence back in 4/4");
    song.redo();
    song.redo();

    // the list scrolls
    for (int i = 0; i < 30; ++i)
        song.add_rest();
    song.refresh();
    song.viewport().setViewPosition(0, 400);
    report.expect(song.scrolls() && song.viewport().getViewPositionY() == 400,
                  "thirty-two blocks: the list is taller than the zone, and it scrolls");
    for (int i = 0; i < 30; ++i)
        song.undo();
    report.expect(song.row_count() == 2, "the thirty silences undone one by one");

    juce::MemoryBlock saved;
    processor.getStateInformation(saved);
    HandPanProcessor reloaded;
    reloaded.setStateInformation(saved.getData(), (int)saved.getSize());
    report.expect(reloaded.arrangement() == processor.arrangement(), "the song saved and loaded again");

    // Song on: the song plays; at beat 8 (A1 played twice) B5 plays, and the roll follows it
    auto* song_switch = processor.parameters().getParameter(plugin::PARAM_SONG);
    song_switch->setValueNotifyingHost(1.0f);
    processor.select_pattern({0, 0});
    processor.transport().stop();
    processor.transport().play();
    processor.prepareToPlay(48000.0, 512);
    juce::AudioBuffer<float> block(2, 512);
    juce::MidiBuffer none;
    for (int samples = 0; samples < (int)(8.5 * 60.0 / TEMPO_DEFAULT * 48000.0); samples += 512)
        processor.processBlock(block, none);
    song.refresh();
    report.expect(song.row(1).playing() && !song.row(0).playing() && processor.library().current() == SlotId{1, 4},
                  "Song on, beat 8.5: B5 plays, in hanada, and the roll shows it");

    // Loop on the first block (A1 twice: 8 beats); at beat 8.5 + 8 the loop is in its second round, A1 again
    song.select(0, false);
    song.set_loop(true);
    report.expect(processor.arrangement().loop && song.row(0).selected() && !song.row(1).selected(),
                  "A1 selected, Loop on");
    for (int samples = 0; samples < (int)(8.0 * 60.0 / TEMPO_DEFAULT * 48000.0); samples += 512)
        processor.processBlock(block, none);
    song.refresh();
    report.expect(song.row(0).playing() && !song.row(1).playing(), "Loop on, beat 16.5: A1 plays again, not B5");
    song.select(1, true);
    report.expect(song.row(0).selected() && song.row(1).selected(), "Shift + click on B5: A1 and B5 selected");

    juce::MemoryBlock looped;
    processor.getStateInformation(looped);
    HandPanProcessor again;
    again.setStateInformation(looped.getData(), (int)looped.getSize());
    report.expect(again.arrangement() == processor.arrangement(), "the loop and the selection saved");
    song.set_loop(false);
    processor.transport().stop();
    song_switch->setValueNotifyingHost(0.0f);

    // ticket 21: in a host, Space is the host's: left unconsumed, the plugin's clock still
    processor.processBlock(block, none);
    const bool consumed = editor.keyPressed(juce::KeyPress(juce::KeyPress::spaceKey));
    processor.processBlock(block, none);
    report.expect(!consumed && !processor.transport().shown_playing(),
                  "hosted: Space left to the host, the plugin's clock does not play");

    // the loader turns while the instrument is solved
    editor.top_bar().refresh();
    report.expect(editor.top_bar().loader().active() == processor.solving(), "the loader shows while it solves");
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    test::TestReport report("editor");
    HandPanProcessor processor;
    processor.setPlayConfigDetails(0, 2, 48000.0, 512);
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
    report.expect(editor != nullptr && editor->getWidth() == ui::DIMENSIONS.editor_width &&
                      editor->getHeight() == ui::DIMENSIONS.editor_height,
                  "the editor opens at its size");

    auto* volume = find_child<juce::Slider>(*editor, [](juce::Slider& s) { return s.getName() == "V"; });
    auto* width = find_child<juce::Slider>(*editor, [](juce::Slider& s) { return s.getName() == "W"; });
    report.expect(volume != nullptr && width != nullptr, "the V and W knobs are there");
    if (volume != nullptr && width != nullptr)
    {
        volume->setValue(-12.0, juce::sendNotificationSync);
        const float volume_db = processor.parameters().getRawParameterValue(plugin::PARAM_VOLUME)->load();
        report.expect(std::fabs(volume_db + 12.0f) < 0.05f, "V moved is the volume moved");
        // on the message thread, an attachment follows its parameter at once
        processor.parameters().getParameter(plugin::PARAM_STEREO_WIDTH)->setValueNotifyingHost(0.25f);
        report.expect(std::fabs(width->getValue() - 0.25) < 0.011, "the width moved by the host is W moved");
    }

    auto* lap = find_child<juce::ToggleButton>(*editor, [](juce::ToggleButton& b)
                                               { return b.getButtonText() == plugin::PARAM_ON_LAP_NAME; });
    report.expect(lap != nullptr && lap->getToggleState(), "the switch 'On the lap', on by default");

    // ticket 16: the scales, in the menu on the right; one chosen, the roll shows its fields, named as it spells them
    auto* scales = find_child<juce::ComboBox>(*editor, [](juce::ComboBox& c) { return c.getText() == D_KURD_NAME; });
    report.expect(scales != nullptr && scales->getNumItems() == (int)SCALES.size(), "the scales offered, D Kurd chosen");
    if (scales != nullptr)
    {
        scales->setSelectedId(6, juce::sendNotificationSync); // D Mixolydian
        auto& seq = dynamic_cast<HandPanEditor&>(*editor).sequencer_view();
        seq.refresh();
        report.expect(processor.notes().size() == 9 && processor.note_names()[5] == "F\xe2\x99\xaf" "4",
                      "D Mixolydian chosen: nine fields, its F♯4 written with a sharp");
        scales->setSelectedId(1, juce::sendNotificationSync);
        seq.refresh();
        report.expect(processor.notes().size() == 9, "back to D Kurd");
    }

    auto* signature = find_child<juce::ComboBox>(*editor, [](juce::ComboBox& c) { return c.getText() == "4/4"; });
    report.expect(signature != nullptr, "the signature shows the pattern's: 4/4");
    if (signature != nullptr)
    {
        signature->setText("6/8", juce::sendNotificationSync);
        const Pattern& p = processor.pattern();
        report.expect(p.signature.numerator == 6 && p.signature.denominator == 8 && p.steps_per_bar() == 12,
                      "6/8 chosen: the pattern is in 6/8, twelve sixteenths a bar");
    }

    auto* play = find_child<TransportButton>(*editor, [](TransportButton& b) { return b.getName() == "Play"; });
    report.expect(play != nullptr, "the Play button is there");
    if (play != nullptr)
    {
        play->onClick(); // what a click runs (a click itself is delivered later, by the message loop)
        juce::AudioBuffer<float> buffer(2, 512);
        juce::MidiBuffer midi;
        processor.prepareToPlay(48000.0, 512);
        processor.processBlock(buffer, midi);
        processor.processBlock(buffer, midi);
        report.expect(processor.transport().shown_playing() && processor.transport().shown_beat() > 0.0,
                      "Play clicked: the plugin's clock runs");
    }
    // the roll: a left-hander's switch, the wheel through the bars
    auto* left_handed = find_child<juce::ToggleButton>(*editor, [](juce::ToggleButton& b)
                                                       { return b.getButtonText() == "Left-handed"; });
    report.expect(left_handed != nullptr && !left_handed->getToggleState(), "the roll's switch 'Left-handed', off");
    if (left_handed != nullptr)
    {
        left_handed->setToggleState(true, juce::dontSendNotification);
        left_handed->onClick();
        report.expect(processor.hands().handedness == Handedness::left_handed,
                      "switched on: the player leads with the left hand");
    }
    // ticket 11k-b: a bar a request, requests in a row taken at once (no waiting for the glide), the roll glides there
    {
        processor.transport().stop(); // the playhead followed would move the roll on its own
        juce::AudioBuffer<float> buffer(2, 512);
        juce::MidiBuffer midi;
        processor.processBlock(buffer, midi);
    }
    Pattern three_bars = processor.pattern();
    three_bars.bars = 3;
    processor.set_pattern(three_bars);
    auto& roll = dynamic_cast<HandPanEditor&>(*editor).sequencer_view();
    roll.refresh();
    const int per_bar = three_bars.steps_per_bar();
    roll.scroll_bars(1);
    report.expect(roll.target_step() == per_bar, "scrolled up a bar: the second bar");
    roll.scroll_bars(1);
    report.expect(roll.target_step() == 2 * per_bar, "a second swipe at once, mid-glide: the third bar, no wait");
    roll.scroll_bars(10);
    report.expect(roll.target_step() == 2 * per_bar, "never past the pattern's last bar");
    settle(roll);
    report.expect(roll.bottom_step() == 2 * per_bar, "the roll glides to it and stops on the bar's line");
    roll.scroll_bars(-1);
    report.expect(roll.target_step() == per_bar, "down a bar: the second bar");
    roll.scroll_bars(-5);
    report.expect(roll.target_step() == 0.0, "never under the first bar");

    // ticket 14: a touchpad's swipe as Windows sends it, dozens of small events all called notches (isSmooth false),
    // on a four-bar pattern: one bar, not the last one
    Pattern four_bars = processor.pattern();
    four_bars.bars = 4;
    processor.set_pattern(four_bars);
    roll.refresh();
    const auto swipe = [&](float delta)
    {
        juce::MouseWheelDetails wheel{};
        wheel.isSmooth = false;
        for (int i = 0; i < 40; ++i)
        {
            wheel.deltaY = delta;
            roll.mouseWheelMove(mouse(roll, roll.field_point(0, 0), roll.field_point(0, 0), LEFT, false), wheel);
            juce::Thread::sleep(5);
        }
    };
    swipe(0.03f);
    report.expect(roll.target_step() == per_bar, "a touchpad's swipe called notches (Windows): one bar, not the last");
    juce::Thread::sleep(200);
    swipe(0.03f);
    report.expect(roll.target_step() == 2 * per_bar, "another swipe after a pause: the next bar");
    juce::Thread::sleep(200);
    swipe(-0.03f);
    report.expect(roll.target_step() == per_bar, "a swipe down: a bar down");

    // a hit glows when its step plays, then fades
    Pattern lit;
    PatternHit first;
    first.field = 0;
    lit.hits = {first};
    processor.set_pattern(lit);
    processor.transport().stop();
    processor.transport().play();
    juce::AudioBuffer<float> block(2, 512);
    juce::MidiBuffer none;
    processor.processBlock(block, none);
    roll.refresh();
    report.expect(roll.glow(0) == 1.0f, "the hit of the step playing lights up");
    juce::Thread::sleep(300);
    roll.refresh();
    report.expect(roll.glow(0) > 0.0f && roll.glow(0) < 1.0f, "then fades, as the note does");
    check_drawing(report, processor, roll);
    check_patterns(report, processor, dynamic_cast<HandPanEditor&>(*editor));
    check_arranger(report, processor, dynamic_cast<HandPanEditor&>(*editor));
    editor.reset();
    check_standalone_space(report);
    return report.finish();
}
