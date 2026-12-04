// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: automatic lesson playthrough. See self-test.h.
 *
 * Solve language (one or more "- Solve:" lines per step, commands separated by "; "):
 *   doc-units <unit>                display units, e.g. "doc-units mm"
 *   doc-size <w> <h> <unit>         page size, e.g. "doc-size 600 300 mm"
 *   dialog <friendly>               open a dialog through the normal (locked) path
 *   tool <friendly>                 switch tool through the normal (locked) path
 *   select <id> [<id>...]           replace the selection
 *   add <element> <attr=value>...   add an element to the current layer (values without spaces)
 *   text <id> <x> <y> <words...>    add a text object
 *   css <id|selection> <prop> <value>
 *   attr <id> <name> <value...>     set an attribute (value may contain spaces)
 *   action <app.x|win.x>            run a Gio action on the current selection
 *   layer <name>                    add a layer at the top
 *   delete <id>
 *   saved <path>                    tell the lesson a file was saved there
 *   size <id> <w> <h> <unit>        set the size like the W/H boxes, e.g. "size r1 60 60 mm"
 *   expect-dialog <friendly>        after the step, that dialog must be open and big enough to see
 *   skip <reason...>                this step can't be played automatically
 *
 * Screenshots: also set TMR_SHOTS=<folder> and every step is captured twice, as the learner sees it
 * before answering (<lesson>-<nn>-<step>-a.png) and after the panel has moved on (...-b.png).
 * tutorial/linux/selftest.sh uses this for the headless click-through.
 */

#include "tutorial/self-test.h"

#include <fstream>
#include <sstream>

#include <gdk/gdk.h>
#include <gtk/gtk.h>
#include <glibmm/main.h>
#include <glibmm/miscutils.h>
#include <giomm/application.h>
#include <gtkmm/application.h>
#include <gtkmm/applicationwindow.h>

#include "desktop.h"
#include "document-undo.h"
#include "document.h"
#include "inkscape-application.h"
#include "inkscape-window.h"
#include "layer-manager.h"
#include "selection.h"
#include "actions/actions-tools.h"
#include "object/sp-item-group.h"
#include "object/sp-item.h"
#include "object/sp-namedview.h"
#include "object/sp-root.h"
#include "tutorial/tutorial-manager.h"
#include "ui/dialog/dialog-base.h"
#include "ui/dialog/dialog-container.h"
#include "ui/dialog/dialog-manager.h"
#include "util/units.h"
#include "xml/node.h"
#include "xml/repr.h"

namespace Inkscape::Tutorial::SelfTest {

namespace {

bool g_started = false;

struct Runner
{
    std::string report_path;
    std::ostringstream report;
    std::vector<std::string> lesson_ids;
    size_t lesson = 0;
    int step = -1;
    int pass = 0, fail = 0, skip = 0;
    std::string step_note;
    std::vector<std::string> expect_dialogs; // dialogs that must be open and visible after this step
    std::string shot_done;                   // last step captured (TMR_SHOTS)

    /// Save a PNG of the active window into $TMR_SHOTS, if set.
    static void shot(std::string const &name)
    {
        static auto const dir = Glib::getenv("TMR_SHOTS");
        auto app = InkscapeApplication::instance();
        auto win = app ? app->get_active_window() : nullptr;
        if (dir.empty() || !win) return;
        auto gw = gtk_widget_get_window(GTK_WIDGET(win->gobj()));
        if (!gw) return;
        auto pb = gdk_pixbuf_get_from_window(gw, 0, 0, gdk_window_get_width(gw), gdk_window_get_height(gw));
        if (!pb) return;
        gdk_pixbuf_save(pb, Glib::build_filename(dir, name + ".png").c_str(), "png", nullptr, nullptr);
        g_object_unref(pb);
    }

    std::string shot_name(int at) const
    {
        auto nn = std::to_string(at + 1);
        if (nn.size() < 2) nn = "0" + nn;
        auto l = Manager::get().current();
        return (l ? l->id : std::string("lesson")) + "-" + nn + "-" +
               (l && at < (int)l->steps.size() ? l->steps[at].id : std::string("end"));
    }

    static SPDesktop *dt()
    {
        auto app = InkscapeApplication::instance();
        return app ? app->get_active_desktop() : nullptr;
    }

    static std::vector<std::string> words(std::string const &s)
    {
        std::vector<std::string> out;
        std::istringstream in(s);
        std::string w;
        while (in >> w) out.push_back(w);
        return out;
    }

