// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: lessons, unlocks, step checks and saved progress.
 *
 * Lessons are written as Markdown + YAML in tutorial/lessons and converted to
 * share/tutorial-mode/lessons.xml by tutorial/lessons2xml.py, because Inkscape
 * already has an XML reader but no YAML or JSON one.
 *
 * Upstream code calls only three functions here:
 *   tool_switch()               -> Manager::get().check_tool(...)
 *   DialogContainer::new_dialog -> Manager::get().check_dialog(...)
 * Everything else lives in this file and in ui/dialog/tutorial-panel.
 */
#ifndef SEEN_TUTORIAL_MANAGER_H
#define SEEN_TUTORIAL_MANAGER_H

#include <set>
#include <string>
#include <vector>

#include <glibmm/ustring.h>
#include <sigc++/signal.h>

class SPDesktop;
class SPDocument;
class SPItem;

namespace Inkscape::Tutorial {

struct Arg
{
    std::string key;
    std::string value;
    std::string equals, tol, min, max;
    bool is_list = false;
};

struct Check
{
    std::string name;  // object, doc, count, all, ...
    std::string value; // for scalar checks like tool_active: node
    std::vector<Arg> args;
    std::vector<Check> children; // all / any / not
};

struct Step
{
    std::string id;
    std::string say; // Pango markup
    std::vector<std::string> hints;
    std::vector<std::string> demos;
    std::vector<std::string> solves; // correct answer, for the automatic playthrough
    Check check;
};

struct Lesson
{
    std::string id;
    std::string module;
    std::string module_title;
    std::string title;
    std::string intro; // Pango markup
    std::string recap; // Pango markup
    std::string setup; // path relative to the data dir, may be empty
    int minutes = 0;
    std::vector<std::string> requires_;
    std::vector<std::string> unlocks;
    std::vector<Step> steps;
};

struct ToolInfo
{
    std::string name;   // friendly name, e.g. "rect"
    std::string kind;   // tool, dialog or command
    std::string target; // Inkscape name, e.g. "Rect" or "FillStroke"
    std::string action; // full Gio action, e.g. "app.path-union" (commands)
    bool always = false;
};

enum class Result
{
    Pass,
    Fail,
    Manual,      // read-only step: the learner presses Next
    Unsupported, // the app cannot check this yet: the learner confirms
};

class Manager
{
public:
    static Manager &get();

    /// Tutorial mode on (tools lock) or off (stock Inkscape behaviour).
    bool enabled() const;
    void set_enabled(bool on);

    std::vector<Lesson> const &lessons() const { return _lessons; }
    std::string const &load_error() const { return _load_error; }
    std::string data_dir() const;

    bool completed(std::string const &lesson_id) const { return _completed.count(lesson_id) > 0; }
    bool available(Lesson const &lesson) const;
    Lesson const *find_lesson(std::string const &id) const;

    Lesson const *current() const { return find_lesson(_current); }
    int current_step() const { return _step; }
    bool current_finished() const;

    /// Start (or restart) a lesson. Opens its starter file if it has one.
    void start(std::string const &lesson_id, SPDesktop *desktop);
    void leave();
    /// A window has opened (startup, a second launch of the app, File > New). If a lesson is half
    /// done and its drawing (the learner's working copy) is not open in any window, bring it back
    /// into this window when the window holds only an untouched blank drawing.
    /// first_window: the first window of this run. There a named drawing is asked about rather than
    /// left alone, and a lesson with no drawing of its own restarts from step 1.
    void resume(SPDesktop *desktop, bool first_window = true);
    /// The current lesson's drawing is open in some window.
    bool lesson_drawing_open() const;
    /// This desktop shows the current lesson's drawing.
    bool has_lesson_drawing(SPDesktop *desktop) const;
    /// Bring the lesson drawing to the learner: raise the window that has it, or open it here.
    void show_lesson_drawing(SPDesktop *desktop);
    /// Raise the window that holds the lesson drawing. False if none does.
    bool present_lesson_drawing() const;
    /// Move to the next step; finishing the last step completes the lesson.
    void advance();
    /// Go back one step (never un-completes a lesson).
    void back();
    /// First lesson that is open and not done yet, if any.
    Lesson const *next_lesson() const;
    void reset_progress();

