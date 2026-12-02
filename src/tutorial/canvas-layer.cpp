// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: layer over the canvas. See canvas-layer.h.
 */

#include "tutorial/canvas-layer.h"

#include <algorithm>
#include <cmath>
#include <map>

#include <glibmm/main.h>
#include <glibmm/variant.h>
#include <pangomm/fontdescription.h>
#include <pangomm/layout.h>

#include "desktop.h"
#include "inkscape.h"
#include "inkscape-window.h"
#include "object/sp-item.h"
#include "tutorial/demo-runner.h"
#include "tutorial/tmr-ui.h"
#include "tutorial/tool-decorator.h"
#include "tutorial/tutorial-manager.h"
#include "ui/pack.h"
#include "ui/widget/canvas.h"
#include "ui/widget/desktop-widget.h"

namespace Inkscape::Tutorial {

using namespace UiKit;

namespace {

constexpr int TOAST_MS = 1200; // on screen before it fades
constexpr int FADE_MS = 300;

std::vector<CanvasLayer *> &registry()
{
    static std::vector<CanvasLayer *> layers;
    return layers;
}

// Confetti chips from the design: x, y, w, h, colour, rotation (deg). Toast is 360 wide.
struct Chip
{
    double x, y, w, h;
    unsigned rgb;
    double rot;
};
constexpr Chip CHIPS[8] = {
    {24, 11, 9, 6, YELLOW, 20},  {58, 70, 9, 7, TEAL, -30},  {300, 16, 9, 6, COBALT, 15},
    {330, 67, 9, 8, YELLOW, 40}, {110, 8, 8, 4, AMBER, 0},   {250, 83, 7, 9, TEAL, 60},
    {18, 85, 9, 5, COBALT, 10},  {199, 6, 9, 6, YELLOW, -20},
};

void style_button(Gtk::Button &b, Glib::ustring const &label, char const *css, Glib::ustring const &tip = {})
{
    b.set_label(label);
    b.set_focus_on_click(false);
    b.set_relief(Gtk::RELIEF_NONE);
    add_class(b, css);
    if (!tip.empty()) b.set_tooltip_text(tip);
}

Glib::RefPtr<Pango::Layout> bold_layout(Gtk::Widget &w, Glib::ustring const &text, char const *font = "Sans Bold 8")
{
    auto layout = w.create_pango_layout(text);
    layout->set_font_description(Pango::FontDescription(font));
    return layout;
}

} // namespace

// ------------------------------------------------------------- set-up

void CanvasLayer::attach(Gtk::Overlay &canvas_overlay, SPDesktopWidget *dtw)
{
    auto layer = Gtk::make_managed<CanvasLayer>(dtw);
    // The unlock callout has buttons, so it sits directly on the canvas overlay with a small input
    // window of its own. Inside the pass-through layer its clicks never arrived. Added before the
    // layer so the overlay destroys it first (it is a member of the layer).
    canvas_overlay.add_overlay(layer->_callout);
    canvas_overlay.add_overlay(*layer);
    canvas_overlay.set_overlay_pass_through(*layer, true); // the canvas keeps every click
}

CanvasLayer *CanvasLayer::find(SPDesktop *desktop)
{
    for (auto layer : registry()) {
        if (desktop && layer->desktop() == desktop) return layer;
    }
    return nullptr;
}

SPDesktop *CanvasLayer::desktop() const
{
    return _dtw ? _dtw->get_desktop() : nullptr;
}

CanvasLayer::CanvasLayer(SPDesktopWidget *dtw)
    : _dtw(dtw)
{
    ensure_css();
    set_name("TmrCanvasLayer");
    registry().push_back(this);

    // Base child: ring and ghost cursor. A Gtk::Box has no GdkWindow, so unlike a
    // DrawingArea it never takes the clicks and scrolls meant for the canvas.
    _draw.signal_draw().connect(sigc::mem_fun(*this, &CanvasLayer::draw_demo));
    add(_draw);

    // ---- Toast (top centre, 360 wide)
    add_class(_toast, "tmr-toast");
    _toast.set_size_request(360, -1);
    _toast.set_halign(Gtk::ALIGN_CENTER);
    _toast.set_valign(Gtk::ALIGN_START);
    _toast.set_margin_top(24);
    _toast_content.set_spacing(4);
    _toast_content.set_margin_top(18);
    _toast_content.set_margin_bottom(16);
    _toast_content.set_margin_start(20);
    _toast_content.set_margin_end(20);
    _toast_tick.set_size_request(40, 40);
    _toast_tick.set_halign(Gtk::ALIGN_CENTER);
    _toast_tick.signal_draw().connect([](Cairo::RefPtr<Cairo::Context> const &cr) {
        set_rgb(cr, TEAL);
        cr->arc(20, 20, 20, 0, 2 * M_PI);
        cr->fill();
        set_rgb(cr, WHITE);
        cr->set_line_width(3);
        cr->set_line_cap(Cairo::LINE_CAP_ROUND);
        cr->set_line_join(Cairo::LINE_JOIN_ROUND);
        cr->move_to(12, 20.5);
        cr->line_to(17.5, 26);
        cr->line_to(28, 15);
        cr->stroke();
        return true;
    });
    add_class(_toast_title, "tmr-toast-title");
    _toast_title.set_justify(Gtk::JUSTIFY_CENTER);
    _toast_title.set_margin_top(6);
    add_class(_toast_body, "tmr-toast-body");
    _toast_body.set_justify(Gtk::JUSTIFY_CENTER);
    _toast_body.set_line_wrap(true);
    _toast_body.set_max_width_chars(42);
    UI::pack_start(_toast_content, _toast_tick, false, false);
    UI::pack_start(_toast_content, _toast_title, false, false);
    UI::pack_start(_toast_content, _toast_body, false, false);
    _confetti.signal_draw().connect(sigc::mem_fun(*this, &CanvasLayer::draw_confetti));
    _toast_overlay.add(_toast_content);
    _toast_overlay.add_overlay(_confetti);
    _toast_overlay.set_overlay_pass_through(_confetti, true);
    UI::pack_start(_toast, _toast_overlay, true, true);
    _toast.show_all_children();
    _toast.set_no_show_all(true);
    add_overlay(_toast);
    set_overlay_pass_through(_toast, true);

    // ---- Unlock callout (left edge of the canvas, level with the tool)
    _callout.set_halign(Gtk::ALIGN_START);
    _callout.set_valign(Gtk::ALIGN_START);
    _callout.set_margin_start(4);
    _callout_arrow.set_size_request(8, 16);
    _callout_arrow.set_valign(Gtk::ALIGN_START);
    _callout_arrow.set_margin_top(20);
    _callout_arrow.signal_draw().connect([](Cairo::RefPtr<Cairo::Context> const &cr) {
        set_rgb(cr, INK);
        cr->move_to(0, 8);
        cr->line_to(8, 0);
        cr->line_to(8, 16);
        cr->close_path();
        cr->fill();
        return true;
    });
    add_class(_callout_card, "tmr-callout");
    _callout_card.set_spacing(10);
    _callout_card.set_size_request(300, -1);
    add_class(_callout_icon_box, "tmr-callout-icon");
    _callout_icon.set_pixel_size(22);
    _callout_icon.set_halign(Gtk::ALIGN_CENTER);
    _callout_icon.set_valign(Gtk::ALIGN_CENTER);
    UI::pack_start(_callout_icon_box, _callout_icon, true, true);
    _callout_icon_box.set_valign(Gtk::ALIGN_START);
    add_class(_callout_eyebrow, "tmr-callout-eyebrow");
    _callout_eyebrow.set_xalign(0.0);
    add_class(_callout_title, "tmr-callout-title");
    _callout_title.set_xalign(0.0);
    _callout_title.set_line_wrap(true);
    auto texts = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_VERTICAL, 2);
    texts->set_valign(Gtk::ALIGN_CENTER);
    UI::pack_start(*texts, _callout_eyebrow, false, false);
    UI::pack_start(*texts, _callout_title, false, false);
    auto row = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_HORIZONTAL, 10);
    UI::pack_start(*row, _callout_icon_box, false, false);
    UI::pack_start(*row, *texts, true, true);
    add_class(_callout_body, "tmr-callout-body");
    _callout_body.set_xalign(0.0);
    _callout_body.set_line_wrap(true);
    _callout_body.set_max_width_chars(38);
    style_button(_try_btn, "Try it now", "tmr-btn-yellow");
    style_button(_later_btn, "Later", "tmr-btn-ghost");
    auto actions = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_HORIZONTAL, 8);
    UI::pack_start(*actions, _try_btn, false, false);
    UI::pack_start(*actions, _later_btn, false, false);
    UI::pack_start(_callout_card, *row, false, false);
    UI::pack_start(_callout_card, _callout_body, false, false);
    UI::pack_start(_callout_card, *actions, false, false);
    UI::pack_start(_callout, _callout_arrow, false, false);
    UI::pack_start(_callout, _callout_card, false, false);
    _try_btn.signal_clicked().connect([this] {
        auto dt = desktop();
        auto win = dt ? dt->getInkscapeWindow() : nullptr;
        if (win && !_callout_target.empty()) {
            auto param = Glib::Variant<Glib::ustring>::create(_callout_target);
            if (_callout_kind == "tool") {
                win->activate_action("tool-switch", param);
            } else if (_callout_kind == "dialog") {
                win->activate_action("dialog-open", param);
            }
        }
        hide_unlock();
    });
    _later_btn.signal_clicked().connect([this] { hide_unlock(); });
    _callout.show_all_children();
    _callout.set_no_show_all(true); // added to the canvas overlay in attach()

    // ---- Demo pill (bottom centre)
    add_class(_pill, "tmr-pill");
    _pill.set_spacing(10);
    _pill.set_halign(Gtk::ALIGN_CENTER);
    _pill.set_valign(Gtk::ALIGN_END);
    _pill.set_margin_bottom(26);
    _live_dot.set_size_request(8, 8);
    _live_dot.set_valign(Gtk::ALIGN_CENTER);
    _live_dot.signal_draw().connect([](Cairo::RefPtr<Cairo::Context> const &cr) {
        set_rgb(cr, YELLOW);
        cr->arc(4, 4, 4, 0, 2 * M_PI);
        cr->fill();
        return true;
    });
    add_class(_pill_title, "tmr-pill-title");
    _pill_progress.set_size_request(120, 4);
    _pill_progress.set_valign(Gtk::ALIGN_CENTER);
    _pill_progress.signal_draw().connect([this](Cairo::RefPtr<Cairo::Context> const &cr) {
        double w = _pill_progress.get_allocated_width();
        rounded_rect(cr, 0, 0, w, 4, 2);
        set_rgb(cr, 0x3A3A3A);
        cr->fill();
        double p = std::clamp(_visual.progress, 0.0, 1.0);
        if (p > 0) {
            rounded_rect(cr, 0, 0, std::max(4.0, w * p), 4, 2);
            set_rgb(cr, YELLOW);
            cr->fill();
        }
        return true;
    });
    add_class(_pill_time, "tmr-pill-time");
    style_button(_pause_btn, "❚❚ Pause", "tmr-pill-btn", "Pause or carry on (Space)");
    add_class(_pause_btn, "tmr-pill-primary");
    style_button(_replay_btn, "↺ Replay", "tmr-pill-btn", "Start the demo again (R)");
    style_button(_speed_btn, "0.5×", "tmr-pill-btn", "Half speed / normal speed");
    style_button(_stop_btn, "✕ Stop", "tmr-pill-btn", "Stop the demo (Esc)");
    _pause_btn.signal_clicked().connect([] { DemoRunner::get().toggle_pause(); });
    _replay_btn.signal_clicked().connect([] { DemoRunner::get().replay(); });
    _speed_btn.signal_clicked().connect([] { DemoRunner::get().toggle_speed(); });
    _stop_btn.signal_clicked().connect([] { DemoRunner::get().stop(); });
    for (auto w : std::vector<Gtk::Widget *>{&_live_dot, &_pill_title, &_pill_progress, &_pill_time, &_pause_btn,
                                             &_replay_btn, &_speed_btn, &_stop_btn}) {
        UI::pack_start(_pill, *w, false, false);
    }
    _pill.show_all_children();
    _pill.set_no_show_all(true);
    add_overlay(_pill);

    auto &m = Manager::get();
    _connections.push_back(m.signal_step_passed().connect(sigc::mem_fun(*this, &CanvasLayer::on_step_passed)));
    // The unlock is announced when the lesson that needs it starts, not after it is finished.
    _connections.push_back(
        m.signal_lesson_started().connect(sigc::mem_fun(*this, &CanvasLayer::on_lesson_completed)));
}

