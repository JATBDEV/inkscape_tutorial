// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: lessons, unlocks, step checks and saved progress.
 * See tutorial-manager.h.
 */

#include "tutorial/tutorial-manager.h"
#include "tutorial/self-test.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <regex>
#include <sstream>

#include <glib.h>
#include <glib/gstdio.h>
#include <giomm/file.h>
#include <giomm/simpleaction.h>
#include <gtkmm/messagedialog.h>
#include <gtkmm/application.h>
#include <gtkmm/applicationwindow.h>
#include <glibmm/datetime.h>
#include <glibmm/fileutils.h>
#include <glibmm/main.h>
#include <glibmm/miscutils.h>

#include "desktop.h"
#include "document-undo.h"
#include "document.h"
#include "gc-anchored.h"
#include "inkscape-application.h"
#include "inkscape-window.h"
#include "message-stack.h"
#include "path-prefix.h"
#include "preferences.h"
#include "selection.h"
#include "style.h"
#include "io/resource.h"
#include "object/sp-ellipse.h"
#include "object/sp-flowtext.h"
#include "object/sp-item-group.h"
#include "object/sp-item.h"
#include "object/sp-namedview.h"
#include "object/sp-path.h"
#include "object/sp-rect.h"
#include "object/sp-shape.h"
#include "display/curve.h"
#include "ui/tools/node-tool.h"
#include "ui/tool/control-point-selection.h"
#include "object/sp-root.h"
#include "object/sp-star.h"
#include "object/sp-text.h"
#include "ui/dialog/dialog-container.h"
#include "ui/dialog/dialog-manager.h"
#include "tutorial/demo-runner.h"
#include "util/units.h"
#include "xml/node.h"
#include "xml/repr.h"

