// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR "Choose how it looks" start menu, shown on first launch instead of
 * Inkscape's own StartScreen, and again from Help › TMR Appearance….
 *
 * Three looks, stored in the preferences:
 *   /tutorial/look             "light" | "dark" | "classic"
 *   /tutorial/look_remembered  bool, true = don't ask again on launch
 *
 * Light and Dark switch the GTK theme to TMR-Light / TMR-Dark
 * (share/themes/TMR-*). Classic puts back the stock theme.
 * Layout and colours follow pen.dev/tmr-inkscape-trainer.pen
 * ("00 Start Menu — Choose a look").
 *
 * Upstream code calls only two things here:
 *   InkscapeApplication::on_activate()   -> TmrStartMenu::show_on_launch()
 *   InkscapeApplication constructor      -> add_actions_tmr_look(app)
 */
#ifndef SEEN_TMR_START_MENU_H
#define SEEN_TMR_START_MENU_H

#include <array>
#include <string>

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/checkbutton.h>
#include <gtkmm/dialog.h>
#include <gtkmm/label.h>
#include <gtkmm/radiobutton.h>

class InkscapeApplication;

namespace Inkscape::UI::Dialog {

class TmrStartMenu final : public Gtk::Dialog
{
public:
    TmrStartMenu();
    ~TmrStartMenu() override;

    /// Called once at launch. Shows the menu unless the learner ticked "Remember my choice".
    static void show_on_launch();
    /// Show the menu now (from the Help menu). Applies the look straight away on Continue.
    static void choose(Gtk::Window *parent);

    /// Store and apply a look ("light", "dark" or "classic") to the running app.
    static void apply_look(std::string const &look);
    /// The stored look, "light" if none yet.
    static std::string current_look();

    std::string selected_look() const;
    bool remember() const { return _remember.get_active(); }

private:
    void select(int index);
    void move(int delta);
    void update_continue();
    int selected_index() const;

    Gtk::Box _root{Gtk::ORIENTATION_VERTICAL};
    Gtk::Box _top_bar{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Label _badge;
    Gtk::Label _app_name;
    Gtk::Label _credit;
    Gtk::Label _eyebrow;
    Gtk::Label _title;
    Gtk::Label _subtitle;
    Gtk::Box _options{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::RadioButton::Group _group;
    std::array<Gtk::RadioButton *, 3> _cards{};
    Gtk::Box _bottom{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::CheckButton _remember;
    Gtk::Label _later;
    Gtk::Label _keys;
    Gtk::Button _continue;
    Gtk::Label _continue_label;
};

} // namespace Inkscape::UI::Dialog

/// Registers app.tmr-choose-look (Help › TMR Appearance…).
void add_actions_tmr_look(InkscapeApplication *app);

#endif // SEEN_TMR_START_MENU_H
