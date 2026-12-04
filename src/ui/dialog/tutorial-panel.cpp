// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial panel. See tutorial-panel.h.
 */

#include "ui/dialog/tutorial-panel.h"

#include <cmath>
#include <regex>

#include <gdkmm/screen.h>
#include <glibmm/main.h>
#include <glibmm/markup.h>
#include <gtkmm/cssprovider.h>
#include <gtkmm/messagedialog.h>
#include <gtkmm/stylecontext.h>

#include "desktop.h"
#include "inkscape-application.h"
#include "preferences.h"
#include "tutorial/self-test.h"
#include "tutorial/tutorial-manager.h"
#include "ui/pack.h"

namespace Inkscape::UI::Dialog {

using Tutorial::Manager;
using Tutorial::Result;

namespace {

// Tokens from pen.dev/tmr-inkscape-trainer.pen. Order: light, dark.
struct Tokens
{
    char const *surface, *muted, *ink, *text2, *text3, *border, *teal, *tealtint, *cobalt, *amber, *ambertint,
        *primary_bg, *primary_fg;
};
constexpr Tokens LIGHT = {"#FFFFFF", "#F0F0EE", "#1A1A1A", "#5E5E5E", "#8C8C8C", "#E3E3E1", "#0E7C70",
                          "#E1F3F0", "#2350C4", "#B36A00", "#FDF0DC", "#1A1A1A", "#EBCA02"};
constexpr Tokens DARK = {"#1E1E1E", "#262626", "#F2F2F2", "#A9A9A9", "#7A7A7A", "#333333", "#33B8A8",
                         "#0F2F2B", "#6B8EF2", "#F0A83C", "#3A2808", "#EBCA02", "#1A1A1A"};

std::string build_css(Tokens const &t)
{
    // clang-format off
    std::string css = R"(
.tmr-panel { background-color: @surface; font-size: 11.5pt; }
.tmr-header { background-color: #1A1A1A; padding: 14px 18px 12px 18px; }
.tmr-eyebrow { color: #EBCA02; font-weight: 700; font-size: 10.4pt; letter-spacing: 1px; }
.tmr-title { color: #F2F2F2; font-family: "Archivo", sans-serif; font-weight: 700; font-size: 16.9pt; }
.tmr-map { color: #F2F2F2; background-image: none; background-color: transparent; border: none; box-shadow: none; padding: 0 4px; min-height: 0; }
.tmr-seg { background-color: #3C3C3C; min-height: 4px; border-radius: 2px; }
.tmr-seg-on { background-color: #EBCA02; }
.tmr-meta { color: #A9A9A9; font-size: 10.4pt; }
.tmr-body { padding: 18px; }
.tmr-text { color: @ink; }
.tmr-num { background-color: @cobalt; color: #FFFFFF; border-radius: 11px; min-width: 22px; min-height: 22px; font-weight: 700; }
.tmr-num-done { background-color: @teal; }
.tmr-step-title { color: @ink; font-weight: 700; font-size: 14.3pt; }
.tmr-outline { background-image: none; background-color: @surface; color: @ink; border: 1px solid @ink; border-radius: 6px; min-height: 34px; font-weight: 700; box-shadow: none; }
.tmr-outline:disabled { border-color: @border; color: @text3; }
.tmr-soft { border-color: @border; }
.tmr-hintcard { background-color: @ambertint; border-radius: 6px; padding: 12px; }
.tmr-hint-title { color: @amber; font-weight: 700; font-size: 11.7pt; }
.tmr-link { color: @amber; font-weight: 700; background-image: none; background-color: transparent; border: none; box-shadow: none; padding: 0; min-height: 0; }
.tmr-recap { background-color: @tealtint; border-radius: 6px; padding: 12px; }
.tmr-recap-title { color: @teal; font-weight: 700; font-size: 11.7pt; }
.tmr-section { color: @text3; font-size: 10.4pt; font-weight: 700; letter-spacing: 1px; }
.tmr-row-done { color: @teal; }
.tmr-row-current { color: @cobalt; font-weight: 700; }
.tmr-row-future { color: @text3; }
.tmr-footer { background-color: @surface; border-top: 1px solid @border; padding: 12px 18px; }
.tmr-status { color: @text2; }
.tmr-status-done { color: @teal; font-weight: 700; }
.tmr-primary { background-image: none; background-color: @primary_bg; color: @primary_fg; border: none; border-radius: 6px; min-height: 36px; font-weight: 700; box-shadow: none; }
.tmr-primary:disabled { background-color: @muted; color: @text3; }
.tmr-card { background-image: none; background-color: @surface; border: 1px solid @border; border-radius: 10px; padding: 10px 14px; box-shadow: none; }
.tmr-card:hover { border-color: @ink; }
.tmr-card-title { color: @ink; font-weight: 700; }
.tmr-tag-done { color: @teal; font-weight: 700; font-size: 10.4pt; }
.tmr-tag-ready { color: @ink; font-weight: 700; font-size: 10.4pt; }
.tmr-tag-locked { color: @text3; font-weight: 700; font-size: 10.4pt; }
.tmr-settings { padding-top: 8px; }
.tmr-small { color: @text3; font-size: 10.4pt; }
)";
    // clang-format on
    std::pair<char const *, char const *> const map[] = {
        {"@surface", t.surface}, {"@muted", t.muted},       {"@ink", t.ink},           {"@text2", t.text2},
        {"@text3", t.text3},     {"@border", t.border},     {"@tealtint", t.tealtint}, {"@teal", t.teal},
        {"@cobalt", t.cobalt},   {"@ambertint", t.ambertint}, {"@amber", t.amber},
        {"@primary_bg", t.primary_bg}, {"@primary_fg", t.primary_fg}};
    for (auto const &[key, val] : map) {
        css = std::regex_replace(css, std::regex(key + std::string("\\b")), val);
    }
    return css;
}

void cls(Gtk::Widget &w, char const *name)
{
    w.get_style_context()->add_class(name);
}

Gtk::Label &wrap(Gtk::Label &l, char const *css_class = nullptr)
{
    l.set_line_wrap(true);
    l.set_xalign(0.0);
    l.set_max_width_chars(34);
    if (css_class) cls(l, css_class);
    return l;
}

void clear(Gtk::Box &box)
{
    for (auto child : box.get_children()) {
        box.remove(*child); // children are managed, so removing frees them
    }
}

std::string strip_markup(std::string const &s)
{
    return std::regex_replace(s, std::regex("<[^>]*>"), "");
}

/// First sentence as the bold title, the rest as body (only when the first sentence has no markup).
std::pair<std::string, std::string> split_say(std::string const &say)
{
    // Lessons put the outcome on the first line and the how-to on the lines below.
    auto nl = say.find('\n');
    if (nl != std::string::npos && say.substr(0, nl).find('<') == std::string::npos) {
        return {say.substr(0, nl), say.substr(nl + 1)};
    }
    auto dot = say.find(". ");
    if (dot != std::string::npos && say.substr(0, dot).find('<') == std::string::npos) {
        return {say.substr(0, dot + 1), say.substr(dot + 2)};
    }
    return {say, ""};
}

std::string step_name(std::string const &say)
{
    auto plain = strip_markup(split_say(say).first);
    if (!plain.empty() && plain.back() == '.') plain.pop_back();
    return plain;
}

} // namespace

/// The desktop the learner is working in. A lesson's starter file can open in a new window,
/// so prefer the active desktop over the one this panel happens to be docked in.
SPDesktop *TutorialPanel::work_desktop() const
{
    if (auto app = InkscapeApplication::instance()) {
        if (auto dt = app->get_active_desktop()) return dt;
    }
    return getDesktop();
}

TutorialPanel::TutorialPanel()
    : DialogBase("/dialogs/tutorial", "Tutorial")
{
    // One provider for the whole app, reloaded when the learner switches light/dark.
    static Glib::RefPtr<Gtk::CssProvider> css;
    static std::unique_ptr<Preferences::PreferencesObserver> dark_observer;
    if (!css) {
        css = Gtk::CssProvider::create();
        auto reload = [] {
            bool dark = Preferences::get()->getBool("/theme/preferDarkTheme", false);
            try {
                css->load_from_data(build_css(dark ? DARK : LIGHT));
            } catch (Glib::Error const &e) {
                g_warning("Tutorial panel CSS: %s", e.what().c_str());
            }
        };
        reload();
        Gtk::StyleContext::add_provider_for_screen(Gdk::Screen::get_default(), css,
                                                   GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
        dark_observer = Preferences::get()->createObserver("/theme/preferDarkTheme", reload);
    }
    cls(*this, "tmr-panel");

    // ---- Header
    cls(_header, "tmr-header");
    _header.set_spacing(6);
    _eyebrow.set_xalign(0.0);
    cls(_eyebrow, "tmr-eyebrow");
    _map_btn.set_label("▦ Map");
    _map_btn.set_tooltip_text("All lessons");
    cls(_map_btn, "tmr-map");
    _map_btn.signal_clicked().connect([] { Manager::get().leave(); });
    UI::pack_start(_eyebrow_row, _eyebrow, true, true);
    UI::pack_end(_eyebrow_row, _map_btn, false, false);
    wrap(_title, "tmr-title");
    _progress.set_spacing(4);
    _progress.set_margin_top(4);
    cls(_step_count, "tmr-meta");
    cls(_time_left, "tmr-meta");
    UI::pack_start(_meta_row, _step_count, false, false);
    UI::pack_end(_meta_row, _time_left, true, false); // expand: UI::pack_end only right-aligns into spare space
    for (auto w : std::vector<Gtk::Widget *>{&_eyebrow_row, &_title, &_progress, &_meta_row}) {
        UI::pack_start(_header, *w, false, true); // fill the width so pack_end lands on the right
    }
    UI::pack_start(*this, _header, false, false);

    // ---- Lesson list page
    _list.set_spacing(8);
    cls(_list, "tmr-body");
    _list_scroll.add(_list);
    _list_scroll.set_policy(Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC);
    _stack.add(_list_scroll, "list");

    // ---- Lesson page
    cls(_body, "tmr-body");
    _body.set_spacing(12);
    wrap(_intro, "tmr-text");
    _step_num.set_valign(Gtk::ALIGN_START);
    cls(_step_num, "tmr-num");
    wrap(_step_title, "tmr-step-title");
    wrap(_step_body, "tmr-text");
    _step_texts.set_spacing(4);
    UI::pack_start(_step_texts, _step_title, false, false);
    UI::pack_start(_step_texts, _step_body, false, false);
    _step_row.set_spacing(10);
    UI::pack_start(_step_row, _step_num, false, false);
    UI::pack_start(_step_row, _step_texts, true, true);

    _demo_btn.set_label("▶ Show me");
    cls(_demo_btn, "tmr-outline");
    _hint_btn.set_label("Hint");
    cls(_hint_btn, "tmr-outline");
    cls(_hint_btn, "tmr-soft");
    _demo_btn.signal_clicked().connect(sigc::mem_fun(*this, &TutorialPanel::on_demo));
    _hint_btn.signal_clicked().connect(sigc::mem_fun(*this, &TutorialPanel::on_hint));
    _continue_btn.set_label("Continue \u2192");
    cls(_continue_btn, "tmr-outline");
    _continue_btn.signal_clicked().connect([] { Manager::get().advance(); });
    _actions.set_spacing(8);
    _actions.set_homogeneous(true);
    UI::pack_start(_actions, _demo_btn, true, true);
    UI::pack_start(_actions, _hint_btn, true, true);
    UI::pack_start(_actions, _continue_btn, true, true);

    cls(_hint_card, "tmr-hintcard");
    _hint_card.set_spacing(6);
    _hint_title.set_xalign(0.0);
    cls(_hint_title, "tmr-hint-title");
    wrap(_hint_text, "tmr-text");
    cls(_more_hint_btn, "tmr-link");
    _more_hint_btn.set_halign(Gtk::ALIGN_START);
    _more_hint_btn.signal_clicked().connect(sigc::mem_fun(*this, &TutorialPanel::on_hint));
    UI::pack_start(_hint_card, _hint_title, false, false);
    UI::pack_start(_hint_card, _hint_text, false, false);
    UI::pack_start(_hint_card, _more_hint_btn, false, false);

    cls(_recap_card, "tmr-recap");
    _recap_card.set_spacing(6);
    _recap_title.set_text("WHAT YOU JUST LEARNED");
    _recap_title.set_xalign(0.0);
    cls(_recap_title, "tmr-recap-title");
    wrap(_recap_text, "tmr-text");
    wrap(_unlocked, "tmr-text");
    UI::pack_start(_recap_card, _recap_title, false, false);
    UI::pack_start(_recap_card, _recap_text, false, false);
    UI::pack_start(_recap_card, _unlocked, false, false);

    _steps_heading.set_text("STEPS");
    _steps_heading.set_xalign(0.0);
    cls(_steps_heading, "tmr-section");
    _steps.set_spacing(6);

    // Overview of the lesson at the top; then the steps as one list, with the current step
    // opened up in place (its instructions, Show me / Hint and the hint card).
    _steps_after.set_spacing(6);
    _step_row.set_margin_start(2);
    // Shown when this window does not hold the lesson drawing (closed, or a new window).
    _drawing_btn.set_label("This window doesn't have the lesson drawing. Open it");
    cls(_drawing_btn, "tmr-link");
    _drawing_btn.set_halign(Gtk::ALIGN_START);
    _drawing_btn.signal_clicked().connect([this] { Manager::get().show_lesson_drawing(getDesktop()); });
    for (auto w : std::vector<Gtk::Widget *>{&_intro, &_recap_card, &_steps_heading, &_steps, &_drawing_btn,
                                             &_step_row, &_actions, &_hint_card, &_steps_after}) {
        UI::pack_start(_body, *w, false, false);
    }
    _lesson_scroll.add(_body);
    _lesson_scroll.set_policy(Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC);
    _stack.add(_lesson_scroll, "lesson");
    UI::pack_start(*this, _stack, true, true);

    // ---- Footer
    cls(_footer, "tmr-footer");
    _footer.set_spacing(10);
    _status_row.set_spacing(8);
    UI::pack_start(_status_row, _status_icon, false, false);
    wrap(_status);
    UI::pack_start(_status_row, _status, true, true);
    _back_btn.set_label("← Back");
    cls(_back_btn, "tmr-outline");
    _back_btn.signal_clicked().connect([] { Manager::get().back(); });
    cls(_next_btn, "tmr-primary");
    _next_btn.signal_clicked().connect(sigc::mem_fun(*this, &TutorialPanel::on_next));
    _nav.set_spacing(8);
    UI::pack_start(_nav, _back_btn, false, false);
    UI::pack_start(_nav, _next_btn, true, true);

    _lock_toggle.set_label("Tutorial mode (lock tools I haven't learned)");
    _lock_toggle.set_tooltip_text("Untick to use every Inkscape tool freely (for staff and experienced users).");
    _lock_toggle.signal_toggled().connect([this] {
        if (_lock_toggle.get_active() != Manager::get().enabled()) Manager::get().set_enabled(_lock_toggle.get_active());
    });
    _reset_btn.set_label("Reset");
    _reset_btn.set_tooltip_text("Reset all tutorial progress");
    cls(_reset_btn, "tmr-link");
    _reset_btn.signal_clicked().connect([this] {
        auto toplevel = dynamic_cast<Gtk::Window *>(get_toplevel());
        Gtk::MessageDialog ask("Reset all tutorial progress?", false, Gtk::MESSAGE_QUESTION, Gtk::BUTTONS_OK_CANCEL,
                               true);
        if (toplevel) ask.set_transient_for(*toplevel);
        ask.set_secondary_text("Every lesson goes back to not started and the tools lock again.");
        if (ask.run() == Gtk::RESPONSE_OK) {
            Manager::get().reset_progress();
        }
    });
    cls(_settings, "tmr-settings");
    cls(_lock_toggle, "tmr-small");
    UI::pack_start(_settings, _lock_toggle, true, true);
    UI::pack_end(_settings, _reset_btn, false, false);

    UI::pack_start(_footer, _status_row, false, false);
    UI::pack_start(_footer, _nav, false, false);
    UI::pack_start(_footer, _settings, false, false);
    UI::pack_end(*this, _footer, false, false);

    _changed = Manager::get().signal_changed().connect(sigc::mem_fun(*this, &TutorialPanel::rebuild));
    _tick = Glib::signal_timeout().connect(sigc::mem_fun(*this, &TutorialPanel::on_tick), 400);

    show_all_children();
    // The dock calls show_all() when the panel is (re)attached. Without this, parts hidden for
    // the current state (empty hint box, number badge, Show me without a demo...) reappear empty.
    for (auto w : std::vector<Gtk::Widget *>{&_intro, &_step_row, &_step_body, &_actions, &_demo_btn,
                                             &_hint_btn, &_continue_btn, &_hint_card, &_more_hint_btn,
                                             &_recap_card, &_unlocked, &_map_btn, &_back_btn, &_next_btn,
                                             &_drawing_btn}) {
        w->set_no_show_all(true);
    }
    Tutorial::SelfTest::maybe_start(); // only when TMR_SELFTEST is set
    // A lesson left half done: bring its drawing back into this window. Every window gets a panel,
    // so this also covers a second launch of the app (which opens a blank window in the running one)
    // and a drawing that was closed. Manager::resume() leaves it alone when it is already open.
    if (!Tutorial::SelfTest::active()) {
        static bool first_window = true;
        bool first = first_window;
        first_window = false;
        _resume_idle = Glib::signal_idle().connect([this, first] {
            Manager::get().resume(work_desktop(), first);
            return false;
        });
    }
    _continue_btn.hide();
    rebuild();
}

TutorialPanel::~TutorialPanel()
{
    _tick.disconnect();
    _resume_idle.disconnect();
    _auto_next.disconnect();
    _changed.disconnect();
}

void TutorialPanel::rebuild()
{
    _lock_toggle.set_active(Manager::get().enabled());
    if (Manager::get().current()) {
        show_lesson();
    } else {
        show_list();
    }
}

void TutorialPanel::set_status(bool done, Glib::ustring const &text)
{
    _status_icon.set_markup(done ? "<span foreground='#0E7C70' size='large'>✔</span>"
                                 : "<span size='large'>◌</span>");
    _status.set_text(text);
    auto ctx = _status.get_style_context();
    ctx->remove_class(done ? "tmr-status" : "tmr-status-done");
    ctx->add_class(done ? "tmr-status-done" : "tmr-status");
}

// ------------------------------------------------------------- lesson list

void TutorialPanel::show_list()
{
    auto &m = Manager::get();
    int done = 0;
    for (auto const &l : m.lessons()) done += m.completed(l.id) ? 1 : 0;

    _eyebrow.set_text("TMR · YOUR COURSE");
    _title.set_text(m.load_error().empty() ? "Pick a lesson" : "Lessons could not load");
    _map_btn.hide();
    clear(_progress);
    _step_count.set_text(std::to_string(done) + " of " + std::to_string(m.lessons().size()) + " lessons done");
    _time_left.set_text("");

    clear(_list);
    if (!m.load_error().empty()) {
        auto err = Gtk::make_managed<Gtk::Label>(m.load_error());
        wrap(*err, "tmr-text");
        UI::pack_start(_list, *err, false, false);
    }
    std::string module;
    for (auto const &l : m.lessons()) {
        if (l.module != module) {
            module = l.module;
            auto head = Gtk::make_managed<Gtk::Label>(l.module + " · " + l.module_title);
            head->set_xalign(0.0);
            head->set_margin_top(6);
            cls(*head, "tmr-section");
            UI::pack_start(_list, *head, false, false);
        }
        bool is_done = m.completed(l.id);
        bool open = m.available(l);
        // Always icon + word, never colour alone.
        auto tag = Gtk::make_managed<Gtk::Label>(is_done ? "✔ DONE" : open ? "▶ READY TO START" : "\U0001F512 LOCKED");
        tag->set_xalign(0.0);
        cls(*tag, is_done ? "tmr-tag-done" : open ? "tmr-tag-ready" : "tmr-tag-locked");
        auto title = Gtk::make_managed<Gtk::Label>(l.title);
        wrap(*title, "tmr-card-title");
        auto mins = Gtk::make_managed<Gtk::Label>(std::to_string(l.minutes) + " min · " +
                                                  std::to_string(l.steps.size()) + " steps");
        mins->set_xalign(0.0);
        cls(*mins, "tmr-small");
        auto box = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_VERTICAL, 3);
        UI::pack_start(*box, *tag, false, false);
        UI::pack_start(*box, *title, false, false);
        UI::pack_start(*box, *mins, false, false);
        auto card = Gtk::make_managed<Gtk::Button>();
        card->add(*box);
        cls(*card, "tmr-card");
        card->set_sensitive(open);
        if (!open) card->set_tooltip_text("Finish the lesson before this one to unlock it.");
        auto id = l.id;
        card->signal_clicked().connect([this, id] { Manager::get().start(id, work_desktop()); });
        UI::pack_start(_list, *card, false, false);
    }
    _list.show_all();

    set_status(false, done == (int)m.lessons().size() && done ? "Every lesson done. Brilliant!" : "Choose a lesson to start.");
    _back_btn.hide();
    if (auto next = m.next_lesson()) {
        _next_btn.set_label("Start: " + next->title + " →");
        _next_btn.set_sensitive(true);
        _next_btn.show();
    } else {
        _next_btn.hide();
    }
    _stack.set_visible_child("list");
    _shown_lesson.clear();
    _shown_step = -1;
}

// ------------------------------------------------------------ lesson page

void TutorialPanel::fill_step_list()
{
    auto &m = Manager::get();
    auto lesson = m.current();
    clear(_steps);
    clear(_steps_after);
    bool finished = m.current_finished();
    for (int i = 0; i < (int)lesson->steps.size(); ++i) {
        if (i == m.current_step() && !finished) continue; // shown opened up by _step_row
        bool done = i < m.current_step() || finished;
        auto row = Gtk::make_managed<Gtk::Label>(std::string(done ? "\u2714  " : "\u25CB  ") +
                                                 step_name(lesson->steps[i].say));
        wrap(*row, done ? "tmr-row-done" : "tmr-row-future");
        UI::pack_start(i < m.current_step() || finished ? _steps : _steps_after, *row, false, false);
    }
    _steps.show_all();
    _steps_after.show_all();
}

void TutorialPanel::update_hint_card()
{
    auto &m = Manager::get();
    auto lesson = m.current();
    if (!lesson || m.current_finished()) return;
    auto const &hints = lesson->steps[m.current_step()].hints;
    int total = hints.size();
    std::string dots;
    for (int i = 0; i < total; ++i) dots += i < _hints_shown ? "●" : "○";
    _hint_btn.set_label("Hint  " + dots);
    _hint_btn.set_visible(total > 0);
    _hint_btn.set_sensitive(_hints_shown < total);
    if (_hints_shown == 0) {
        _hint_card.hide();
        return;
    }
    _hint_title.set_text("HINT " + std::to_string(_hints_shown) + " OF " + std::to_string(total));
    std::string text;
    for (int i = 0; i < _hints_shown; ++i) text += (i ? "\n" : "") + hints[i];
    _hint_text.set_text(text);
    _more_hint_btn.set_label("Still stuck? Show hint " + std::to_string(_hints_shown + 1));
    _more_hint_btn.set_visible(_hints_shown < total);
    _hint_card.show();
}

void TutorialPanel::show_lesson()
{
    auto &m = Manager::get();
    auto lesson = m.current();
    if (!lesson) return;
    int step = m.current_step();
    int total = lesson->steps.size();
    bool finished = m.current_finished();
    if (_shown_lesson != lesson->id || _shown_step != step) {
        _hints_shown = 0;
        _step_ok = false;
    }
    _shown_lesson = lesson->id;
    _shown_step = step;

    // Header
    std::string module = lesson->module + " · " + lesson->module_title;
    for (auto &ch : module) ch = g_ascii_toupper(ch);
    _eyebrow.set_text(module);
    _title.set_text(lesson->title);
    _map_btn.show();
    clear(_progress);
    for (int i = 0; i < total; ++i) {
        auto seg = Gtk::make_managed<Gtk::Box>();
        cls(*seg, "tmr-seg");
        if (i < step || finished) cls(*seg, "tmr-seg-on");
        UI::pack_start(_progress, *seg, true, true);
    }
    _progress.show_all();
    _step_count.set_text(finished ? "Lesson complete" : "Step " + std::to_string(step + 1) + " of " + std::to_string(total));
    int left = finished ? 0 : (int)std::ceil(lesson->minutes * double(total - step) / std::max(total, 1));
    _time_left.set_text(left > 0 ? "About " + std::to_string(left) + " min left" : "");

    // Overview: what the lesson is about and what it unlocks. Always shown; the steps say what to do.
    std::string overview = lesson->intro;
    std::string unlock_names;
    for (auto const &u : lesson->unlocks) unlock_names += (unlock_names.empty() ? "" : ", ") + m.friendly_label(u);
    if (!unlock_names.empty() && !finished) {
        overview += "\n\n<b>This lesson unlocks:</b> " + Glib::Markup::escape_text(unlock_names);
    }
    _intro.set_markup(overview);
    _intro.set_visible(!overview.empty() && !finished);
    _back_btn.show();
    _back_btn.set_sensitive(step > 0);

    if (finished) {
        _step_row.hide();
        _actions.hide();
        _hint_card.hide();
        _continue_btn.hide();
        _recap_text.set_markup(lesson->recap);
        std::string unlocked;
        for (auto const &u : lesson->unlocks) unlocked += (unlocked.empty() ? "" : ", ") + m.friendly_label(u);
        _unlocked.set_markup(unlocked.empty() ? "" : "<b>Unlocked:</b> " + Glib::Markup::escape_text(unlocked));
        _unlocked.set_visible(!unlocked.empty());
        _recap_card.show();
        set_status(true, "Lesson done. Nice one!");
        auto next = m.next_lesson();
        _next_btn.set_label(next ? "Next lesson: " + next->title + " →" : "Back to lessons");
        _next_btn.set_sensitive(true);
        _next_btn.show();
    } else {
        auto const &s = lesson->steps[step];
        auto [title, body] = split_say(s.say);
        _step_num.set_text(std::to_string(step + 1));
        _step_title.set_markup(title);
        _step_body.set_markup(body);
        _step_body.set_visible(!body.empty());
        _step_row.show();
        _recap_card.hide();
        _actions.show();
        _demo_btn.set_visible(!s.demos.empty());
        _demo_btn.set_sensitive(!m.demo_running());
        update_hint_card();
        _actions.set_visible(!s.demos.empty() || !s.hints.empty());
        _continue_btn.hide();
        _next_btn.hide(); // the big button is only for moving between lessons
        on_tick();
    }
    fill_step_list();
    _stack.set_visible_child("lesson");
}

bool TutorialPanel::on_tick()
{
    auto &m = Manager::get();
    auto lesson = m.current();
    if (!lesson || m.current_finished()) {
        return true;
    }
    _drawing_btn.set_visible(!lesson->setup.empty() && getDesktop() && !m.has_lesson_drawing(getDesktop()));
    int step = m.current_step();
    bool last = step + 1 >= (int)lesson->steps.size();
    std::string next_name = last ? "Finish lesson" : "Next: " + step_name(lesson->steps[step + 1].say);
    _demo_btn.set_sensitive(!m.demo_running());
    if (m.demo_running()) {
        set_status(false, "Watch the canvas. It goes back in a moment, then it's your turn.");
        _continue_btn.set_sensitive(false);
        return true;
    }
    _continue_btn.set_sensitive(true);
    if (_step_ok) {
        return true; // moving on in a moment
    }
    switch (m.tick(work_desktop())) {
        case Result::Pass: {
            _step_ok = true;
            m.notify_step_passed(); // canvas toast
            set_status(true, last ? "Step " + std::to_string(step + 1) + " done. That's the lesson!"
                                  : "Step " + std::to_string(step + 1) + " done. " + next_name + "\u2026");
            _continue_btn.hide();
            _step_num.get_style_context()->add_class("tmr-num-done");
            fill_step_list();
            // Steps move on by themselves; the big button is only for lessons.
            auto lesson_id = lesson->id;
            _auto_next.disconnect();
            _auto_next = Glib::signal_timeout().connect(
                [lesson_id, step] {
                    auto &mm = Manager::get();
                    if (mm.current() && mm.current()->id == lesson_id && mm.current_step() == step) {
                        mm.advance();
                    }
                    return false;
                },
                1200);
            break;
        }
        case Result::Manual:
            set_status(false, "Read this, then press Continue when you're ready.");
            _continue_btn.set_label("Continue \u2192");
            _continue_btn.show();
            _actions.show();
            break;
        case Result::Unsupported:
            set_status(false, "This step can't be checked automatically yet. Press the button once you've done it.");
            _continue_btn.set_label("I've done this \u2192");
            _continue_btn.show();
            _actions.show();
            break;
        default:
            set_status(false, "Waiting for you\u2026");
            _continue_btn.hide();
            _step_num.get_style_context()->remove_class("tmr-num-done");
            break;
    }
    return true;
}

void TutorialPanel::on_hint()
{
    auto &m = Manager::get();
    auto lesson = m.current();
    if (!lesson || m.current_finished()) return;
    if (_hints_shown < (int)lesson->steps[m.current_step()].hints.size()) {
        ++_hints_shown;
    }
    update_hint_card();
}

void TutorialPanel::on_demo()
{
    auto &m = Manager::get();
    auto lesson = m.current();
    if (!lesson || m.current_finished()) return;
    auto const &demos = lesson->steps[m.current_step()].demos;
    std::string all; // several "- Demo:" lines run as one demo, like "a; b; c"
    for (auto const &d : demos) all += (all.empty() ? "" : "; ") + d;
    if (demos.empty() || !m.run_demo(all, work_desktop())) {
        set_status(false, "Can't run the demo on this drawing. Was the object renamed or deleted?");
    }
}

void TutorialPanel::on_next()
{
    auto &m = Manager::get();
    if (!m.current()) {
        if (auto next = m.next_lesson()) m.start(next->id, work_desktop());
        return;
    }
    if (m.current_finished()) {
        if (auto next = m.next_lesson()) {
            m.start(next->id, work_desktop());
        } else {
            m.leave();
        }
        return;
    }
    m.advance();
}

} // namespace Inkscape::UI::Dialog
