// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: Welcome screen (dialog "TutorialWelcome").
 * Continue card (hidden for first-time learners), pathway picker and machine
 * picker. Choices are saved in /tutorial/pathway and /tutorial/machine.
 * Layout follows pen.dev/tmr-inkscape-trainer.pen ("05 Welcome"), stacked into
 * one column so it fits a docked panel.
 */
#ifndef SEEN_TUTORIAL_WELCOME_H
#define SEEN_TUTORIAL_WELCOME_H

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/label.h>
#include <gtkmm/scrolledwindow.h>
#include <sigc++/connection.h>

#include "preferences.h"
#include "ui/dialog/dialog-base.h"

namespace Inkscape::UI::Dialog {

class TutorialWelcome final : public DialogBase
{
public:
    TutorialWelcome();
    ~TutorialWelcome() override;

private:
    void queue_rebuild();
    void rebuild();
    void fill_continue();
    void fill_pathways();
    void fill_machines();
    void update_footer();
    void on_continue();
    void on_start();
    void open_dialog(char const *name);

    Gtk::ScrolledWindow _scroll;
    Gtk::Box _body{Gtk::ORIENTATION_VERTICAL};
    Gtk::Label _eyebrow;
    Gtk::Label _title;
    Gtk::Label _intro;
    Gtk::Box _continue{Gtk::ORIENTATION_VERTICAL};
    Gtk::Box _links{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Button _map_link;
    Gtk::Box _pathway_head{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Box _pathways{Gtk::ORIENTATION_VERTICAL};
    Gtk::Box _machine_head{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Box _machines{Gtk::ORIENTATION_VERTICAL};
    Gtk::Label _machine_note;

    Gtk::Box _footer{Gtk::ORIENTATION_VERTICAL};
    Gtk::Label _summary;
    Gtk::Button _start_btn;

    std::string _pathway; // selection on screen (saved on change)
    std::string _machine;
    bool _rebuild_queued = false;
    sigc::connection _changed;
    sigc::connection _idle;
    Inkscape::PrefObserver _pathway_obs;
    Inkscape::PrefObserver _machine_obs;
};

} // namespace Inkscape::UI::Dialog

#endif // SEEN_TUTORIAL_WELCOME_H