CanvasLayer::~CanvasLayer()
{
    auto &r = registry();
    r.erase(std::remove(r.begin(), r.end(), this), r.end());
    for (auto &c : _connections) c.disconnect();
    _toast_timer.disconnect();
    _callout_timer.disconnect();
    DemoRunner::get().layer_gone(this);
}

bool CanvasLayer::is_active_window() const
{
    auto dt = desktop();
    return dt && dt == SP_ACTIVE_DESKTOP;
}

// ------------------------------------------------------------ geometry

Geom::Point CanvasLayer::centre() const
{
    return {get_allocated_width() / 2.0, get_allocated_height() / 2.0};
}

std::optional<Geom::Point> CanvasLayer::item_point(SPItem *item)
{
    auto dt = desktop();
    if (!dt || !item) return {};
    auto box = item->desktopVisualBounds();
    auto canvas = dt->getCanvas();
    if (!box || !canvas) return {};
    auto world = dt->d2w(box->midpoint());
    auto pos = canvas->get_pos();
    Geom::Point p = world - Geom::Point(pos.x(), pos.y()); // Canvas::canvas_to_world() is "+ pos"
    int x = 0, y = 0;
    if (canvas->translate_coordinates(*this, (int)std::round(p.x()), (int)std::round(p.y()), x, y)) {
        p = Geom::Point(x, y);
    }
    return p;
}

