// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: Laser pre-flight (dialog "LaserPreflight").
 * Runs tutorial/preflight checks on the open drawing for the chosen machine
 * (/tutorial/machine), shows Pass / Needs fixing / Staff check rows with
 * "Fix it for me" where a safe fix exists, and a staff sign-off that unlocks
 * a signed "Save a Copy" once nothing amber is left.
 * Layout follows pen.dev/tmr-inkscape-trainer.pen ("06 Laser Pre-flight"),
 * without the preview column so it fits a docked panel.
 */
#ifndef SEEN_LASER_PREFLIGHT_H
#define SEEN_LASER_PREFLIGHT_H

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/entry.h>
#include <gtkmm/label.h>
#include <gtkmm/scrolledwindow.h>
#include <sigc++/connection.h>

#include "preferences.h"
#include "tutorial/preflight.h"
#include "ui/dialog/dialog-base.h"

namespace Inkscape::UI::Dialog {

class LaserPreflight final : public DialogBase
{
public:
    LaserPreflight();
    ~LaserPreflight() override;

private:
    void documentReplaced() override;
    void queue_run(int delay_ms);
    void run_checks();
    void fill_rows();
    void update_gate();
    void on_fix(Tutorial::Preflight::Row const &row);
    void on_sign_off();
    bool write_log(std::string const &staff);

    Gtk::ScrolledWindow _scroll;
    Gtk::Box _body{Gtk::ORIENTATION_VERTICAL};
    Gtk::Label _eyebrow;
    Gtk::Label _title;
    Gtk::Box _file_row{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Label _file;
    Gtk::Button _recheck;
    Gtk::Box _counts{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Label _status;
    Gtk::Box _rows{Gtk::ORIENTATION_VERTICAL};

    Gtk::Box _signoff{Gtk::ORIENTATION_VERTICAL};
    Gtk::Box _signoff_head{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Label _signoff_title;
    Gtk::Label _gate;
    Gtk::Entry _staff;
    Gtk::Entry _pin;
    Gtk::Label _pin_note;
    Gtk::Button _export_btn;
    Gtk::Label _result;

    Tutorial::Preflight::Report _report;
    sigc::connection _doc_modified;
    sigc::connection _timer;
    Inkscape::PrefObserver _machine_obs;
};

} // namespace Inkscape::UI::Dialog

#endif // SEEN_LASER_PREFLIGHT_H