    static std::vector<std::string> split(std::string const &s, char sep)
    {
        std::vector<std::string> out;
        std::string cur;
        for (char c : s) {
            if (c == sep) {
                out.push_back(cur);
                cur.clear();
            } else {
                cur += c;
            }
        }
        out.push_back(cur);
        return out;
    }

    /// Commands are separated by "; " (semicolon + space), so CSS like "fill:none;stroke:red" stays whole.
    static std::vector<std::string> split_cmds(std::string const &s)
    {
        std::vector<std::string> out;
        size_t start = 0;
        while (start <= s.size()) {
            auto pos = s.find("; ", start);
            if (pos == std::string::npos) pos = s.size();
            out.push_back(s.substr(start, pos - start));
            start = pos + 2;
        }
        return out;
    }

    static std::string rest_of(std::vector<std::string> const &w, size_t from)
    {
        std::string out;
        for (size_t i = from; i < w.size(); ++i) out += (i > from ? " " : "") + w[i];
        return out;
    }

    void log(std::string const &line)
    {
        report << line << "\n";
        g_message("TMR self-test: %s", line.c_str());
    }

    /// Run one solve command. Returns an error message, or "" when it worked.
    std::string run(std::string const &cmd, bool &skipped)
    {
        auto w = words(cmd);
        if (w.empty()) return "";
        auto desktop = dt();
        auto doc = desktop ? desktop->getDocument() : nullptr;
        if (!doc) return "no document";
        auto &op = w[0];
        auto win = desktop->getInkscapeWindow();

        if (op == "skip") {
            skipped = true;
            step_note = rest_of(w, 1);
            return "";
        }
        if (op == "doc-units" && w.size() == 2) {
            auto nv = doc->getNamedView();
            if (!nv) return "no namedview";
            nv->setAttribute("inkscape:document-units", w[1]);
            DocumentUndo::done(doc, "self-test", "");
            return "";
        }
        if (op == "doc-size" && w.size() == 4) {
            doc->setWidthAndHeight(Util::Quantity(g_ascii_strtod(w[1].c_str(), nullptr), w[3]),
                                   Util::Quantity(g_ascii_strtod(w[2].c_str(), nullptr), w[3]), true);
            DocumentUndo::done(doc, "self-test", "");
            return "";
        }
        if ((op == "dialog" || op == "tool") && w.size() == 2) {
            auto info = Manager::get().tool_info(w[1]);
            if (!info || !win) return "unknown " + op + " " + w[1];
            win->activate_action(op == "dialog" ? "dialog-open" : "tool-switch",
                                 Glib::Variant<Glib::ustring>::create(info->target));
            return "";
        }
        if (op == "select" && w.size() >= 2) {
            auto sel = desktop->getSelection();
            sel->clear();
            for (size_t i = 1; i < w.size(); ++i) {
                auto obj = doc->getObjectById(w[i]);
                if (!obj) return "no object " + w[i];
                sel->add(obj);
            }
            return "";
        }
        if (op == "add" && w.size() >= 2) {
            auto layer = desktop->layerManager().currentLayer();
            auto repr = doc->getReprDoc()->createElement(("svg:" + w[1]).c_str());
            for (size_t i = 2; i < w.size(); ++i) {
                auto eq = w[i].find('=');
                if (eq == std::string::npos) return "bad attribute " + w[i];
                repr->setAttribute(w[i].substr(0, eq), w[i].substr(eq + 1));
            }
            (layer ? layer->getRepr() : doc->getReprRoot())->appendChild(repr);
            GC::release(repr);
            DocumentUndo::done(doc, "self-test", "");
            return "";
        }
        if (op == "text" && w.size() >= 5) {
            auto layer = desktop->layerManager().currentLayer();
            auto rdoc = doc->getReprDoc();
            auto text = rdoc->createElement("svg:text");
            text->setAttribute("id", w[1]);
            text->setAttribute("x", w[2]);
            text->setAttribute("y", w[3]);
            text->setAttribute("style", "font-size:20px;font-family:sans-serif");
            auto tspan = rdoc->createElement("svg:tspan");
            auto content = rdoc->createTextNode(rest_of(w, 4).c_str());
            tspan->appendChild(content);
            text->appendChild(tspan);
            (layer ? layer->getRepr() : doc->getReprRoot())->appendChild(text);
            GC::release(content);
            GC::release(tspan);
            GC::release(text);
            DocumentUndo::done(doc, "self-test", "");
            return "";
        }
        if (op == "css" && w.size() == 4) {
            std::vector<SPObject *> targets;
            if (w[1] == "selection") {
                for (auto item : desktop->getSelection()->items()) targets.push_back(item);
            } else if (auto obj = doc->getObjectById(w[1])) {
                targets.push_back(obj);
            }
            if (targets.empty()) return "nothing to style: " + w[1];
            for (auto obj : targets) {
                auto css = sp_repr_css_attr_new();
                sp_repr_css_set_property(css, w[2].c_str(), w[3].c_str());
                sp_repr_css_change(obj->getRepr(), css, "style");
                sp_repr_css_attr_unref(css);
            }
            DocumentUndo::done(doc, "self-test", "");
            return "";
        }
        if (op == "attr" && w.size() >= 4) {
            auto obj = doc->getObjectById(w[1]);
            if (!obj) return "no object " + w[1];
            obj->setAttribute(w[2], rest_of(w, 3));
            DocumentUndo::done(doc, "self-test", "");
            return "";
        }
        if (op == "action" && w.size() == 2) {
            auto dot = w[1].find('.');
            if (dot == std::string::npos) return "bad action " + w[1];
            auto scope = w[1].substr(0, dot), name = w[1].substr(dot + 1);
            Glib::RefPtr<Gio::Action> action;
            if (scope == "app") {
                action = InkscapeApplication::instance()->gio_app()->lookup_action(name);
            } else if (win) {
                action = win->lookup_action(name);
            }
            if (!action) return "no action " + w[1];
            if (!action->get_enabled()) return "action " + w[1] + " is locked or disabled";
            action->activate();
            return "";
        }
        if (op == "layer" && w.size() >= 2) {
            auto rdoc = doc->getReprDoc();
            auto g = rdoc->createElement("svg:g");
            g->setAttribute("inkscape:groupmode", "layer");
            g->setAttribute("inkscape:label", rest_of(w, 1));
            doc->getReprRoot()->appendChild(g);
            GC::release(g);
            DocumentUndo::done(doc, "self-test", "");
            return "";
        }
        if (op == "delete" && w.size() == 2) {
            auto obj = doc->getObjectById(w[1]);
            if (!obj) return "no object " + w[1];
            obj->deleteObject();
            DocumentUndo::done(doc, "self-test", "");
            return "";
        }
        if (op == "size" && w.size() == 5) {
            // Like typing W and H in the top bar: size <id> <w> <h> <unit>
            auto obj = doc->getObjectById(w[1]);
            if (!obj) return "no object " + w[1];
            auto sel = desktop->getSelection();
            sel->set(obj);
            auto box = sel->preferredBounds();
            if (!box) return "object has no size: " + w[1];
            double wpx = Util::Quantity::convert(g_ascii_strtod(w[2].c_str(), nullptr), w[4], "px");
            double hpx = Util::Quantity::convert(g_ascii_strtod(w[3].c_str(), nullptr), w[4], "px");
            sel->setScaleAbsolute(box->left(), box->left() + wpx, box->top(), box->top() + hpx);
            DocumentUndo::done(doc, "self-test", "");
            return "";
        }
        if (op == "expect-dialog" && w.size() == 2) {
            auto info = Manager::get().tool_info(w[1]);
            if (!info) return "unknown dialog " + w[1];
            expect_dialogs.push_back(info->target);
            return "";
        }
        if (op == "saved" && w.size() >= 2) {
            Manager::get().note_saved(rest_of(w, 1));
            return "";
        }
        return "unknown solve command: " + cmd;
    }

