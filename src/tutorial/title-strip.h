// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: a thin branded strip across the top of the window.
 *
 * Windows keeps its native title bar, so the design's title bar (frame
 * "01 Tutorial Mode", node "Title Bar") becomes a strip above the tool controls:
 * TMR badge, "Inkscape Trainer", pathway chip (/tutorial/pathway), a
 * "Tutorial mode" switch bound to Manager::enabled(), and the learner's initials
 * (/tutorial/learner_name, a placeholder until TMR sign-in exists).
 *
 * Hidden when tutorial mode is off and /tutorial/look is "classic".
 *
 * Upstream hook (ui/widget/desktop-widget.cpp), one line:
 *   pack_end(*this, *Gtk::make_managed<Tutorial::TitleStrip>(), false, true);
 */
#ifndef SEEN_TUTORIAL_TITLE_STRIP_H
#define SEEN_TUTORIAL_TITLE_STRIP_H

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/label.h>
#include <gtkmm/switch.h>
#include <sigc++/connection.h>

#include "preferences.h"

namespace Inkscape::Tutorial {

class TitleStrip final : public Gtk::Box
{
public:
    TitleStrip();
    ~TitleStrip() final;

private:
    void refresh();
    void ask_name();

    Gtk::Label _badge;
    Gtk::Label _name;
    Gtk::Box _chip{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Label _chip_icon;
    Gtk::Label _chip_text;
    Gtk::Box _toggle_box{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Label _toggle_label;
    Gtk::Switch _toggle;
    Gtk::Button _avatar; // initials; click to set your name

    bool _updating = false;
    sigc::connection _changed;
    PrefObserver _look_observer;
    PrefObserver _pathway_observer;
    PrefObserver _learner_observer;
};

} // namespace Inkscape::Tutorial

#endif // SEEN_TUTORIAL_TITLE_STRIP_H