namespace Inkscape::Tutorial {

namespace {

constexpr char const *PREF_ENABLED = "/tutorial/enabled";

std::string element_text(XML::Node const *node)
{
    std::string out;
    for (auto c = node->firstChild(); c; c = c->next()) {
        if (c->type() == XML::NodeType::TEXT_NODE && c->content()) {
            out += c->content();
        }
    }
    return out;
}

std::string attr(XML::Node const *node, char const *key)
{
    auto v = node->attribute(key);
    return v ? v : "";
}

bool is_element(XML::Node const *node, char const *name)
{
    return node->type() == XML::NodeType::ELEMENT_NODE && node->name() && std::string(node->name()) == name;
}

Check parse_check(XML::Node const *node)
{
    Check c;
    c.name = attr(node, "name");
    c.value = attr(node, "value");
    for (auto ch = node->firstChild(); ch; ch = ch->next()) {
        if (is_element(ch, "arg")) {
            Arg a;
            a.key = attr(ch, "key");
            a.value = attr(ch, "value");
            a.equals = attr(ch, "equals");
            a.tol = attr(ch, "tol");
            a.min = attr(ch, "min");
            a.max = attr(ch, "max");
            a.is_list = attr(ch, "list") == "true";
            c.args.push_back(a);
        } else if (is_element(ch, "check")) {
            c.children.push_back(parse_check(ch));
        }
    }
    return c;
}

std::vector<std::string> split_words(std::string const &s)
{
    std::vector<std::string> out;
    std::istringstream in(s);
    std::string w;
    while (in >> w) {
        out.push_back(w);
    }
    return out;
}

double num(std::string const &s, double fallback = 0.0)
{
    if (s.empty()) {
        return fallback;
    }
    return g_ascii_strtod(s.c_str(), nullptr);
}

/// equals/tol/min/max test on one number. The value of a count arg is in a.value.
    // Slack of 0.0001: style values are stored as float, so a typed 0.1 mm reads back as 0.1000000015.
bool in_range(double v, Arg const &a)
{
    if (!a.equals.empty() && std::fabs(v - num(a.equals)) > num(a.tol, 0.01) + 1e-4) {
        return false;
    }
    if (!a.min.empty() && v < num(a.min) - 1e-4) {
        return false;
    }
    if (!a.max.empty() && v > num(a.max) + 1e-4) {
        return false;
    }
    return true;
}

double px_to_mm(double px)
{
    return Util::Quantity::convert(px, "px", "mm");
}

std::string lower(std::string s)
{
    for (auto &ch : s) {
        ch = g_ascii_tolower(ch);
    }
    return s;
}

/// "#ff0000", "none", or "" for a gradient / unset paint.
std::string paint_string(SPIPaint const &paint)
{
    if (paint.isNone()) {
        return "none";
    }
    if (paint.isColor()) {
        char buf[16];
        g_snprintf(buf, sizeof(buf), "#%06x", (paint.value.color.toRGBA32(0xff) >> 8) & 0xffffff);
        return buf;
    }
    return "";
}

bool type_matches(SPItem *item, std::string const &type)
{
    if (type == "rect") return is<SPRect>(item);
    if (type == "ellipse" || type == "circle") return is<SPGenericEllipse>(item);
    if (type == "star") return is<SPStar>(item);
    if (type == "path") return is<SPPath>(item);
    if (type == "text") return is<SPText>(item) || is<SPFlowtext>(item);
    if (type == "group") {
        auto g = cast<SPGroup>(item);
        return g && !g->isLayer();
    }
    return false;
}

bool is_count_key(std::string const &k)
{
    return k == "min" || k == "max" || k == "equals";
}

// Args of object/count/no/selected that this build knows how to test.
bool supported_item_key(std::string const &k)
{
    static std::set<std::string> const keys = {"type", "id", "fill", "stroke", "width_mm", "height_mm",
                                               "stroke_width_mm", "closed", "role", "font_weight"};
    return keys.count(k) > 0;
}

std::vector<std::string> split_list(std::string const &s)
{
    std::vector<std::string> out;
    size_t start = 0;
    while (start <= s.size()) {
        auto bar = s.find('|', start);
        if (bar == std::string::npos) bar = s.size();
        if (bar > start) out.push_back(s.substr(start, bar - start));
        start = bar + 1;
    }
    return out;
}

/// The item's outline in document coordinates (shapes only).
std::optional<Geom::PathVector> item_paths(SPItem *item)
{
    auto shape = cast<SPShape>(item);
    if (!shape || !shape->curve()) return std::nullopt;
    return shape->curve()->get_pathvector() * item->i2doc_affine();
}

bool same_geometry(SPItem *a, SPItem *b)
{
    if (std::string(a->getRepr()->name()) != b->getRepr()->name()) return false;
    auto ba = a->documentGeometricBounds();
    auto bb = b->documentGeometricBounds();
    if (!ba || !bb) return false;
    double const eps = 0.05; // px
    return Geom::distance(ba->min(), bb->min()) < eps && Geom::distance(ba->max(), bb->max()) < eps;
}

/// Two no-fill stroked shapes (cut lines) whose outlines cross each other.
bool cut_paths_overlap(SPDocument *doc)
{
    std::vector<Geom::PathVector> cuts;
    std::vector<SPObject *> stack = {doc->getRoot()};
    while (!stack.empty()) {
        auto obj = stack.back();
        stack.pop_back();
        for (auto &child : obj->children) {
            auto item = cast<SPItem>(&child);
            if (!item) continue;
            if (is<SPGroup>(item)) {
                stack.push_back(item);
                continue;
            }
            if (item->style && item->style->fill.isNone() && !item->style->stroke.isNone()) {
                if (auto pv = item_paths(item)) cuts.push_back(*pv);
            }
        }
    }
    for (size_t i = 0; i < cuts.size(); ++i) {
        for (size_t j = i + 1; j < cuts.size(); ++j) {
            if (!cuts[i].intersect(cuts[j]).empty()) return true;
        }
    }
    return false;
}

bool hidden_with_ancestors(SPItem const *item)
{
    for (SPObject const *o = item; o; o = o->parent) {
        if (auto i = cast<SPItem>(o); i && i->isHidden()) return true;
    }
    return false;
}

Result combine_all(std::vector<Result> const &rs)
{
    bool soft = false;
    for (auto r : rs) {
        if (r == Result::Fail) return Result::Fail;
        if (r != Result::Pass) soft = true;
    }
    return soft ? Result::Unsupported : Result::Pass;
}

} // namespace

Manager &Manager::get()
{
    static Manager instance;
    return instance;
}

Manager::Manager()
{
    load_lessons();
    load_progress();
    _changed.connect([this] { apply_command_locks(); });
}

bool Manager::enabled() const
{
    return Preferences::get()->getBool(PREF_ENABLED, true);
}

void Manager::set_enabled(bool on)
{
    Preferences::get()->setBool(PREF_ENABLED, on);
    _changed.emit();
}

std::string Manager::data_dir() const
{
    auto env = Glib::getenv("TMR_TUTORIAL_DIR");
    if (!env.empty()) {
        return env;
    }
    return Glib::build_filename(get_inkscape_datadir(), "inkscape", "tutorial-mode");
}

// ---------------------------------------------------------------- loading

void Manager::load_lessons()
{
    auto path = Glib::build_filename(data_dir(), "lessons.xml");
    if (!Glib::file_test(path, Glib::FILE_TEST_EXISTS)) {
        _load_error = "Lesson file not found: " + path;
        return;
    }
    auto doc = sp_repr_read_file(path.c_str(), nullptr);
    if (!doc) {
        _load_error = "Could not read lesson file: " + path;
        return;
    }
    auto root = doc->root();
    for (auto n = root ? root->firstChild() : nullptr; n; n = n->next()) {
        if (is_element(n, "tool")) {
            ToolInfo t;
            t.name = attr(n, "name");
            t.kind = attr(n, "kind");
            t.target = attr(n, "target");
            t.always = attr(n, "always") == "true";
            t.action = attr(n, "action");
            _tools.push_back(t);
        } else if (is_element(n, "module")) {
            for (auto l = n->firstChild(); l; l = l->next()) {
                if (!is_element(l, "lesson")) continue;
                Lesson lesson;
                lesson.id = attr(l, "id");
                lesson.module = attr(n, "id");
                lesson.module_title = attr(n, "title");
                lesson.title = attr(l, "title");
                lesson.minutes = (int)num(attr(l, "minutes"));
                lesson.setup = attr(l, "setup");
                lesson.requires_ = split_words(attr(l, "requires"));
                for (auto e = l->firstChild(); e; e = e->next()) {
                    if (is_element(e, "unlock")) {
                        lesson.unlocks.push_back(attr(e, "name"));
                    } else if (is_element(e, "intro")) {
                        lesson.intro = element_text(e);
                    } else if (is_element(e, "recap")) {
                        lesson.recap = element_text(e);
                    } else if (is_element(e, "step")) {
                        Step step;
                        step.id = attr(e, "id");
                        for (auto s = e->firstChild(); s; s = s->next()) {
                            if (is_element(s, "say")) step.say = element_text(s);
                            else if (is_element(s, "hint")) step.hints.push_back(element_text(s));
                            else if (is_element(s, "demo")) step.demos.push_back(element_text(s));
                            else if (is_element(s, "solve")) step.solves.push_back(element_text(s));
                            else if (is_element(s, "check")) step.check = parse_check(s);
                        }
                        lesson.steps.push_back(std::move(step));
                    }
                }
                _lessons.push_back(std::move(lesson));
            }
        }
    }
    GC::release(doc);
}

// --------------------------------------------------------------- progress
// A small JSON file in the profile folder, written and read by hand
// (Inkscape has no JSON library): {"schema":1,"completed":[...],"current":"...","step":0}

/// What the lesson-drawing code decided, in tutorial.log in the profile folder, so a learner's
/// "the drawing didn't open" can be traced afterwards.
static void tlog(std::string const &line)
{
    auto path = IO::Resource::profile_path("tutorial.log");
    GStatBuf st;
    bool big = g_stat(path.c_str(), &st) == 0 && st.st_size > 200 * 1024;
    if (auto f = g_fopen(path.c_str(), big ? "w" : "a")) {
        auto now = Glib::DateTime::create_now_local().format("%Y-%m-%d %H:%M:%S");
        fprintf(f, "%s %s\n", now.c_str(), line.c_str());
        fclose(f);
    }
}

static std::string doc_desc(SPDesktop *desktop)
{
    auto doc = desktop ? desktop->getDocument() : nullptr;
    if (!doc) return desktop ? "desktop without document" : "no desktop";
    std::string name = doc->getDocumentFilename() ? doc->getDocumentFilename() : "(unsaved new drawing)";
    return name + (doc->isModifiedSinceSave() ? " [changed]" : "");
}

static std::string progress_path()
{
    return IO::Resource::profile_path("tutorial-progress.json");
}

void Manager::load_progress()
{
    std::string text;
    try {
        text = Glib::file_get_contents(progress_path());
    } catch (Glib::Error const &) {
        return; // first run
    }
    std::smatch m;
    if (std::regex_search(text, m, std::regex(R"("completed"\s*:\s*\[([^\]]*)\])"))) {
        std::string list = m[1];
        std::regex item(R"("([^"]+)\")");
        for (auto it = std::sregex_iterator(list.begin(), list.end(), item); it != std::sregex_iterator(); ++it) {
            _completed.insert((*it)[1]);
        }
    }
    if (std::regex_search(text, m, std::regex(R"("current"\s*:\s*"([^"]*)\")"))) {
        _current = m[1];
    }
    if (std::regex_search(text, m, std::regex(R"("step"\s*:\s*(\d+))"))) {
        _step = (int)std::clamp<gint64>(g_ascii_strtoll(std::string(m[1]).c_str(), nullptr, 10), 0, 1000);
    }
    if (!find_lesson(_current)) {
        _current.clear();
        _step = 0;
    }
}

void Manager::save_progress() const
{
    std::ostringstream out;
    out << "{\n  \"schema\": 1,\n  \"completed\": [";
    bool first = true;
    for (auto const &id : _completed) {
        out << (first ? "" : ", ") << '"' << id << '"';
        first = false;
    }
    out << "],\n  \"current\": \"" << _current << "\",\n  \"step\": " << _step << "\n}\n";
    try {
        Glib::file_set_contents(progress_path(), out.str());
    } catch (Glib::Error const &e) {
        g_warning("Tutorial: could not save progress: %s", e.what().c_str());
    }
}

void Manager::reset_progress()
{
    _completed.clear();
    _current.clear();
    _step = 0;
    begin_step();
    save_progress();
    _changed.emit();
}

// ---------------------------------------------------------------- lessons

Lesson const *Manager::find_lesson(std::string const &id) const
{
    for (auto const &l : _lessons) {
        if (l.id == id) return &l;
    }
    return nullptr;
}

bool Manager::available(Lesson const &lesson) const
{
    for (auto const &r : lesson.requires_) {
        if (!completed(r)) return false;
    }
    return true;
}

bool Manager::current_finished() const
{
    auto l = current();
    return l && _step >= (int)l->steps.size();
}

void Manager::start(std::string const &lesson_id, SPDesktop *desktop)
{
    auto lesson = find_lesson(lesson_id);
    tlog("start " + lesson_id + ", window has " + doc_desc(desktop));
    if (!lesson) return;
    // What this lesson gives the learner that they didn't have before it started.
    std::vector<std::string> fresh;
    for (auto const &u : lesson->unlocks) {
        if (!unlocked(u)) fresh.push_back(u);
    }
    _current = lesson_id;
    _step = 0;
    begin_step();
    save_progress();
    if (!lesson->setup.empty() && desktop) {
        open_setup_file(*lesson, desktop);
    }
    _changed.emit();
    if (!fresh.empty()) {
        _lesson_started.emit(lesson->id, fresh); // announce the unlock now, when it's needed
    }
}

void Manager::resume(SPDesktop *desktop, bool first_window)
{
    auto lesson = current();
    tlog(std::string("resume: lesson=") + (lesson ? lesson->id : "none") + " step=" + std::to_string(_step) +
         (first_window ? " first window" : " later window") + ", window has " + doc_desc(desktop));
    if (!lesson || current_finished() || !desktop) return;
    if (!lesson->setup.empty()) {
        if (lesson_drawing_open()) {
            tlog("resume: drawing already open in another window");
            return;
        }
        auto doc = desktop->getDocument();
        bool blank = doc && !doc->getDocumentFilename() && !doc->isModifiedSinceSave();
        if (blank || first_window) {
            open_setup_file(*lesson, desktop, true); // the drawing the steps are about
        }
    } else if (first_window && _step > 0) {
        // Nothing to reopen: the earlier steps were done in a drawing that is gone, so start over.
        _step = 0;
        begin_step();
        save_progress();
        _changed.emit();
    }
}

static std::string norm_path(std::string x)
{
    for (auto &c : x) c = c == '\\' ? '/' : g_ascii_tolower(c);
    return x;
}

std::string Manager::work_copy_path(Lesson const &lesson) const
{
    return Glib::build_filename(IO::Resource::profile_path("tutorial-work"), Glib::path_get_basename(lesson.setup));
}

bool Manager::has_lesson_drawing(SPDesktop *desktop) const
{
    auto lesson = current();
    auto doc = desktop ? desktop->getDocument() : nullptr;
    if (!lesson || lesson->setup.empty() || !doc || !doc->getDocumentFilename()) return false;
    return norm_path(doc->getDocumentFilename()) == norm_path(work_copy_path(*lesson));
}

bool Manager::lesson_drawing_open() const
{
    auto app = InkscapeApplication::instance();
    if (!app || !app->gtk_app()) return false;
    for (auto w : app->gtk_app()->get_windows()) {
        auto win = dynamic_cast<InkscapeWindow *>(w);
        if (win && has_lesson_drawing(win->get_desktop())) return true;
    }
    return false;
}

bool Manager::present_lesson_drawing() const
{
    auto app = InkscapeApplication::instance();
    if (!app || !app->gtk_app()) return false;
    for (auto w : app->gtk_app()->get_windows()) {
        auto win = dynamic_cast<InkscapeWindow *>(w);
        if (win && has_lesson_drawing(win->get_desktop())) {
            tlog("raised the window with the lesson drawing");
            win->present();
            return true;
        }
    }
    return false;
}

void Manager::show_lesson_drawing(SPDesktop *desktop)
{
    auto lesson = current();
    if (!lesson || lesson->setup.empty() || !desktop || present_lesson_drawing()) return;
    open_setup_file(*lesson, desktop, true);
}

void Manager::leave()
{
    _current.clear();
    _step = 0;
    begin_step();
    save_progress();
    _changed.emit();
}

void Manager::advance()
{
    auto lesson = current();
    if (!lesson || current_finished()) return;
    ++_step;
    begin_step();
    bool first_time = current_finished() && _completed.insert(lesson->id).second;
    save_progress();
    _changed.emit();
    if (first_time) {
        _lesson_completed.emit(lesson->id, lesson->unlocks); // canvas unlock callout
    }
}

void Manager::back()
{
    auto lesson = current();
    if (!lesson || _step == 0) return;
    _step = std::min(_step, (int)lesson->steps.size()) - 1;
    begin_step();
    save_progress();
    _changed.emit();
}

Lesson const *Manager::unlocking_lesson(std::string const &friendly) const
{
    for (auto const &l : _lessons) {
        if (std::find(l.unlocks.begin(), l.unlocks.end(), friendly) != l.unlocks.end()) return &l;
    }
    return nullptr;
}

int Manager::lessons_until(Lesson const &lesson) const
{
    if (completed(lesson.id)) return 0;
    int n = 0;
    for (auto const &l : _lessons) {
        if (!completed(l.id)) ++n;
        if (l.id == lesson.id) break;
    }
    return n;
}

void Manager::notify_step_passed()
{
    auto lesson = current();
    if (!lesson || current_finished()) return;
    if (_passed_lesson == lesson->id && _passed_step == _step) return;
    _passed_lesson = lesson->id;
    _passed_step = _step;
    _step_passed.emit(_step);
}

Lesson const *Manager::next_lesson() const
{
    for (auto const &l : _lessons) {
        if (!completed(l.id) && available(l)) return &l;
    }
    return nullptr;
}

/// Copy the starter file into the profile folder (so the original stays clean) and open it.
/// keep_work: reopen the learner's working copy if there is one, instead of a fresh copy.
void Manager::open_setup_file(Lesson const &lesson, SPDesktop *desktop, bool keep_work)
{
    auto app = InkscapeApplication::instance();
    auto src_path = Glib::build_filename(data_dir(), lesson.setup);
    if (!app || !Glib::file_test(src_path, Glib::FILE_TEST_EXISTS)) {
        g_warning("Tutorial: starter file missing: %s", src_path.c_str());
        tlog("open drawing: starter file missing: " + src_path);
        return;
    }
    auto work_dir = IO::Resource::profile_path("tutorial-work");
    g_mkdir_with_parents(work_dir.c_str(), 0755);
    auto dst_path = work_copy_path(lesson);
    if (!keep_work || !Glib::file_test(dst_path, Glib::FILE_TEST_EXISTS)) {
        try {
            Gio::File::create_for_path(src_path)->copy(Gio::File::create_for_path(dst_path),
                                                       Gio::FILE_COPY_OVERWRITE);
        } catch (Glib::Error const &e) {
            g_warning("Tutorial: could not copy starter file: %s", e.what().c_str());
            tlog("open drawing: could not copy starter file: " + e.what());
            return;
        }
    }
    // Decide before opening: practice drawings are swapped out in the same window. Only a drawing
    // the learner saved to a file of their own is asked about.
    auto old = desktop->getDocument();
    bool replace = true;
    if (old && old->getDocumentFilename()) {
        std::string old_path = old->getDocumentFilename();
        bool practice = norm_path(old_path).rfind(norm_path(work_dir), 0) == 0; // one of our lesson copies
        if (!practice && !SelfTest::active()) {
            auto top = desktop->getToplevel();
            auto name = Glib::path_get_basename(old_path);
            Gtk::MessageDialog ask(old->isModifiedSinceSave()
                                       ? "\"" + name + "\" has changes that aren't saved."
                                       : "Open the lesson drawing in this window?",
                                   false, Gtk::MESSAGE_QUESTION, Gtk::BUTTONS_NONE, true);
            if (top) ask.set_transient_for(*top);
            ask.set_secondary_text(old->isModifiedSinceSave()
                                       ? "Keep your drawing open and use a new window for the lesson, or close it "
                                         "without saving and open the lesson here."
                                       : "\"" + name + "\" is saved, so nothing is lost if the lesson opens here.");
            ask.add_button("New window", Gtk::RESPONSE_NO);
            ask.add_button(old->isModifiedSinceSave() ? "Discard changes, open here" : "Open here",
                           Gtk::RESPONSE_YES);
            ask.set_default_response(old->isModifiedSinceSave() ? Gtk::RESPONSE_NO : Gtk::RESPONSE_YES);
            replace = ask.run() == Gtk::RESPONSE_YES;
        }
    }
    auto doc = app->document_open(Gio::File::create_for_path(dst_path));
    tlog("open drawing: " + dst_path + (doc ? "" : " FAILED to open") + (replace ? ", in this window" : ", in a new window"));
    if (!doc) return;
    app->create_window(doc, replace);
}

// ------------------------------------------------------------------ locks

ToolInfo const *Manager::tool_by_target(std::string const &kind, std::string const &target) const
{
    for (auto const &t : _tools) {
        if (t.kind == kind && t.target == target) return &t;
    }
    return nullptr;
}

ToolInfo const *Manager::tool_by_name(std::string const &name) const
{
    for (auto const &t : _tools) {
        if (t.name == name) return &t;
    }
    return nullptr;
}

bool Manager::unlocked(std::string const &friendly) const
{
    if (auto t = tool_by_name(friendly); t && t->always) {
        return true;
    }
    for (auto const &l : _lessons) {
        bool counts = completed(l.id) || l.id == _current; // the lesson you are on lends you its tools
        if (counts && std::find(l.unlocks.begin(), l.unlocks.end(), friendly) != l.unlocks.end()) {
            return true;
        }
    }
    return false;
}

std::string Manager::friendly_label(std::string const &friendly) const
{
    static std::map<std::string, std::string> const names = {
        {"select", "Select tool"},          {"rect", "Rectangle tool"},
        {"ellipse", "Ellipse tool"},        {"star", "Star tool"},
        {"node", "Node tool"},              {"text", "Text tool"},
        {"zoom", "Zoom tool"},              {"fill-and-stroke", "Fill and Stroke"},
        {"document-properties", "Document Properties"},
        {"transform-dialog", "Transform"},  {"layers", "Layers and Objects"},
        {"export", "Export"},               {"object-to-path", "Object to Path"},
        {"join-nodes", "Join Nodes"},       {"union", "Union"},
        {"difference", "Difference"},       {"combine", "Combine"},
        {"outset", "Outset"},               {"inset", "Inset"},
        {"dynamic-offset", "Dynamic Offset"},
        {"select-all-in-all-layers", "Select All in All Layers"},
    };
    auto it = names.find(friendly);
    return it != names.end() ? it->second : friendly;
}

std::string Manager::locked_message(std::string const &friendly, std::string const &fallback) const
{
    if (!friendly.empty()) {
        for (auto const &l : _lessons) {
            if (std::find(l.unlocks.begin(), l.unlocks.end(), friendly) != l.unlocks.end()) {
                return "Locked: " + friendly_label(friendly) + " unlocks in the lesson \"" + l.title +
                       "\". Open the Tutorial panel to carry on.";
            }
        }
    }
    return "Locked: " + fallback +
           " is not in the course yet. Untick \"Lock tools\" in the Tutorial panel to use it anyway.";
}

bool Manager::check_tool(Glib::ustring const &inkscape_tool, SPDesktop *desktop)
{
    if (!enabled() || inkscape_tool == "Select" || _demo_running) {
        return true; // Select is the fallback tool and must never be locked; demos may use any tool.
    }
    auto info = tool_by_target("tool", inkscape_tool.raw());
    if (info && unlocked(info->name)) {
        return true;
    }
    if (desktop) {
        desktop->messageStack()->flash(WARNING_MESSAGE,
                                       locked_message(info ? info->name : "", "the " + inkscape_tool.raw() + " tool"));
    }
    return false;
}

bool Manager::check_dialog(Glib::ustring const &dialog, SPDesktop *desktop)
{
    auto info = tool_by_target("dialog", dialog.raw());
    if (enabled() && info && !unlocked(info->name)) {
        if (desktop) {
            desktop->messageStack()->flash(WARNING_MESSAGE, locked_message(info->name, dialog.raw()));
        }
        return false;
    }
    // Dialogs outside the course (Preferences, the Tutorial panel itself...) are never locked.
    _dialogs_seen.insert(dialog.raw());
    return true;
}

void Manager::apply_command_locks()
{
    auto app = InkscapeApplication::instance();
    auto gtk = app ? app->gtk_app() : nullptr;
    if (!gtk) return;
    static bool watching = false;
    if (!watching) {
        // A new window registers its win.* actions after its widgets are built: re-apply once idle.
        watching = true;
        gtk->signal_window_added().connect([this](Gtk::Window *) {
            Glib::signal_idle().connect_once([this] { apply_command_locks(); });
        });
    }
    bool on = enabled() && !_demo_running;
    for (auto const &t : _tools) {
        if (t.kind != "command" || t.action.empty()) continue;
        auto dot = t.action.find('.');
        if (dot == std::string::npos) continue;
        auto scope = t.action.substr(0, dot);
        auto name = t.action.substr(dot + 1);
        bool allow = !on || unlocked(t.name);
        auto apply = [&](Glib::RefPtr<Gio::Action> const &action) {
            auto simple = Glib::RefPtr<Gio::SimpleAction>::cast_dynamic(action);
            if (simple && simple->get_enabled() != allow) simple->set_enabled(allow);
        };
        if (scope == "app") {
            apply(gtk->lookup_action(name));
        } else if (scope == "win") {
            for (auto w : gtk->get_windows()) {
                if (auto aw = dynamic_cast<Gtk::ApplicationWindow *>(w)) apply(aw->lookup_action(name));
            }
        }
    }
}

// ----------------------------------------------------------------- checks

std::vector<SPItem *> Manager::all_items(SPDocument *doc) const
{
    std::vector<SPItem *> out;
    if (!doc || !doc->getRoot()) return out;
    std::vector<SPObject *> stack = {doc->getRoot()};
    while (!stack.empty()) {
        auto obj = stack.back();
        stack.pop_back();
        for (auto &child : obj->children) {
            if (auto item = cast<SPItem>(&child)) {
                auto group = cast<SPGroup>(item);
                if (!group || !group->isLayer()) {
                    out.push_back(item);
                }
                if (group) {
                    stack.push_back(group);
                }
            }
        }
    }
    return out;
}

Result Manager::match_item(SPItem *item, std::vector<Arg> const &args, bool skip_counts) const
{
    std::vector<Arg const *> size_args;
    for (auto const &a : args) {
        if (skip_counts && is_count_key(a.key)) continue;
        if (!supported_item_key(a.key)) return Result::Unsupported;
        if (a.key == "type") {
            if (!type_matches(item, a.value)) return Result::Fail;
        } else if (a.key == "id") {
            if (!item->getId() || a.value != item->getId()) return Result::Fail;
        } else if (a.key == "fill" || a.key == "stroke") {
            if (!item->style) return Result::Fail;
            SPIPaint const &paint = a.key == "fill" ? static_cast<SPIPaint const &>(item->style->fill)
                                                   : static_cast<SPIPaint const &>(item->style->stroke);
            auto have = paint_string(paint);
            if (have != lower(a.value)) return Result::Fail;
        } else if (a.key == "role") {
            // Roles (body, hole) are for the pre-flight report; the size args do the matching.
        } else if (a.key == "closed") {
            auto pv = item_paths(item);
            if (!pv) return Result::Fail;
            bool all_closed = !pv->empty();
            for (auto const &path : *pv) all_closed = all_closed && path.closed();
            if (all_closed != (a.value == "true")) return Result::Fail;
        } else if (a.key == "font_weight") {
            if (!item->style) return Result::Fail;
            int w = item->style->font_weight.computed;
            if (w == SP_CSS_FONT_WEIGHT_NORMAL) w = 400;
            if (w == SP_CSS_FONT_WEIGHT_BOLD) w = 700;
            if (w < 0) return Result::Fail;
            if (!in_range(w, a)) return Result::Fail;
        } else if (a.key == "stroke_width_mm") {
            if (!item->style || item->style->stroke.isNone()) return Result::Fail;
            double w = px_to_mm(item->style->stroke_width.computed * item->i2doc_affine().descrim());
            if (!in_range(w, a)) return Result::Fail;
        } else {
            size_args.push_back(&a);
        }
    }
    if (size_args.empty()) return Result::Pass;
    // The W/H boxes show the visual box (with stroke) by default; accept either box.
    for (auto const &box : {item->documentVisualBounds(), item->documentGeometricBounds()}) {
        if (!box) continue;
        bool ok = true;
        for (auto a : size_args) {
            double v = px_to_mm(a->key == "width_mm" ? box->width() : box->height());
            ok = ok && in_range(v, *a);
        }
        if (ok) return Result::Pass;
    }
    return Result::Fail;
}

Result Manager::evaluate(Check const &c, SPDesktop *desktop)
{
    SPDocument *doc = desktop ? desktop->getDocument() : nullptr;
    if (!doc) return Result::Fail;

    if (c.name == "auto") {
        return Result::Manual;
    }
    if (c.name == "all") {
        std::vector<Result> rs;
        for (auto const &ch : c.children) rs.push_back(evaluate(ch, desktop));
        return combine_all(rs);
    }
    if (c.name == "any") {
        bool soft = false;
        for (auto const &ch : c.children) {
            auto r = evaluate(ch, desktop);
            if (r == Result::Pass) return Result::Pass;
            if (r != Result::Fail) soft = true;
        }
        return soft ? Result::Unsupported : Result::Fail;
    }
    if (c.name == "not") {
        auto r = c.children.empty() ? Result::Unsupported : evaluate(c.children.front(), desktop);
        return r == Result::Pass ? Result::Fail : r == Result::Fail ? Result::Pass : r;
    }
    if (c.name == "dialog_open") {
        auto info = tool_by_name(c.value);
        if (!info) return Result::Unsupported;
        if (_dialogs_seen.count(info->target)) return Result::Pass;
        if (auto container = desktop->getContainer(); container && container->get_dialog(info->target)) {
            return Result::Pass;
        }
        return UI::Dialog::DialogManager::singleton().find_floating_dialog(info->target) ? Result::Pass
                                                                                          : Result::Fail;
    }
    if (c.name == "tool_active") {
        auto info = tool_by_name(c.value);
        auto win = desktop->getInkscapeWindow();
        if (!info || !win) return Result::Unsupported;
        auto action = Glib::RefPtr<Gio::SimpleAction>::cast_dynamic(win->lookup_action("tool-switch"));
        if (!action) return Result::Unsupported;
        Glib::ustring state;
        action->get_state(state);
        return state.raw() == info->target ? Result::Pass : Result::Fail;
    }
    if (c.name == "doc") {
        for (auto const &a : c.args) {
            if (a.key == "units") {
                auto nv = doc->getNamedView();
                auto unit = nv ? nv->getDisplayUnit() : nullptr;
                if (!unit || unit->abbr.raw() != a.value) return Result::Fail;
            } else if (a.key == "width_mm") {
                if (!in_range(doc->getWidth().value("mm"), a)) return Result::Fail;
            } else if (a.key == "height_mm") {
                if (!in_range(doc->getHeight().value("mm"), a)) return Result::Fail;
            } else {
                return Result::Unsupported;
            }
        }
        return Result::Pass;
    }
    if (c.name == "no" && c.args.size() == 1 && c.args[0].key == "overlapping_cut_paths") {
        return cut_paths_overlap(doc) ? Result::Fail : Result::Pass;
    }
    if (c.name == "object" || c.name == "count" || c.name == "no") {
        for (auto const &a : c.args) {
            if (!is_count_key(a.key) && !supported_item_key(a.key)) return Result::Unsupported;
        }
        int n = 0;
        for (auto item : all_items(doc)) {
            if (match_item(item, c.args, true) == Result::Pass) ++n;
        }
        if (c.name == "object") return n > 0 ? Result::Pass : Result::Fail;
        if (c.name == "no") return n == 0 ? Result::Pass : Result::Fail;
        for (auto const &a : c.args) {
            if (!is_count_key(a.key)) continue;
            Arg bound;
            (a.key == "min" ? bound.min : a.key == "max" ? bound.max : bound.equals) = a.value;
            bound.tol = "0";
            if (!in_range(n, bound)) return Result::Fail;
        }
        return Result::Pass;
    }
    if (c.name == "selected") {
        auto sel = desktop->getSelection();
        if (!sel) return Result::Fail;
        auto range = sel->items();
        std::vector<SPItem *> items(range.begin(), range.end());
        if (items.empty()) return Result::Fail;
        for (auto const &a : c.args) {
            if (a.key == "count") {
                if ((int)items.size() != (int)num(a.value)) return Result::Fail;
            } else if (a.key == "id") {
                auto obj = doc->getObjectById(a.value);
                if (!obj || !sel->includes(obj)) return Result::Fail;
            } else if (a.key == "type") {
                for (auto item : items) {
                    if (!type_matches(item, a.value)) return Result::Fail;
                }
            } else {
                return Result::Unsupported;
            }
        }
        return Result::Pass;
    }
    if (c.name == "layer") {
        // names_in_order: every name must be a layer, in this order (either direction).
        std::vector<std::string> want, have;
        for (auto const &a : c.args) {
            if (a.key != "names_in_order") return Result::Unsupported;
            for (auto const &n : split_list(a.value)) want.push_back(n);
        }
        for (auto &child : doc->getRoot()->children) {
            auto group = cast<SPGroup>(&child);
            if (group && group->isLayer()) have.push_back(group->label() ? group->label() : group->defaultLabel());
        }
        auto in_order = [&](std::vector<std::string> const &order) {
            size_t i = 0;
            for (auto const &h : order) {
                if (i < want.size() && h == want[i]) ++i;
            }
            return i == want.size();
        };
        std::vector<std::string> reversed(have.rbegin(), have.rend());
        return (in_order(have) || in_order(reversed)) ? Result::Pass : Result::Fail;
    }
    if (c.name == "selected_nodes") {
        auto nt = dynamic_cast<UI::Tools::NodeTool *>(desktop->getTool());
        if (!nt || !nt->_selected_nodes) return Result::Fail;
        int n = nt->_selected_nodes->size();
        for (auto const &a : c.args) {
            if (a.key == "count") {
                if (n != (int)num(a.value)) return Result::Fail;
            } else if (is_count_key(a.key)) {
                Arg bound;
                (a.key == "min" ? bound.min : a.key == "max" ? bound.max : bound.equals) = a.value;
                bound.tol = "0";
                if (!in_range(n, bound)) return Result::Fail;
            } else {
                return Result::Unsupported;
            }
        }
        return n > 0 ? Result::Pass : Result::Fail;
    }
    if (c.name == "path") {
        SPItem *item = nullptr;
        for (auto const &a : c.args) {
            if (a.key == "id") item = cast<SPItem>(doc->getObjectById(a.value));
        }
        if (!item) {
            // No id (or the id changed after a path operation): use the selected path.
            auto sel = desktop->getSelection();
            item = sel ? sel->singleItem() : nullptr;
        }
        std::optional<Geom::PathVector> pv;
        if (item) pv = item_paths(item);
        if (!pv) return Result::Fail;
        for (auto const &a : c.args) {
            if (a.key == "id") continue;
            if (a.key == "closed") {
                bool all_closed = !pv->empty();
                for (auto const &path : *pv) all_closed = all_closed && path.closed();
                if (all_closed != (a.value == "true")) return Result::Fail;
            } else if (a.key == "subpaths") {
                if ((int)pv->size() != (int)num(a.value)) return Result::Fail;
            } else if (a.key == "self_intersect") {
                bool crosses = false;
                for (auto const &path : *pv) crosses = crosses || !path.intersectSelf().empty();
                if (crosses != (a.value == "true")) return Result::Fail;
            } else {
                return Result::Unsupported;
            }
        }
        return Result::Pass;
    }
    if (c.name == "all_objects") {
        auto page = doc->preferredBounds();
        std::vector<SPItem *> leaves;
        for (auto item : all_items(doc)) {
            if (!is<SPGroup>(item)) leaves.push_back(item);
        }
        if (leaves.empty()) return Result::Fail;
        for (auto const &a : c.args) {
            bool want = a.value == "true";
            if (a.key == "inside_page") {
                for (auto item : leaves) {
                    auto box = item->documentVisualBounds();
                    bool inside = false;
                    if (box && page) {
                        auto slack = *page;
                        slack.expandBy(0.5);
                        inside = slack.contains(*box);
                    }
                    if (!inside && want) return Result::Fail;
                }
            } else if (a.key == "visible") {
                for (auto item : leaves) {
                    if (hidden_with_ancestors(item) == want) return Result::Fail;
                }
            } else if (a.key == "locked") {
                for (auto item : leaves) {
                    if (item->isLocked() != want) return Result::Fail;
                }
            } else if (a.key == "min_size_mm") {
                for (auto item : leaves) {
                    auto box = item->documentVisualBounds();
                    if (box && px_to_mm(std::max(box->width(), box->height())) < num(a.value)) return Result::Fail;
                }
            } else if (a.key == "unique_geometry") {
                for (size_t i = 0; i < leaves.size(); ++i) {
                    for (size_t j = i + 1; j < leaves.size(); ++j) {
                        if (same_geometry(leaves[i], leaves[j]) == want) return Result::Fail;
                    }
                }
            } else {
                return Result::Unsupported;
            }
        }
        return Result::Pass;
    }
    if (c.name == "command_used") {
        if (c.value == "select-all-in-all-layers") {
            // Detected by its effect: everything in every layer is selected.
            auto sel = desktop->getSelection();
            if (!sel || sel->size() == 0) return Result::Fail;
            for (auto item : all_items(doc)) {
                // Select All in All Layers skips hidden and locked objects by default.
                if (is<SPGroup>(item) || hidden_with_ancestors(item) || item->isLocked()) continue;
                if (!sel->includes(item, true)) return Result::Fail;
            }
            return Result::Pass;
        }
        return Result::Unsupported;
    }
    if (c.name == "exported") {
        // A file saved (Save As / Save a Copy) since this step began, of the right type and folder.
        if (_saved_since_step.empty()) return Result::Fail;
        std::string norm = _saved_since_step;
        std::replace(norm.begin(), norm.end(), '\\', '/');
        for (auto const &a : c.args) {
            if (a.key == "format") {
                auto dot = norm.rfind('.');
                if (dot == std::string::npos || lower(norm.substr(dot + 1)) != lower(a.value)) return Result::Fail;
            } else if (a.key == "path_pattern") {
                if (!g_pattern_match_simple(lower(a.value).c_str(), lower(norm).c_str())) return Result::Fail;
            } else {
                return Result::Unsupported;
            }
        }
        return Result::Pass;
    }
    // pref: not built yet.
    return Result::Unsupported;
}

void Manager::begin_step()
{
    _dialogs_seen.clear();
    _saved_since_step.clear();
}

void Manager::note_saved(std::string const &path)
{
    _saved_since_step = path;
}

Result Manager::tick(SPDesktop *desktop)
{
    auto lesson = current();
    if (!lesson || current_finished() || _demo_running || !desktop) {
        return Result::Fail;
    }
    // The panel shows the tick and lights up Next; the learner moves on themselves.
    return evaluate(lesson->steps[_step].check, desktop);
}

// ------------------------------------------------------------------ demos

bool Manager::run_demo(std::string const &demo, SPDesktop *desktop)
{
    // "set <id> <css-property> <value>", "tool <name>", "select <id>", joined with ";".
    // Ring, ghost cursor and controls are drawn by tutorial/canvas-layer; the drawing is restored after.
    if (!desktop || _demo_running) {
        return false;
    }
    return DemoRunner::get().start(demo, desktop);
}

void Manager::set_demo_running(bool on)
{
    if (_demo_running == on) return;
    _demo_running = on;
    _changed.emit();
}

} // namespace Inkscape::Tutorial