Geom::Point CanvasLayer::tool_point(Glib::ustring const &inkscape_tool)
{
    double h = std::max(get_allocated_height(), 40);
    auto top = get_toplevel();
    auto btn = top ? ToolDecorator::find_button(*top, inkscape_tool) : nullptr;
    int x = 0, y = 0;
    if (btn && btn->translate_coordinates(*this, btn->get_allocated_width() / 2, btn->get_allocated_height() / 2, x, y)) {
        return {std::max(x, 14) * 1.0, std::clamp<double>(y, 14, h - 14)};
    }
    return {14, h / 2};
}

// ------------------------------------------------------- toast + unlock

void CanvasLayer::on_step_passed(int step)
{
    auto lesson = Manager::get().current();
    if (!is_active_window() || !lesson || step < 0 || step >= (int)lesson->steps.size()) return;
    show_toast(step + 1, step_name(lesson->steps[step].say));
}

void CanvasLayer::show_toast(int step_number, Glib::ustring const &body)
{
    // Voice: short and specific, never "Correct!" or scores.
    _toast_title.set_text("Step " + std::to_string(step_number) + " done. Nice one!");
    _toast_body.set_text(body);
    _toast_body.set_visible(!body.empty());
    _confetti_on = animations_enabled(); // reduced motion: no confetti
    _confetti.set_visible(_confetti_on);
    _toast.set_opacity(1.0);
    _toast.show();
    _toast_start = g_get_monotonic_time();
    _toast_timer.disconnect();
    _toast_timer = Glib::signal_timeout().connect(sigc::mem_fun(*this, &CanvasLayer::toast_tick), 16);
}

