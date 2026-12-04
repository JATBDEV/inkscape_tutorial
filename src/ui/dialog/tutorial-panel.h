// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial panel: lesson list, current step, hints, demos and progress.
 * The logic lives in tutorial/tutorial-manager; this file is only the UI.
 * Layout and colours follow pen.dev/tmr-inkscape-trainer.pen ("Lesson Panel").
 */
#ifndef SEEN_TUTORIAL_PANEL_H
#define SEEN_TUTORIAL_PANEL_H

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/checkbutton.h>
#include <gtkmm/label.h>
#include <gtkmm/scrolledwindow.h>
#include <gtkmm/stack.h>
#include <sigc++/connection.h>

#include "ui/dialog/dialog-base.h"

namespace Inkscape::UI::Dialog {

class TutorialPanel final : public DialogBase
{
public:
    TutorialPanel();
    ~TutorialPanel() override;

private:
    SPDesktop *work_desktop() const;
    void rebuild();
    void show_list();
    void show_lesson();
    void fill_step_list();
    void update_hint_card();
    void set_status(bool done, Glib::ustring const &text);
    bool on_tick();
    void on_hint();
    void on_demo();
    void on_next();

    // Header (ink)
    Gtk::Box _header{Gtk::ORIENTATION_VERTICAL};
    Gtk::Box _eyebrow_row{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Label _eyebrow;
    Gtk::Button _map_btn;
    Gtk::Label _title;
    Gtk::Box _progress{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Box _meta_row{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Label _step_count;
    Gtk::Label _time_left;

    Gtk::Stack _stack;

    // Lesson list page
    Gtk::ScrolledWindow _list_scroll;
    Gtk::Box _list{Gtk::ORIENTATION_VERTICAL};

    // Lesson page
    Gtk::ScrolledWindow _lesson_scroll;
    Gtk::Box _body{Gtk::ORIENTATION_VERTICAL};
    Gtk::Label _intro;
    Gtk::Box _step_row{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Label _step_num;
    Gtk::Box _step_texts{Gtk::ORIENTATION_VERTICAL};
    Gtk::Label _step_title;
    Gtk::Label _step_body;
    Gtk::Box _actions{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Button _demo_btn;
    Gtk::Button _hint_btn;
    Gtk::Button _continue_btn; // read-only or unchecked steps only
    Gtk::Button _drawing_btn;  // this window lacks the lesson drawing: open it / go to it
    Gtk::Box _hint_card{Gtk::ORIENTATION_VERTICAL};
    Gtk::Label _hint_title;
    Gtk::Label _hint_text;
    Gtk::Button _more_hint_btn;
    Gtk::Box _recap_card{Gtk::ORIENTATION_VERTICAL};
    Gtk::Label _recap_title;
    Gtk::Label _recap_text;
    Gtk::Label _unlocked;
    Gtk::Label _steps_heading;
    Gtk::Box _steps{Gtk::ORIENTATION_VERTICAL};       // steps before the current one
    Gtk::Box _steps_after{Gtk::ORIENTATION_VERTICAL}; // steps after it

    // Footer
    Gtk::Box _footer{Gtk::ORIENTATION_VERTICAL};
    Gtk::Box _status_row{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Label _status_icon;
    Gtk::Label _status;
    Gtk::Box _nav{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Button _back_btn;
    Gtk::Button _next_btn;
    Gtk::Box _settings{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::CheckButton _lock_toggle;
    Gtk::Button _reset_btn;

    int _hints_shown = 0;
    bool _step_ok = false; // sticky: once detected, the step stays done
    std::string _shown_lesson;
    int _shown_step = -1;
    sigc::connection _tick;
    sigc::connection _resume_idle; // brings a half-done lesson's drawing back into this window
    sigc::connection _auto_next; // moves on shortly after a step passes
    sigc::connection _changed;
};

} // namespace Inkscape::UI::Dialog

#endif // SEEN_TUTORIAL_PANEL_H