    /// Every dialog the step expects must be open in this window and big enough to see.
    std::string check_dialogs()
    {
        auto desktop = dt();
        auto container = desktop ? desktop->getContainer() : nullptr;
        for (auto const &target : expect_dialogs) {
            auto d = container ? container->get_dialog(target) : nullptr;
            if (!d) d = UI::Dialog::DialogManager::singleton().find_floating_dialog(target);
            if (!d) return target + " did not open";
            if (!d->get_mapped()) return target + " opened but is hidden behind another tab";
            if (d->get_allocated_height() < 150) {
                return target + " opened but is only " + std::to_string(d->get_allocated_height()) +
                       " px tall (too small to notice)";
            }
        }
        return "";
    }

    /// Restarting the app mid-lesson must bring the lesson drawing back.
    void resume_test()
    {
        auto &m = Manager::get();
        Lesson const *with_file = nullptr;
        for (auto const &l : m.lessons()) {
            if (!l.setup.empty() && l.steps.size() > 3) {
                with_file = &l;
                break;
            }
        }
        if (!with_file) {
            finish();
            return;
        }
        log("");
        log("== resume after a restart (" + with_file->id + ")");
        m.start(with_file->id, dt());
        m.advance();
        m.advance();
        auto lesson_id = with_file->id;
        Glib::signal_timeout().connect_once(
            [this, lesson_id] {
                // A second launch of the app (or File > New) opens a blank window while the lesson
                // drawing is still open: that window must be left alone.
                auto app = InkscapeApplication::instance();
                auto lesson_dt = dt();
                if (auto blank = app->document_new()) app->window_open(blank);
                auto blank_dt = dt();
                Manager::get().resume(blank_dt, false);
                auto doc = blank_dt ? blank_dt->getDocument() : nullptr;
                if (doc && !doc->getDocumentFilename()) {
                    ++pass;
                    log("  PASS a new blank window is left alone while the lesson drawing is open");
                } else {
                    ++fail;
                    log("  FAIL a new blank window was given the lesson drawing although it was already open");
                }
                // A restart (or closing the drawing) leaves the learner in a blank drawing only.
                if (lesson_dt && lesson_dt->getInkscapeWindow() && lesson_dt != blank_dt) {
                    lesson_dt->getDocument()->setModifiedSinceSave(false); // no "save changes?" box
                    app->destroy_window(lesson_dt->getInkscapeWindow());
                }
                Glib::signal_timeout().connect_once(
                    [this, lesson_id, blank_dt] {
                        Manager::get().resume(blank_dt, false); // the blank window that is left
                        Glib::signal_timeout().connect_once(
                            [this, lesson_id, blank_dt] {
                                auto &mm = Manager::get();
                                auto lesson = mm.find_lesson(lesson_id);
                                auto doc = blank_dt ? blank_dt->getDocument() : nullptr;
                                bool step_kept = mm.current() && mm.current()->id == lesson_id && mm.current_step() == 2;
                                // The starter drawing has the objects the next steps name.
                                bool drawing_back = false;
                                if (doc && lesson) {
                                    for (auto const &solve : lesson->steps[2].solves) {
                                        for (auto const &w : words(solve)) {
                                            if (doc->getObjectById(w)) drawing_back = true;
                                        }
                                    }
                                }
                                if (step_kept && drawing_back) {
                                    ++pass;
                                    log("  PASS the lesson drawing came back at the same step");
                                } else {
                                    ++fail;
                                    log(std::string("  FAIL resume: ") +
                                        (step_kept ? "" : "the step was not kept; ") +
                                        (drawing_back ? "" : "the lesson drawing did not come back"));
                                }
                                finish();
                            },
                            1500);
                    },
                    1500);
            },
            1500);
    }