bool CanvasLayer::toast_tick()
{
    double ms = (g_get_monotonic_time() - _toast_start) / 1000.0;
    if (ms < TOAST_MS) {
        if (_confetti_on) _confetti.queue_draw();
        return true;
    }
    if (_confetti_on && ms < TOAST_MS + FADE_MS) {
        _toast.set_opacity(1.0 - (ms - TOAST_MS) / FADE_MS);
        return true;
    }
    _toast.hide();
    _toast.set_opacity(1.0);
    return false;
}

bool CanvasLayer::draw_confetti(Cairo::RefPtr<Cairo::Context> const &cr)
{
    if (!_confetti_on) return false;
    double p = std::clamp((g_get_monotonic_time() - _toast_start) / 1000.0 / TOAST_MS, 0.0, 1.0);
    double sx = _confetti.get_allocated_width() / 360.0;
    int i = 0;
    for (auto const &c : CHIPS) {
        double dir = (i++ % 2) ? -1 : 1;
        cr->save();
        cr->translate(c.x * sx + c.w / 2, c.y + c.h / 2 + 14 * p);
        cr->rotate((c.rot + dir * 120 * p) * M_PI / 180);
        cr->rectangle(-c.w / 2, -c.h / 2, c.w, c.h);
        set_rgb(cr, c.rgb, 1.0 - 0.3 * p);
        cr->fill();
        cr->restore();
    }
    return false;
}

