// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Ticket 18, a new version told inside the plugin (as GRM Guitar does): the versions compared whatever their form,
// GitHub's answer read, and the dialog: the GRM's equations on its left, a link, a checkbox, a button that closes it
// once, Escape too, and the editor showing it over everything.
#include "../plugin/HandPanEditor.h"
#include "../plugin/services/UpdateChecker.h"
#include "../plugin/widgets/Modal.h"
#include "support/test_report.hpp"

int main()
{
    juce::ScopedJuceInitialiser_GUI juce_init;
    grmh::test::TestReport report("update");

    report.expect(UpdateChecker::is_newer("v0.3.0", "0.2.0") && UpdateChecker::is_newer("0.2.1", "0.2") &&
                      UpdateChecker::is_newer("v1.0", "0.9.9"),
                  "a later version is newer, whatever its form (v0.3.0, 0.2.1 against 0.2)");
    report.expect(!UpdateChecker::is_newer("v0.2.0", "0.2.0") && !UpdateChecker::is_newer("0.1.9", "0.2.0") &&
                      !UpdateChecker::is_newer("0.2", "0.2.0"),
                  "the same version, or an older one, is not");
    report.expect(UpdateChecker::is_newer("0.3.0-beta", "0.2.0") && !UpdateChecker::is_newer("0.2.0-beta", "0.2.0"),
                  "a pre-release counts by its numbers");
    report.expect(!UpdateChecker::current_version().empty(), "the plugin knows its own version");

    const auto release = UpdateChecker::parse(R"({"tag_name": "v0.3.0", "name": "GRM Hand Pan 0.3.0"})");
    report.expect(release.has_value() && release->version == "v0.3.0" &&
                      release->url.find("grm-hand-pan/releases") != std::string::npos,
                  "GitHub's answer read: its tag, the release page");
    report.expect(!UpdateChecker::parse("{}").has_value() && !UpdateChecker::parse("not json").has_value(),
                  "an answer without a tag (no release, an error page): nothing");

    juce::Component window;
    window.setSize(1280, 780);
    Modal dialog("A new GRM Hand Pan is out");
    dialog.set_message("GRM Hand Pan v0.3.0 is available.");
    dialog.add_link("Get GRM Hand Pan v0.3.0", juce::URL("https://github.com/innermost47/grm-hand-pan/releases"));
    auto& again = dialog.add_checkbox("Don't ask me again for this version");
    int closed = 0;
    dialog.add_button("Close");
    dialog.on_dismiss = [&] { ++closed; };
    dialog.show(window);
    report.expect(dialog.isVisible() && dialog.getBounds() == window.getLocalBounds() && dialog.equations().has_equations(),
                  "the dialog covers the window, the GRM's equations on its left");
    again.setToggleState(true, juce::dontSendNotification);
    dialog.button(0).onClick();
    dialog.button(0).onClick();
    report.expect(closed == 1 && dialog.dismissed() && !dialog.isVisible(), "a button closes it, once");

    Modal escaped("Escape");
    escaped.show(window);
    escaped.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
    report.expect(escaped.dismissed(), "Escape closes it too");

    // the editor shows a release found over everything
    HandPanProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
    auto& hand_pan = dynamic_cast<HandPanEditor&>(*editor);
    hand_pan.show_update({"v9.9.9", "https://github.com/innermost47/grm-hand-pan/releases/latest"});
    report.expect(hand_pan.dialog() != nullptr && hand_pan.dialog()->isVisible() &&
                      hand_pan.dialog()->getBounds() == hand_pan.getLocalBounds(),
                  "the editor shows a new release over the whole window");
    editor.reset();
    return report.finish();
}