    void finish()
    {
        log("");
        log("RESULT: " + std::to_string(pass) + " passed, " + std::to_string(fail) + " failed, " +
            std::to_string(skip) + " skipped");
        std::ofstream out(report_path, std::ios::binary);
        out << report.str();
        out.close();
        Glib::signal_timeout().connect_once([] { InkscapeApplication::instance()->gio_app()->quit(); }, 500);
    }

    /// Start the next lesson, or finish.
    void next_lesson()
    {
        if (lesson >= lesson_ids.size()) {
            resume_test();
            return;
        }
        auto &m = Manager::get();
        auto l = m.find_lesson(lesson_ids[lesson]);
        log("");
        log("== " + l->id + "  " + l->title);
        int windows_before = InkscapeApplication::instance()->get_number_of_windows();
        m.start(l->id, dt());
        step = 0;
        // Give a starter file time to open, then check it replaced the practice drawing.
        bool has_file = !l->setup.empty();
        Glib::signal_timeout().connect_once(
            [this, windows_before, has_file] {
                int now = InkscapeApplication::instance()->get_number_of_windows();
                if (has_file && now > windows_before) {
                    ++fail;
                    log("  FAIL start: the lesson drawing opened in a new window instead of this one");
                }
                play_step();
            },
            1500);
    }