void CanvasLayer::on_lesson_completed(std::string const &, std::vector<std::string> const &unlocks)
{
    if (is_active_window() && !unlocks.empty()) {
        show_unlock(unlocks);
    }
}

void CanvasLayer::show_unlock(std::vector<std::string> const &unlocks)
{
    auto &m = Manager::get();
    auto top = get_toplevel();

    // Prefer a tool that has a button to point at, then a dialog, then anything.
    std::string pick;
    Gtk::Widget *button = nullptr;
    for (auto const &u : unlocks) {
        auto info = m.tool_info(u);
        if (info && info->kind == "tool" && !info->always && top) {
            if ((button = ToolDecorator::find_button(*top, info->target))) {
                pick = u;
                break;
            }
        }
    }
    for (auto const &u : unlocks) {
        auto info = m.tool_info(u);
        if (pick.empty() && info && info->kind == "dialog") pick = u;
    }
    if (pick.empty()) pick = unlocks.front();

    auto info = m.tool_info(pick);
    _callout_kind = info ? info->kind : "command";
    _callout_target = info ? info->target : "";

    Glib::ustring icon = "object-unlocked";
    if (auto bin = dynamic_cast<Gtk::Bin *>(button)) {
        if (auto img = dynamic_cast<Gtk::Image *>(bin->get_child()); img && !img->get_icon_name().empty()) {
            icon = img->get_icon_name();
        }
    }
    _callout_icon.set_from_icon_name(icon, Gtk::ICON_SIZE_LARGE_TOOLBAR);
    _callout_icon.set_pixel_size(22);

    // Where things live when there is no tool button to point at.
    static std::map<std::string, std::string> const where = {
        {"document-properties", "File › Document Properties (Shift+Ctrl+D)"},
        {"fill-and-stroke", "Object › Fill and Stroke (Shift+Ctrl+F)"},
        {"transform-dialog", "Object › Transform (Shift+Ctrl+M)"},
        {"layers", "Layer › Layers and Objects (Shift+Ctrl+L)"},
        {"export", "File › Export (Shift+Ctrl+E)"},
        {"object-to-path", "Path › Object to Path (Shift+Ctrl+C)"},
        {"union", "Path › Union (Ctrl and +)"},
        {"difference", "Path › Difference (Ctrl and -)"},
        {"combine", "Path › Combine (Ctrl+K)"},
        {"inset", "Path › Inset (Ctrl and ( )"},
        {"outset", "Path › Outset (Ctrl and ) )"},
        {"dynamic-offset", "Path › Dynamic Offset (Ctrl+J)"},
        {"select-all-in-all-layers", "Edit › Select All in All Layers (Ctrl+Alt+A)"},
        {"join-nodes", "the Node tool's top bar: Join selected nodes (Shift+J)"},
    };
    auto w = where.find(pick);
    std::string body;
    if (_callout_kind == "tool") {
        _callout_eyebrow.set_text("THIS LESSON UNLOCKS");
        body = button ? "You'll use it in this lesson. It's in the tool bar, marked NEW."
                      : "You'll use it in this lesson. It's in the tool bar.";
    } else if (_callout_kind == "dialog") {
        _callout_eyebrow.set_text("THIS LESSON UNLOCKS");
        body = w != where.end() ? "You'll use it in this lesson. Find it in " + w->second + "."
                                : "You'll use it in this lesson. Open it from the menus.";
    } else {
        _callout_eyebrow.set_text("THIS LESSON UNLOCKS");
        body = w != where.end() ? "You'll use it in this lesson. Find it in " + w->second + "."
                                : "You'll use it in this lesson. It's in the menus.";
    }
    std::string others;
    for (auto const &u : unlocks) {
        if (u != pick) others += (others.empty() ? "" : ", ") + m.friendly_label(u);
    }
    if (!others.empty()) body += " Also unlocked: " + others + ".";
    _callout_title.set_text(m.friendly_label(pick));
    _callout_body.set_text(body);
    _try_btn.set_visible((_callout_kind == "tool" || _callout_kind == "dialog") && !_callout_target.empty());

    if (button) {
        // Point at the tool's button on the left edge of the canvas.
        _callout_arrow.show();
        _callout.set_halign(Gtk::ALIGN_START);
        double y = tool_point(_callout_target).y();
        double max_top = std::max(8, get_allocated_height() - 190);
        _callout.set_margin_top((int)std::clamp(y - 28, 8.0, max_top));
    } else {
        // Nothing on screen to point at (dialogs, menu commands): centre it, no arrow.
        _callout_arrow.hide();
        _callout.set_halign(Gtk::ALIGN_CENTER);
        _callout.set_margin_top(16);
    }
    _callout.show();
    _callout_timer.disconnect();
    _callout_timer = Glib::signal_timeout().connect(
        [this] {
            hide_unlock();
            return false;
        },
        10000);
}

