// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: lock states on the left tool bar.
 *
 * Locked tool: icon at 45 % plus a 14 px padlock badge, and an ink tooltip
 * ("Pen tool / Unlocks in Lesson 2.3: Drawing curves / You're 4 lessons away").
 * Newly unlocked tool: yellow tint, ring and a NEW tag until it is first used
 * (remembered in /tutorial/seen/<tool>).
 *
 * Upstream hook (ui/toolbar/tool-toolbar.cpp), one line:
 *   Tutorial::ToolDecorator::attach(*tool_toolbar);
 * The buttons are not re-parented (the tool bar's show/hide code relies on the
 * button's parent being its FlowBoxChild); badges are painted after the button.
 */
#ifndef SEEN_TUTORIAL_TOOL_DECORATOR_H
#define SEEN_TUTORIAL_TOOL_DECORATOR_H

#include <string>
#include <vector>

#include <cairomm/context.h>
#include <gdkmm/pixbuf.h>
#include <glibmm/refptr.h>
#include <glibmm/ustring.h>
#include <sigc++/connection.h>

namespace Gtk {
class Image;
class RadioButton;
class Tooltip;
class Widget;
} // namespace Gtk

namespace Inkscape::Tutorial {

class ToolDecorator
{
public:
    /// Decorate every win.tool-switch button below @a toolbar. The decorator lives as long as @a toolbar.
    static void attach(Gtk::Widget &toolbar);

    /// Tool bar button for an Inkscape tool name ("Rect"), in any window below @a top, or nullptr.
    static Gtk::Widget *find_button(Gtk::Widget &top, Glib::ustring const &inkscape_tool);

    /// Pref key that remembers a tool has been used since it unlocked.
    static std::string seen_pref(std::string const &friendly);

    ~ToolDecorator();

private:
    struct Button
    {
        Gtk::RadioButton *radio = nullptr;
        Gtk::Image *icon = nullptr;
        Glib::ustring target; // Inkscape tool name
        bool locked = false;
        bool fresh = false; // unlocked but not used yet: NEW
    };

    explicit ToolDecorator(Gtk::Widget &toolbar);
    void refresh();
    void on_toggled(Button &b);
    bool on_draw_after(Cairo::RefPtr<Cairo::Context> const &cr, Button const &b);
    bool on_query_tooltip(int x, int y, bool keyboard, Glib::RefPtr<Gtk::Tooltip> const &tooltip, Button const &b);
    void draw_padlock(Cairo::RefPtr<Cairo::Context> const &cr, double cx, double cy);

    std::vector<Button> _buttons; // filled once; never resized afterwards (lambdas hold references)
    std::vector<sigc::connection> _connections;
    Glib::RefPtr<Gdk::Pixbuf> _lock_icon;
};

} // namespace Inkscape::Tutorial

#endif // SEEN_TUTORIAL_TOOL_DECORATOR_H
