// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: branded strip at the top of the window. See title-strip.h.
 */

#include "tutorial/title-strip.h"

#include <gtkmm/entry.h>

#include <gtkmm/dialog.h>

#include <sstream>

#include "tutorial/tmr-ui.h"
#include "tutorial/tutorial-manager.h"
#include "ui/pack.h"

namespace Inkscape::Tutorial {

namespace {

constexpr char const *PREF_LOOK = "/tutorial/look";
constexpr char const *PREF_PATHWAY = "/tutorial/pathway";
constexpr char const *PREF_LEARNER = "/tutorial/learner_name";

std::string initials(std::string const &name)
{
    std::istringstream in(name);
    std::string word, out;
    while (in >> word && out.size() < 2) {
        out += g_ascii_toupper(word[0]);
    }
    return out;
}

} // namespace

TitleStrip::TitleStrip()
    : Gtk::Box(Gtk::ORIENTATION_HORIZONTAL)
{
    UiKit::ensure_css();
    set_name("TmrTitleStrip");
    UiKit::add_class(*this, "tmr-strip");
    set_spacing(8);

    _badge.set_text("TMR");
    UiKit::add_class(_badge, "tmr-strip-badge");
    _badge.set_valign(Gtk::ALIGN_CENTER);
    _name.set_text("Inkscape Trainer");
    UiKit::add_class(_name, "tmr-strip-name");
    _name.set_valign(Gtk::ALIGN_CENTER);
    UI::pack_start(*this, _badge, false, false);
    UI::pack_start(*this, _name, false, false);

    // Right-hand side, packed from the end: avatar, toggle, pathway chip.
    UiKit::add_class(_avatar, "tmr-avatar");
    _avatar.set_valign(Gtk::ALIGN_CENTER);
    _avatar.set_relief(Gtk::RELIEF_NONE);
    _avatar.set_focus_on_click(false);
    _avatar.signal_clicked().connect([this] { ask_name(); });
    UI::pack_end(*this, _avatar, false, false);

    _toggle_label.set_text("Tutorial mode");
    UiKit::add_class(_toggle_label, "tmr-strip-label");
    _toggle.set_valign(Gtk::ALIGN_CENTER);
    _toggle.set_tooltip_text("On: tools unlock lesson by lesson. Off: every Inkscape tool is free to use.");
    _toggle.property_active().signal_changed().connect([this] {
        if (_updating) return;
        if (_toggle.get_active() != Manager::get().enabled()) {
            Manager::get().set_enabled(_toggle.get_active());
        }
    });
    _toggle_box.set_spacing(8);
    _toggle_box.set_margin_start(12);
    _toggle_box.set_margin_end(12);
    UI::pack_start(_toggle_box, _toggle_label, false, false);
    UI::pack_start(_toggle_box, _toggle, false, false);
    UI::pack_end(*this, _toggle_box, false, false);

    UiKit::add_class(_chip, "tmr-strip-chip");
    _chip.set_spacing(6);
    _chip.set_valign(Gtk::ALIGN_CENTER);
    _chip_icon.set_text("⤳");
    UiKit::add_class(_chip_icon, "tmr-strip-chip-icon");
    UiKit::add_class(_chip_text, "tmr-strip-chip-text");
    _chip.set_tooltip_text("Your learning pathway");
    UI::pack_start(_chip, _chip_icon, false, false);
    UI::pack_start(_chip, _chip_text, false, false);
    UI::pack_end(*this, _chip, true, false); // expand so the right-hand group sits at the right edge

    auto prefs = Preferences::get();
    _look_observer = prefs->createObserver(PREF_LOOK, [this] { refresh(); });
    _pathway_observer = prefs->createObserver(PREF_PATHWAY, [this] { refresh(); });
    _learner_observer = prefs->createObserver(PREF_LEARNER, [this] { refresh(); });
    _changed = Manager::get().signal_changed().connect([this] { refresh(); });

    show_all_children();
    set_no_show_all(true); // the desktop widget's show_all() must not override refresh()
    refresh();
}

TitleStrip::~TitleStrip()
{
    _changed.disconnect();
}

void TitleStrip::refresh()
{
    auto prefs = Preferences::get();
    bool on = Manager::get().enabled();

    _updating = true;
    _toggle.set_active(on);
    _updating = false;

    auto pathway = prefs->getString(PREF_PATHWAY);
    _chip_text.set_text(pathway.empty() ? "Laser induction" : pathway);

    auto learner = prefs->getString(PREF_LEARNER).raw();
    auto letters = initials(learner);
    // No name yet: say so plainly (a lone "?" looked like a help button).
    _avatar.set_label(letters.empty() ? "Add your name" : letters);
    UiKit::set_class(_avatar, "tmr-avatar-empty", letters.empty());
    _avatar.set_tooltip_text(learner.empty() ? "Click to add your name" : learner + " (click to change)");

    // Always shown: it holds the Tutorial mode switch, so hiding it when the mode is
    // off left no obvious way to turn it back on.
    set_visible(true);
}

void TitleStrip::ask_name()
{
    auto top = dynamic_cast<Gtk::Window *>(get_toplevel());
    Gtk::Dialog dialog("Your name", true);
    if (top) dialog.set_transient_for(*top);
    dialog.add_button("Cancel", Gtk::RESPONSE_CANCEL);
    dialog.add_button("Save", Gtk::RESPONSE_OK);
    dialog.set_default_response(Gtk::RESPONSE_OK);
    Gtk::Label prompt("Your name is shown in the top bar and on the laser sign-off.");
    prompt.set_line_wrap(true);
    prompt.set_xalign(0.0);
    Gtk::Entry entry;
    entry.set_text(Preferences::get()->getString(PREF_LEARNER));
    entry.set_activates_default(true);
    auto area = dialog.get_content_area();
    area->set_spacing(8);
    area->set_border_width(12);
    UI::pack_start(*area, prompt, false, false);
    UI::pack_start(*area, entry, false, false);
    dialog.show_all_children();
    if (dialog.run() == Gtk::RESPONSE_OK) {
        Preferences::get()->setString(PREF_LEARNER, entry.get_text()); // the observer refreshes us
    }
}

} // namespace Inkscape::Tutorial
