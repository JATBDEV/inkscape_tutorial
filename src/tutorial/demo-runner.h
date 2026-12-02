// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: "Show me" demo runs.
 *
 * A lesson line "- Demo: a; b; c" holds one or more steps separated by semicolons:
 *   set <id> <css-property> <value>   change one style property of an object
 *   tool <friendly-tool>              switch tool, e.g. "tool rect" (names from registry/tools.yaml)
 *   select <id>                       select one object
 *
 * While a demo runs the canvas shows a 4 px yellow ring, a ghost cursor moves from
 * the relevant control to the target, and a pill at the bottom offers
 * Pause (Space), Replay (R), 0.5×/1× and Stop (Esc). Learner input on the canvas
 * and the keyboard are paused. Afterwards the drawing, the selection and the tool
 * go back to how the learner left them.
 *
 * Manager::run_demo() calls DemoRunner::get().start().
 */
#ifndef SEEN_TUTORIAL_DEMO_RUNNER_H
#define SEEN_TUTORIAL_DEMO_RUNNER_H

#include <string>
#include <vector>

#include <glib.h>
#include <2geom/point.h>
#include <glibmm/ustring.h>
#include <sigc++/connection.h>

class SPDesktop;

namespace Gtk {
class Widget;
} // namespace Gtk

namespace Inkscape::Tutorial {

class CanvasLayer;

class DemoRunner
{
public:
    static DemoRunner &get();

    /// Parse and start a demo. False (and nothing happens) if a step is malformed
    /// or names an object, tool or property that is not there.
    bool start(std::string const &demo, SPDesktop *desktop);
    bool running() const { return _desktop != nullptr; }

    void toggle_pause();
    void replay();
    void toggle_speed();
    void stop();

    /// The layer is being destroyed (window closing): end without touching the document.
    void layer_gone(CanvasLayer *layer);

    /// Split "a; b; c" into trimmed, non-empty steps.
    static std::vector<std::string> split_steps(std::string const &demo);

private:
    DemoRunner() = default;

    struct Step
    {
        enum class Kind { Set, Tool, Select, Dialog } kind = Kind::Set;
        std::string id;           // set, select
        std::string property;     // set
        std::string value;        // set
        Glib::ustring target;     // tool: Inkscape tool name ("Rect")
        std::string friendly;     // tool: friendly name ("rect")
    };

    bool parse(std::string const &demo, SPDesktop *desktop);
    bool on_frame();
    bool on_key(unsigned keyval);
    void perform(Step const &step);
    void restore();
    void finish();
    Geom::Point target_point(Step const &step);
    Glib::ustring tag_for(Step const &step) const;
    void set_highlight(Gtk::Widget *widget);
    void push_visual();

    SPDesktop *_desktop = nullptr;
    CanvasLayer *_layer = nullptr;
    std::vector<Step> _steps;
    Glib::ustring _title;

    // Timeline in milliseconds at 1× speed.
    double _t = 0.0;
    gint64 _last_us = 0;
    bool _paused = false;
    bool _slow = false;
    int _segment = -1;  // step whose move is in progress
    int _performed = 0; // steps already applied to the document
    Geom::Point _from, _to, _cursor;

    // What to put back afterwards.
    int _undo_count = 0;
    std::vector<std::string> _selection_ids;
    Glib::ustring _tool_before;
    Gtk::Widget *_focus_before = nullptr;
    Gtk::Widget *_highlight = nullptr;

    sigc::connection _timer;
    sigc::connection _keys;
};

} // namespace Inkscape::Tutorial

#endif // SEEN_TUTORIAL_DEMO_RUNNER_H