    /// Evaluate the current step against the desktop. Does not advance.
    Result tick(SPDesktop *desktop);
    Result evaluate(Check const &check, SPDesktop *desktop);

    /// Run a step's demo ("set <id> <property> <value>; tool <name>; select <id>"), see tutorial/demo-runner.h.
    /// The drawing is put back afterwards.
    bool run_demo(std::string const &demo, SPDesktop *desktop);
    bool demo_running() const { return _demo_running; }
    void set_demo_running(bool on); // called by DemoRunner

    // Gates used by upstream code. Return true when allowed.
    bool check_tool(Glib::ustring const &inkscape_tool, SPDesktop *desktop);
    bool check_dialog(Glib::ustring const &dialog, SPDesktop *desktop);
    /// Grey out locked path commands (Union, Object to Path...) in every window by disabling
    /// their Gio actions; menus, shortcuts and the command palette all respect that.
    void apply_command_locks();
    /// Called by the Save As / Save a Copy flow with the file it wrote.
    void note_saved(std::string const &path);

    bool unlocked(std::string const &friendly) const;
    std::string friendly_label(std::string const &friendly) const;
    std::vector<std::string> unlocks_of(Lesson const &lesson) const { return lesson.unlocks; }

    // Queries for the tool bar, canvas layer and title strip (tutorial/tool-decorator, canvas-layer).
    ToolInfo const *tool_info(std::string const &friendly) const { return tool_by_name(friendly); }
    ToolInfo const *tool_for_target(std::string const &kind, std::string const &target) const
    {
        return tool_by_target(kind, target);
    }
    /// First lesson (in course order) that unlocks @a friendly, or nullptr.
    Lesson const *unlocking_lesson(std::string const &friendly) const;
    /// Lessons still to finish up to and including @a lesson (0 if it is done).
    int lessons_until(Lesson const &lesson) const;

    /// The panel saw the current step pass. Emits signal_step_passed() once per step.
    void notify_step_passed();

    sigc::signal<void()> &signal_changed() { return _changed; }
    /// Step index (0-based) that just passed in the current lesson.
    sigc::signal<void(int)> &signal_step_passed() { return _step_passed; }
    /// A lesson was completed for the first time, with what it unlocks.
    sigc::signal<void(std::string, std::vector<std::string>)> &signal_lesson_completed() { return _lesson_completed; }
    /// A lesson was started, with the things it unlocks that the learner didn't have yet.
    sigc::signal<void(std::string, std::vector<std::string>)> &signal_lesson_started() { return _lesson_started; }

private:
    Manager();
    void load_lessons();
    void begin_step(); // reset per-step state (dialogs seen, export marker)
    void load_progress();
    void save_progress() const;
    ToolInfo const *tool_by_target(std::string const &kind, std::string const &target) const;
    ToolInfo const *tool_by_name(std::string const &name) const;
    std::string locked_message(std::string const &friendly, std::string const &fallback) const;
    void open_setup_file(Lesson const &lesson, SPDesktop *desktop, bool keep_work = false);
    std::string work_copy_path(Lesson const &lesson) const;
    std::vector<SPItem *> all_items(SPDocument *doc) const;
    Result match_item(SPItem *item, std::vector<Arg> const &args, bool skip_counts) const;

    std::vector<Lesson> _lessons;
    std::vector<ToolInfo> _tools;
    std::string _load_error;
    std::set<std::string> _completed;
    std::set<std::string> _dialogs_seen; // dialogs opened since the step began
    std::string _saved_since_step; // file saved since the step began (for "exported")
    std::string _current;
    int _step = 0;
    bool _demo_running = false;
    std::string _passed_lesson; // last step reported by notify_step_passed()
    int _passed_step = -1;
    sigc::signal<void()> _changed;
    sigc::signal<void(int)> _step_passed;
    sigc::signal<void(std::string, std::vector<std::string>)> _lesson_completed;
    sigc::signal<void(std::string, std::vector<std::string>)> _lesson_started;
};

} // namespace Inkscape::Tutorial

#endif // SEEN_TUTORIAL_MANAGER_H
