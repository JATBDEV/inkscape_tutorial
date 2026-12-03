// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: "Show me" demo runs. See demo-runner.h.
 */

#include "tutorial/demo-runner.h"

#include <algorithm>
#include <cmath>
#include <sstream>

#include <gdk/gdkkeysyms.h>
#include <glibmm/main.h>

#include "desktop.h"
#include "document-undo.h"
#include "document.h"
#include "inkscape-window.h"
#include "selection.h"
#include "actions/actions-tools.h" // get_active_tool, set_active_tool
#include "object/sp-item.h"
#include "tutorial/canvas-layer.h"
#include "tutorial/tmr-ui.h"
#include "tutorial/tool-decorator.h"
#include "tutorial/tutorial-manager.h"
#include "ui/util.h"
#include "xml/repr.h"

namespace Inkscape::Tutorial {

namespace {

// Timeline per step at 1×: the cursor travels, then the action shows for a moment.
constexpr double MOVE_MS = 900;
constexpr double ACT_MS = 700;
constexpr double STEP_MS = MOVE_MS + ACT_MS;
constexpr double END_MS = 1500; // look at the result before it is put back

std::vector<std::string> words_of(std::string const &s)
{
    std::vector<std::string> out;
    std::istringstream in(s);
    std::string w;
    while (in >> w) out.push_back(w);
    return out;
}

std::string fmt_clock(double ms)
{
    int s = (int)std::round(ms / 1000.0);
    char buf[16];
    g_snprintf(buf, sizeof(buf), "%d:%02d", s / 60, s % 60);
    return buf;
}

} // namespace

DemoRunner &DemoRunner::get()
{
    static DemoRunner instance;
    return instance;
}

std::vector<std::string> DemoRunner::split_steps(std::string const &demo)
{
    std::vector<std::string> out;
    std::string part;
    std::istringstream in(demo);
    while (std::getline(in, part, ';')) {
        auto b = part.find_first_not_of(" \t\r\n");
        auto e = part.find_last_not_of(" \t\r\n");
        if (b != std::string::npos) out.push_back(part.substr(b, e - b + 1));
    }
    return out;
}

bool DemoRunner::parse(std::string const &demo, SPDesktop *desktop)
{
    _steps.clear();
    auto doc = desktop->getDocument();
    if (!doc) return false;
    for (auto const &text : split_steps(demo)) {
        auto w = words_of(text);
        Step s;
        if (w.size() >= 4 && w[0] == "set") {
            // set <id> <css-property> <value...>
            auto obj = doc->getObjectById(w[1]);
            if (!obj || !obj->getRepr()) return false;
            s.kind = Step::Kind::Set;
            s.id = w[1];
            s.property = w[2];
            for (size_t i = 3; i < w.size(); ++i) s.value += (i > 3 ? " " : "") + w[i];
        } else if (w.size() == 2 && w[0] == "tool") {
            // tool <friendly-tool>
            auto info = Manager::get().tool_info(w[1]);
            if (!info || info->kind != "tool" || info->target.empty()) return false;
            s.kind = Step::Kind::Tool;
            s.friendly = w[1];
            s.target = info->target;
        } else if (w.size() == 2 && w[0] == "dialog") {
            // dialog <friendly-dialog>: opens it, e.g. "dialog document-properties"
            auto info = Manager::get().tool_info(w[1]);
            if (!info || info->kind != "dialog" || info->target.empty()) return false;
            s.kind = Step::Kind::Dialog;
            s.friendly = w[1];
            s.target = info->target;
        } else if (w.size() == 2 && w[0] == "select") {
            // select <id>
            if (!cast<SPItem>(doc->getObjectById(w[1]))) return false;
            s.kind = Step::Kind::Select;
            s.id = w[1];
        } else {
            g_warning("Tutorial demo: cannot read step \"%s\"", text.c_str());
            return false;
        }
        _steps.push_back(std::move(s));
    }
    return !_steps.empty();
}

bool DemoRunner::start(std::string const &demo, SPDesktop *desktop)
{
    if (running() || !desktop || !parse(demo, desktop)) {
        return false;
    }
    _desktop = desktop;
    _layer = CanvasLayer::find(desktop);

    // Remember the learner's state so it can be put back exactly.
    _selection_ids.clear();
    for (auto item : desktop->getSelection()->items()) {
        if (item->getId()) _selection_ids.emplace_back(item->getId());
    }
    _tool_before = get_active_tool(desktop);
    _undo_count = 0;
    auto win = desktop->getInkscapeWindow();
    _focus_before = win ? win->get_focus() : nullptr;

    auto &m = Manager::get();
    std::string name;
    if (auto lesson = m.current(); lesson && !m.current_finished()) {
        name = UiKit::step_name(lesson->steps[m.current_step()].say);
    }
    if (!name.empty()) name[0] = g_ascii_tolower(name[0]);
    _title = name.empty() ? "Watching the demo" : "Watching: " + name;

    _t = 0;
    _paused = false;
    _segment = -1;
    _performed = 0;
    _cursor = _from = _to = _layer ? _layer->centre() : Geom::Point();

    if (_layer) {
        _layer->hide_unlock();
        _layer->set_input_blocked(true); // learner input on the canvas is paused, not lost
    }
    if (win) {
        // Before the window's own handler, so shortcuts don't fire during the demo.
        _keys = win->signal_key_press_event().connect([this](GdkEventKey *ev) { return on_key(ev->keyval); }, false);
    }
    m.set_demo_running(true); // also lets check_tool() through for the demo's tool switches
    _last_us = g_get_monotonic_time();
    _timer = Glib::signal_timeout().connect(sigc::mem_fun(*this, &DemoRunner::on_frame), 16);
    push_visual();
    return true;
}

bool DemoRunner::on_key(unsigned keyval)
{
    switch (keyval) {
        case GDK_KEY_space:
            toggle_pause();
            break;
        case GDK_KEY_r:
        case GDK_KEY_R:
            replay();
            break;
        case GDK_KEY_Escape:
            stop();
            break;
        default:
            break;
    }
    return true; // every other key waits until the demo is over
}

Glib::ustring DemoRunner::tag_for(Step const &step) const
{
    switch (step.kind) {
        case Step::Kind::Set:
            return "Changing " + step.property + "…";
        case Step::Kind::Dialog:
            return "Opening " + Manager::get().friendly_label(step.friendly) + "…";
        case Step::Kind::Tool:
        case Step::Kind::Select:
        default:
            return "Clicking…";
    }
}

Geom::Point DemoRunner::target_point(Step const &step)
{
    if (!_layer) return {};
    if (step.kind == Step::Kind::Tool) {
        return _layer->tool_point(step.target);
    }
    auto doc = _desktop->getDocument();
    auto item = doc ? cast<SPItem>(doc->getObjectById(step.id)) : nullptr;
    if (auto p = _layer->item_point(item)) {
        return *p;
    }
    return _layer->centre();
}

void DemoRunner::set_highlight(Gtk::Widget *widget)
{
    if (_highlight == widget) return;
    if (_highlight) UiKit::set_class(*_highlight, "tmr-demo-target", false);
    _highlight = widget;
    if (_highlight) UiKit::set_class(*_highlight, "tmr-demo-target", true);
}

void DemoRunner::perform(Step const &step)
{
    auto doc = _desktop->getDocument();
    switch (step.kind) {
        case Step::Kind::Tool:
            set_active_tool(_desktop, step.target);
            break;
        case Step::Kind::Dialog:
            if (auto win = _desktop->getInkscapeWindow()) {
                win->activate_action("dialog-open", Glib::Variant<Glib::ustring>::create(step.target));
            }
            break;
        case Step::Kind::Select:
            if (auto item = cast<SPItem>(doc->getObjectById(step.id))) {
                _desktop->getSelection()->set(item);
            }
            break;
        case Step::Kind::Set:
            if (auto obj = doc->getObjectById(step.id); obj && obj->getRepr()) {
                auto before = obj->getRepr()->attribute("style");
                std::string old_style = before ? before : "";
                auto css = sp_repr_css_attr_new();
                sp_repr_css_set_property(css, step.property.c_str(), step.value.c_str());
                sp_repr_css_change(obj->getRepr(), css, "style");
                sp_repr_css_attr_unref(css);
                auto after = obj->getRepr()->attribute("style");
                // An unchanged value records no undo event; undoing it later would
                // throw away the learner's own last change.
                if (old_style != (after ? after : "")) {
                    DocumentUndo::done(doc, "Tutorial demo", "");
                    ++_undo_count;
                }
            }
            break;
    }
}

bool DemoRunner::on_frame()
{
    if (!_desktop) return false;
    auto now = g_get_monotonic_time();
    double dt = (now - _last_us) / 1000.0;
    _last_us = now;
    if (!_paused) {
        _t += dt * (_slow ? 0.5 : 1.0);
    }

    int n = _steps.size();
    double total = n * STEP_MS + END_MS;
    int seg = std::min((int)(_t / STEP_MS), n);

    if (seg < n) {
        if (seg != _segment) {
            // A new step: travel from wherever the cursor is to this step's target.
            _segment = seg;
            _from = _cursor;
            _to = target_point(_steps[seg]);
            Gtk::Widget *control = nullptr;
            auto win = _desktop->getInkscapeWindow();
            if (_steps[seg].kind == Step::Kind::Tool && win) {
                control = ToolDecorator::find_button(*win, _steps[seg].target);
            }
            set_highlight(control);
        }
        double local = _t - seg * STEP_MS;
        double k = std::clamp(local / MOVE_MS, 0.0, 1.0);
        k = k * k * (3 - 2 * k);
        _cursor = _from + (_to - _from) * k;
        if (local >= MOVE_MS) {
            while (_performed <= seg) perform(_steps[_performed++]);
        }
    } else {
        while (_performed < n) perform(_steps[_performed++]);
        if (_segment != n) {
            _segment = n;
            set_highlight(nullptr);
        }
    }

    if (_t >= total) {
        finish();
        return false;
    }
    push_visual();
    return true;
}

void DemoRunner::push_visual()
{
    if (!_layer) return;
    int n = _steps.size();
    double total = n * STEP_MS + END_MS;
    double speed = _slow ? 0.5 : 1.0;
    DemoVisual v;
    v.cursor = _cursor;
    if (_paused) {
        v.tag = "Paused";
    } else if (_segment >= 0 && _segment < n) {
        v.tag = tag_for(_steps[_segment]);
    }
    v.title = _title;
    v.progress = total > 0 ? _t / total : 0;
    v.time = fmt_clock(_t / speed) + " / " + fmt_clock(total / speed);
    v.paused = _paused;
    v.slow = _slow;
    _layer->demo_update(v);
}

void DemoRunner::toggle_pause()
{
    if (!running()) return;
    _paused = !_paused;
    push_visual();
}

void DemoRunner::toggle_speed()
{
    if (!running()) return;
    _slow = !_slow;
    push_visual();
}

void DemoRunner::replay()
{
    if (!running()) return;
    restore();
    _t = 0;
    _paused = false;
    _segment = -1;
    _performed = 0;
    _cursor = _from = _to = _layer ? _layer->centre() : Geom::Point();
    _last_us = g_get_monotonic_time();
    push_visual();
}

void DemoRunner::stop()
{
    if (running()) finish();
}

void DemoRunner::restore()
{
    if (!_desktop) return;
    set_highlight(nullptr);
    auto doc = _desktop->getDocument();
    if (doc) {
        for (; _undo_count > 0; --_undo_count) {
            DocumentUndo::undo(doc);
        }
        auto sel = _desktop->getSelection();
        sel->clear();
        for (auto const &id : _selection_ids) {
            if (auto obj = doc->getObjectById(id)) sel->add(obj);
        }
    }
    if (!_tool_before.empty() && get_active_tool(_desktop) != _tool_before) {
        set_active_tool(_desktop, _tool_before); // still allowed: the demo flag is on until finish()
    }
}

void DemoRunner::finish()
{
    restore(); // drawing, selection and tool as the learner left them
    _timer.disconnect();
    _keys.disconnect();
    if (_layer) _layer->demo_hide();

    auto desktop = _desktop;
    auto focus = _focus_before;
    _desktop = nullptr;
    _layer = nullptr;
    _focus_before = nullptr;
    _steps.clear();
    Manager::get().set_demo_running(false);

    // Focus goes back to where it was (normally the Show me button), if it still exists.
    auto win = desktop ? desktop->getInkscapeWindow() : nullptr;
    if (win && focus) {
        auto found = UI::for_each_descendant(*win, [focus](Gtk::Widget &w) {
            return &w == focus ? UI::ForEachResult::_break : UI::ForEachResult::_continue;
        });
        if (found) found->grab_focus();
    }
}

void DemoRunner::layer_gone(CanvasLayer *layer)
{
    if (!running() || _layer != layer) return;
    // The window is closing: nothing left to restore into.
    _timer.disconnect();
    _keys.disconnect();
    _highlight = nullptr;
    _desktop = nullptr;
    _layer = nullptr;
    _focus_before = nullptr;
    _steps.clear();
    Glib::signal_idle().connect_once([] { Manager::get().set_demo_running(false); });
}

} // namespace Inkscape::Tutorial
