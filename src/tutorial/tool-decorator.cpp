// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: lock states on the left tool bar. See tool-decorator.h.
 */

#include "tutorial/tool-decorator.h"

#include <cmath>
#include <cstring>

#include <gdkmm/general.h>
#include <gtkmm/box.h>
#include <gtkmm/icontheme.h>
#include <gtkmm/image.h>
#include <gtkmm/label.h>
#include <gtkmm/radiobutton.h>
#include <gtkmm/tooltip.h>
#include <pangomm/fontdescription.h>
#include <pangomm/layout.h>

#include "preferences.h"
#include "tutorial/tmr-ui.h"
#include "tutorial/tutorial-manager.h"
#include "ui/pack.h"
#include "ui/util.h"
#include "widgets/spw-utilities.h" // sp_get_action_target

namespace Inkscape::Tutorial {

namespace {

bool is_tool_button(Gtk::Widget &w)
{
    if (!dynamic_cast<Gtk::Button *>(&w) || !GTK_IS_ACTIONABLE(w.gobj())) return false;
    auto name = gtk_actionable_get_action_name(GTK_ACTIONABLE(w.gobj()));
    return name && std::strcmp(name, "win.tool-switch") == 0;
}

} // namespace

std::string ToolDecorator::seen_pref(std::string const &friendly)
{
    return "/tutorial/seen/" + friendly;
}

void ToolDecorator::attach(Gtk::Widget &toolbar)
{
    auto deco = new ToolDecorator(toolbar);
    // Freed with the tool bar.
    g_object_set_data_full(G_OBJECT(toolbar.gobj()), "tmr-tool-decorator", deco,
                           [](gpointer p) { delete static_cast<ToolDecorator *>(p); });
}

Gtk::Widget *ToolDecorator::find_button(Gtk::Widget &top, Glib::ustring const &inkscape_tool)
{
    return UI::for_each_descendant(top, [&](Gtk::Widget &w) {
        if (is_tool_button(w) && w.get_mapped() && sp_get_action_target(&w) == inkscape_tool) {
            return UI::ForEachResult::_break;
        }
        return UI::ForEachResult::_continue;
    });
}

ToolDecorator::ToolDecorator(Gtk::Widget &toolbar)
{
    UiKit::ensure_css();

    UI::for_each_descendant(toolbar, [this](Gtk::Widget &w) {
        if (is_tool_button(w)) {
            if (auto radio = dynamic_cast<Gtk::RadioButton *>(&w)) {
                Button b;
                b.radio = radio;
                b.icon = dynamic_cast<Gtk::Image *>(radio->get_child());
                b.target = sp_get_action_target(radio);
                _buttons.push_back(b);
            }
        }
        return UI::ForEachResult::_continue;
    });

    // _buttons is complete: references into it stay valid from here on.
    for (auto &b : _buttons) {
        auto *bp = &b;
        // Runs after the button and its icon are drawn, so badges sit on top.
        _connections.push_back(b.radio->signal_draw().connect(
            [this, bp](Cairo::RefPtr<Cairo::Context> const &cr) { return on_draw_after(cr, *bp); }, true));
        b.radio->set_has_tooltip(true);
        _connections.push_back(b.radio->signal_query_tooltip().connect(
            [this, bp](int x, int y, bool kbd, Glib::RefPtr<Gtk::Tooltip> const &tip) {
                return on_query_tooltip(x, y, kbd, tip, *bp);
            },
            false));
        _connections.push_back(b.radio->signal_toggled().connect([this, bp] { on_toggled(*bp); }));
        // Locked tools keep their focus ring and keyboard tooltip: never set_sensitive(false).
    }
    _connections.push_back(Manager::get().signal_changed().connect([this] { refresh(); }));
    refresh();
}

ToolDecorator::~ToolDecorator()
{
    for (auto &c : _connections) {
        c.disconnect();
    }
}

void ToolDecorator::refresh()
{
    auto &m = Manager::get();
    auto prefs = Preferences::get();
    bool on = m.enabled();
    m.apply_command_locks(); // a new window has its own win.* actions
    for (auto &b : _buttons) {
        auto info = m.tool_for_target("tool", b.target.raw());
        // Select is the fallback tool and is never locked (same rule as Manager::check_tool).
        b.locked = on && b.target != "Select" && !(info && m.unlocked(info->name));
        b.fresh = on && !b.locked && info && !info->always && !prefs->getBool(seen_pref(info->name), false);
        if (b.icon) {
            b.icon->set_opacity(b.locked ? 0.45 : 1.0);
        }
        UiKit::set_class(*b.radio, "tmr-tool-new", b.fresh);
        b.radio->queue_draw();
    }
}

void ToolDecorator::on_toggled(Button &b)
{
    if (!b.radio->get_active() || !b.fresh) return;
    if (auto info = Manager::get().tool_for_target("tool", b.target.raw())) {
        Preferences::get()->setBool(seen_pref(info->name), true); // first use: drop the NEW tag
        refresh();
    }
}

void ToolDecorator::draw_padlock(Cairo::RefPtr<Cairo::Context> const &cr, double cx, double cy)
{
    using namespace UiKit;
    cr->save();
    cr->arc(cx, cy, 7, 0, 2 * M_PI);
    set_rgb(cr, WHITE);
    cr->fill_preserve();
    set_rgb(cr, 0xE3E3E1);
    cr->set_line_width(1);
    cr->stroke();

    if (!_lock_icon) {
        try {
            _lock_icon = Gtk::IconTheme::get_default()->load_icon("object-locked", 9, Gtk::ICON_LOOKUP_FORCE_SIZE);
        } catch (Glib::Error const &) {
            // fall back to the drawn padlock below
        }
    }
    if (_lock_icon) {
        Gdk::Cairo::set_source_pixbuf(cr, _lock_icon, cx - _lock_icon->get_width() / 2.0,
                                      cy - _lock_icon->get_height() / 2.0);
        cr->paint();
    } else {
        set_rgb(cr, 0x5E5E5E);
        cr->rectangle(cx - 3, cy - 1, 6, 4.5);
        cr->fill();
        cr->set_line_width(1.2);
        cr->arc(cx, cy - 1, 2, M_PI, 2 * M_PI);
        cr->stroke();
    }
    cr->restore();
}

bool ToolDecorator::on_draw_after(Cairo::RefPtr<Cairo::Context> const &cr, Button const &b)
{
    if (!b.locked && !b.fresh) return false;
    double w = b.radio->get_allocated_width();
    double h = b.radio->get_allocated_height();
    if (b.locked) {
        // 14 px badge on the icon's lower right corner.
        draw_padlock(cr, w - 8, h - 8);
    }
    if (b.fresh) {
        using namespace UiKit;
        cr->save();
        double tw = 24, th = 11;
        rounded_rect(cr, w - tw - 1, 1, tw, th, 5.5);
        set_rgb(cr, COBALT);
        cr->fill();
        auto layout = b.radio->create_pango_layout("NEW");
        layout->set_font_description(Pango::FontDescription("Sans Bold 6"));
        int lw = 0, lh = 0;
        layout->get_pixel_size(lw, lh);
        set_rgb(cr, WHITE);
        cr->move_to(w - 1 - tw + (tw - lw) / 2.0, 1 + (th - lh) / 2.0);
        layout->show_in_cairo_context(cr);
        cr->restore();
    }
    return false;
}

bool ToolDecorator::on_query_tooltip(int, int, bool, Glib::RefPtr<Gtk::Tooltip> const &tooltip, Button const &b)
{
    if (!b.locked) {
        return false; // normal tooltip
    }
    auto &m = Manager::get();
    auto info = m.tool_for_target("tool", b.target.raw());
    auto lesson = info ? m.unlocking_lesson(info->name) : nullptr;

    std::string body, meta;
    if (lesson) {
        auto num = UiKit::lesson_number(lesson->id);
        body = "Unlocks in " + (num.empty() ? std::string("the lesson") : num) + ": " + lesson->title;
        int away = m.lessons_until(*lesson);
        meta = away <= 1 ? "It's in your next lesson" : "You're " + std::to_string(away) + " lessons away";
    } else {
        body = "Not part of this course yet.";
        meta = "Untick \"Lock tools\" in the Tutorial panel to use it anyway.";
    }

    auto box = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_VERTICAL, 4);
    UiKit::add_class(*box, "tmr-tip");
    auto heading = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_HORIZONTAL, 6);
    auto lock = Gtk::make_managed<Gtk::Image>();
    lock->set_from_icon_name("object-locked", Gtk::ICON_SIZE_MENU);
    lock->set_pixel_size(12);
    UiKit::add_class(*lock, "tmr-tip-lock");
    auto title = Gtk::make_managed<Gtk::Label>(UiKit::tool_title(b.target));
    title->set_xalign(0.0);
    UiKit::add_class(*title, "tmr-tip-title");
    UI::pack_start(*heading, *lock, false, false);
    UI::pack_start(*heading, *title, true, true);
    auto body_label = Gtk::make_managed<Gtk::Label>(body);
    body_label->set_xalign(0.0);
    body_label->set_line_wrap(true);
    body_label->set_max_width_chars(32);
    UiKit::add_class(*body_label, "tmr-tip-body");
    auto meta_label = Gtk::make_managed<Gtk::Label>(meta);
    meta_label->set_xalign(0.0);
    meta_label->set_line_wrap(true);
    meta_label->set_max_width_chars(36);
    UiKit::add_class(*meta_label, "tmr-tip-meta");
    UI::pack_start(*box, *heading, false, false);
    UI::pack_start(*box, *body_label, false, false);
    UI::pack_start(*box, *meta_label, false, false);
    box->show_all();
    tooltip->set_custom(*box);
    return true;
}

} // namespace Inkscape::Tutorial
