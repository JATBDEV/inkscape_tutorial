// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: Curriculum map (dialog "TutorialMap").
 * Modules as cards in tracks (Foundations -> Laser / Vinyl and print /
 * Illustration -> Type -> Advanced), each with a state shown as icon + word.
 * Pathway chips fade the modules outside the pathway (they stay clickable).
 * The detail area lists the selected module's lessons and the tools each
 * unlocks, with one primary action that starts the lesson.
 * Layout follows pen.dev/tmr-inkscape-trainer.pen ("04 Curriculum Map"),
 * with the detail panel under the map so it fits a docked panel.
 */
#ifndef SEEN_TUTORIAL_MAP_H
#define SEEN_TUTORIAL_MAP_H

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/label.h>
#include <gtkmm/paned.h>
#include <gtkmm/scrolledwindow.h>
#include <sigc++/connection.h>

#include "preferences.h"
#include "ui/dialog/dialog-base.h"

namespace Inkscape::UI::Dialog {

class TutorialMap final : public DialogBase
{
public:
    TutorialMap();
    ~TutorialMap() override;

private:
    void queue_rebuild();
    void rebuild();
    void fill_chips();
    void fill_map();
    void fill_detail();
    void pick_default_module();
    void on_primary();

    Gtk::Box _top{Gtk::ORIENTATION_VERTICAL};
    Gtk::Label _title;
    Gtk::Label _sub;
    Gtk::Box _chips{Gtk::ORIENTATION_HORIZONTAL};

    Gtk::Paned _paned{Gtk::ORIENTATION_VERTICAL};
    Gtk::ScrolledWindow _map_scroll;
    Gtk::Box _map{Gtk::ORIENTATION_VERTICAL};
    Gtk::ScrolledWindow _detail_scroll;
    Gtk::Box _detail{Gtk::ORIENTATION_VERTICAL};

    Gtk::Box _footer{Gtk::ORIENTATION_VERTICAL};
    Gtk::Button _primary;

    std::string _filter;   // pathway id shown, "" = no filter
    std::string _selected; // module id
    std::string _target_lesson;
    bool _rebuild_queued = false;
    sigc::connection _changed;
    sigc::connection _idle;
    Inkscape::PrefObserver _pathway_obs;
};

} // namespace Inkscape::UI::Dialog

#endif // SEEN_TUTORIAL_MAP_H