    void play_step()
    {
        auto &m = Manager::get();
        auto l = m.current();
        if (!l || m.current_finished()) {
            ++lesson;
            next_lesson();
            return;
        }
        step = m.current_step();
        auto const &s = l->steps[step];
        // With screenshots on, give the window a moment to finish redrawing first.
        if (!Glib::getenv("TMR_SHOTS").empty()) {
            auto key = shot_name(step);
            if (shot_done != key) {
                shot_done = key;
                Glib::signal_timeout().connect_once([this, key] { shot(key + "-a"); play_step(); }, 700);
                return;
            }
        }
        bool skipped = false;
        std::string error;
        step_note.clear();
        expect_dialogs.clear();
        for (auto const &line : s.solves) {
            for (auto const &cmd : split_cmds(line)) {
                if (error.empty()) error = run(cmd, skipped);
            }
        }
        std::string name = s.id;
        if (s.solves.empty()) {
            error = "no '- Solve:' line written for this step";
        }
        if (!error.empty()) {
            ++fail;
            log("  FAIL " + name + ": " + error);
            m.advance();
            Glib::signal_timeout().connect_once([this] { play_step(); }, 300);
            return;
        }
        if (skipped) {
            ++skip;
            log("  SKIP " + name + ": " + step_note);
            m.advance();
            Glib::signal_timeout().connect_once([this] { play_step(); }, 300);
            return;
        }
        // Read-only steps are moved on with Continue, like a learner would.
        auto r = m.evaluate(s.check, dt());
        if (r == Result::Manual) {
            ++pass;
            log("  PASS " + name + " (read-only step, Continue)");
            m.advance();
            Glib::signal_timeout().connect_once([this] { play_step(); }, 300);
            return;
        }
        if (r != Result::Pass) {
            ++fail;
            log(std::string("  FAIL ") + name + ": check did not pass after the correct answer (" +
                (r == Result::Unsupported ? "check not supported" : "check failed") + ")");
            m.advance();
            Glib::signal_timeout().connect_once([this] { play_step(); }, 300);
            return;
        }
        // The panel must notice and move on by itself (about 1.2 s).
        auto lesson_id = l->id;
        int at = step;
        auto shot_b = shot_name(step) + "-b";
        Glib::signal_timeout().connect_once(
            [this, lesson_id, at, name, shot_b] {
                shot(shot_b);
                auto &mm = Manager::get();
                bool moved = !mm.current() || mm.current()->id != lesson_id || mm.current_step() != at;
                std::string dialog_problem = check_dialogs();
                if (!dialog_problem.empty()) {
                    ++fail;
                    log("  FAIL " + name + ": " + dialog_problem);
                    if (!moved) mm.advance();
                } else if (moved) {
                    ++pass;
                    log("  PASS " + name);
                    // A step after this one that ticked itself before any answer was given is
                    // pointless for a learner (it passes while they read it).
                    auto lesson_now = mm.find_lesson(lesson_id);
                    int reached = (mm.current() && mm.current()->id == lesson_id)
                                      ? mm.current_step()
                                      : (lesson_now ? (int)lesson_now->steps.size() : at + 1);
                    for (int i = at + 1; lesson_now && i < reached; ++i) {
                        ++fail;
                        log("  FAIL " + lesson_now->steps[i].id +
                            ": passed by itself before the learner did anything (the step is pointless)");
                    }
                } else {
                    ++fail;
                    log("  FAIL " + name + ": the check passes but the panel did not move on by itself");
                    mm.advance();
                }
                play_step();
            },
            2500);
    }
};

Runner *g_runner = nullptr;

} // namespace

bool active()
{
    return !Glib::getenv("TMR_SELFTEST").empty();
}

void maybe_start()
{
    if (g_started || !active()) return;
    g_started = true;
    g_runner = new Runner(); // lives until the app quits
    g_runner->report_path = Glib::getenv("TMR_SELFTEST");
    auto &m = Manager::get();
    m.reset_progress();
    m.set_enabled(true);
    g_runner->log("TMR tutorial self-test");
    if (!m.load_error().empty()) {
        g_runner->log("FAIL: " + m.load_error());
        ++g_runner->fail;
    }
    for (auto const &l : m.lessons()) g_runner->lesson_ids.push_back(l.id);
    Glib::signal_timeout().connect_once([] { g_runner->next_lesson(); }, 3000);
}

} // namespace Inkscape::Tutorial::SelfTest
