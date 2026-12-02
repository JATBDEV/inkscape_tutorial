// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: a layer over the canvas for the celebration toast, the
 * unlock callout and the demo run (yellow ring, ghost cursor, control pill).
 *
 * Upstream hook (ui/widget/canvas-grid.cpp), one line after the notice overlay:
 *   Tutorial::CanvasLayer::attach(_canvas_overlay, _dtw);
 *
 * The layer is an overlay child of the canvas overlay with input pass-through,
 * so the canvas behaves as before; only the callout and the pill take clicks.
 * During a demo pass-through is turned off, which pauses learner input on the canvas.
 *
 * Design: pen.dev/tmr-inkscape-trainer.pen, frames "02 Demo Run" and
 * "03 Step Complete + Unlock" and their notes.
 */
#ifndef SEEN_TUTORIAL_CANVAS_LAYER_H
#define SEEN_TUTORIAL_CANVAS_LAYER_H

#include <optional>
#include <glib.h>
#include <string>
#include <vector>

#include <2geom/point.h>
#include <cairomm/context.h>
#include <glibmm/ustring.h>
#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/drawingarea.h>
#include <gtkmm/image.h>
#include <gtkmm/label.h>
#include <gtkmm/overlay.h>
#include <sigc++/connection.h>

class SPDesktop;
class SPDesktopWidget;
class SPItem;

namespace Inkscape::Tutorial {

/// What the demo runner wants drawn this frame.
struct DemoVisual
{
    Geom::Point cursor;      // layer coordinates
    Glib::ustring tag;       // "Clicking…"
    Glib::ustring title;     // "Watching: draw a rectangle"
    Glib::ustring time;      // "0:05 / 0:09"
    double progress = 0.0;   // 0..1
    bool paused = false;
    bool slow = false;
};

class CanvasLayer final : public Gtk::Overlay
{
public:
    /// Create the layer and add it to @a canvas_overlay (pass-through).
    static void attach(Gtk::Overlay &canvas_overlay, SPDesktopWidget *dtw);
    /// The layer over @a desktop's canvas, or nullptr.
    static CanvasLayer *find(SPDesktop *desktop);

    explicit CanvasLayer(SPDesktopWidget *dtw);
    ~CanvasLayer() final;

    SPDesktop *desktop() const;

    // Celebration and unlock moment
    void show_toast(int step_number, Glib::ustring const &body);
    void show_unlock(std::vector<std::string> const &unlocks);
    void hide_unlock();

    // Demo run (driven by DemoRunner)
    void demo_update(DemoVisual const &visual);
    void demo_hide();
    void set_input_blocked(bool blocked);

    /// Centre of an item's visual box, in layer coordinates (nullopt if off the drawing).
    std::optional<Geom::Point> item_point(SPItem *item);
    /// Where the canvas meets a tool bar button (left edge, level with the button).
    Geom::Point tool_point(Glib::ustring const &inkscape_tool);
    Geom::Point centre() const;

private:
    bool draw_demo(Cairo::RefPtr<Cairo::Context> const &cr);
    bool draw_confetti(Cairo::RefPtr<Cairo::Context> const &cr);
    bool toast_tick();
    void on_step_passed(int step);
    void on_lesson_completed(std::string const &lesson_id, std::vector<std::string> const &unlocks);
    bool is_active_window() const;

    SPDesktopWidget *_dtw;

    // Ring and ghost cursor (base child, fills the canvas)
    Gtk::Box _draw; // no window of its own: never catches clicks meant for the canvas
    bool _demo_on = false;
    DemoVisual _visual;

    // Toast
    Gtk::Box _toast{Gtk::ORIENTATION_VERTICAL};
    Gtk::Overlay _toast_overlay;
    Gtk::Box _toast_content{Gtk::ORIENTATION_VERTICAL};
    Gtk::Box _toast_tick; // no window of its own: never catches clicks meant for the canvas
    Gtk::Label _toast_title;
    Gtk::Label _toast_body;
    Gtk::Box _confetti; // no window of its own: never catches clicks meant for the canvas
    gint64 _toast_start = 0;
    bool _confetti_on = true;
    sigc::connection _toast_timer;
    sigc::connection _callout_timer; // the unlock callout hides itself after a while

    // Unlock callout
    Gtk::Box _callout{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Box _callout_arrow; // no window of its own: never catches clicks meant for the canvas
    Gtk::Box _callout_card{Gtk::ORIENTATION_VERTICAL};
    Gtk::Box _callout_icon_box;
    Gtk::Image _callout_icon;
    Gtk::Label _callout_eyebrow;
    Gtk::Label _callout_title;
    Gtk::Label _callout_body;
    Gtk::Button _try_btn;
    Gtk::Button _later_btn;
    std::string _callout_kind;   // tool or dialog
    Glib::ustring _callout_target;

    // Demo control pill
    Gtk::Box _pill{Gtk::ORIENTATION_HORIZONTAL};
    Gtk::Box _live_dot; // no window of its own: never catches clicks meant for the canvas
    Gtk::Label _pill_title;
    Gtk::Box _pill_progress; // no window of its own: never catches clicks meant for the canvas
    Gtk::Label _pill_time;
    Gtk::Button _pause_btn;
    Gtk::Button _replay_btn;
    Gtk::Button _speed_btn;
    Gtk::Button _stop_btn;

    std::vector<sigc::connection> _connections;
};

} // namespace Inkscape::Tutorial

#endif // SEEN_TUTORIAL_CANVAS_LAYER_H