void CanvasLayer::hide_unlock()
{
    _callout_timer.disconnect();
    _callout.hide();
}

// ------------------------------------------------------------- demo run

void CanvasLayer::set_input_blocked(bool blocked)
{
    if (auto parent = dynamic_cast<Gtk::Overlay *>(get_parent())) {
        parent->set_overlay_pass_through(*this, !blocked);
    }
}

void CanvasLayer::demo_update(DemoVisual const &visual)
{
    _visual = visual;
    _demo_on = true;
    _pill_title.set_text(visual.title);
    _pill_time.set_text(visual.time);
    _pause_btn.set_label(visual.paused ? "▶ Resume" : "❚❚ Pause");
    _speed_btn.set_label(visual.slow ? "1×" : "0.5×");
    _pill.show();
    _pill_progress.queue_draw();
    _draw.queue_draw();
}

void CanvasLayer::demo_hide()
{
    _demo_on = false;
    _pill.hide();
    set_input_blocked(false);
    _draw.queue_draw();
}

bool CanvasLayer::draw_demo(Cairo::RefPtr<Cairo::Context> const &cr)
{
    if (!_demo_on) return false;
    double w = _draw.get_allocated_width();
    double h = _draw.get_allocated_height();

    // 4 px yellow inner ring: the app is driving.
    set_rgb(cr, YELLOW);
    cr->set_line_width(4);
    cr->rectangle(2, 2, w - 4, h - 4);
    cr->stroke();

    // Ghost cursor: 28 px halo, pointer, action tag.
    auto const c = _visual.cursor;
    cr->arc(c.x(), c.y(), 14, 0, 2 * M_PI);
    set_rgb(cr, YELLOW, 0.33);
    cr->fill_preserve();
    set_rgb(cr, YELLOW);
    cr->set_line_width(1.5);
    cr->stroke();

    static double const arrow[][2] = {{0, 0}, {0, 17}, {4.5, 13}, {7.5, 20}, {10, 19}, {7, 12.5}, {12.5, 12.5}};
    cr->move_to(c.x() + arrow[0][0], c.y() + arrow[0][1]);
    for (auto const &pt : arrow) cr->line_to(c.x() + pt[0], c.y() + pt[1]);
    cr->close_path();
    set_rgb(cr, INK);
    cr->fill_preserve();
    set_rgb(cr, WHITE);
    cr->set_line_width(1.2);
    cr->stroke();

    if (!_visual.tag.empty()) {
        auto layout = bold_layout(_draw, _visual.tag);
        int lw = 0, lh = 0;
        layout->get_pixel_size(lw, lh);
        double tx = c.x() + 20, ty = c.y() + 20;
        rounded_rect(cr, tx, ty, lw + 16, lh + 6, (lh + 6) / 2.0);
        set_rgb(cr, YELLOW);
        cr->fill();
        set_rgb(cr, INK);
        cr->move_to(tx + 8, ty + 3);
        layout->show_in_cairo_context(cr);
    }
    return false;
}

} // namespace Inkscape::Tutorial
