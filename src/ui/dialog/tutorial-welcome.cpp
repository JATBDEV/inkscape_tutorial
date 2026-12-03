// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: Welcome screen. See tutorial-welcome.h.
 */

#include "ui/dialog/tutorial-welcome.h"

#include <glibmm/main.h>
#include <glibmm/markup.h>

#include "desktop.h"
#include "tutorial/curriculum.h"
#include "tutorial/tutorial-manager.h"
#include "ui/dialog/dialog-container.h"
#include "ui/dialog/tutorial-style.h"
#include "ui/pack.h"

namespace Inkscape::UI::Dialog {

using Tutorial::Curriculum;
using Tutorial::Manager;
using namespace TutorialStyle;

namespace {

std::string duration(int minutes)
{
    if (minutes < 60) return std::to_string(minutes) + " min";
    int h = minutes / 60, m = minutes % 60;
    std::string s = std::to_string(h) + (h == 1 ? " hr" : " hrs");
    return m ? s + " " + std::to_string(m) + " min" : s;
}

/// Numbered section heading: (1) Choose a pathway
void fill_heading(Gtk::Box &row, int n, char const *text)
{
    clear(row);
    row.set_spacing(8);
    auto num = Gtk::make_managed<Gtk::Label>(std::to_string(n));
    cls(*num, "tmrs-stepnum");
    auto l = label(text, "tmrs-h2", false);
    UI::pack_start(row, *num, false, false);
    UI::pack_start(row, *l, true, true);
    row.show_all();
}

/// A radio card: title (+ right text), sub line, optional note. Selected = yellow tint + border + filled radio.
Gtk::Button *radio_card(std::string const &title, std::string const &right, std::string const &sub,
                        std::string const &note, bool selected)
{
    auto top = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_HORIZONTAL, 8);
    auto dot = Gtk::make_managed<Gtk::Label>(selected ? "◉" : "○");
    cls(*dot, "tmrs-bold");
    auto t = label(title, "tmrs-bold", false);
    UI::pack_start(*top, *dot, false, false);
    UI::pack_start(*top, *t, true, true);
    if (!right.empty()) {
        auto r = label(right, "tmrs-small", false);
        UI::pack_end(*top, *r, false, false);
    }
    auto box = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_VERTICAL, 3);
    UI::pack_start(*box, *top, false, false);
    if (!sub.empty()) UI::pack_start(*box, *label(sub, "tmrs-text2"), false, false);
    if (!note.empty()) UI::pack_start(*box, *label(note, "tmrs-small"), false, false);
    auto card = Gtk::make_managed<Gtk::Button>();
    card->add(*box);
    cls(*card, "tmrs-radio");
    if (selected) cls(*card, "tmrs-radio-on");
    return card;
}

} // namespace

TutorialWelcome::TutorialWelcome()
    : DialogBase("/dialogs/tutorial-welcome", "TutorialWelcome")
{
    ensure_css();
    cls(*this, "tmrs-dialog");

    _pathway = Preferences::get()->getString(Tutorial::PREF_PATHWAY).raw();
    _machine = Preferences::get()->getString(Tutorial::PREF_MACHINE).raw();

    cls(_body, "tmrs-body");
    _body.set_spacing(12);
    _eyebrow.set_xalign(0.0);
    cls(_eyebrow, "tmrs-section");
    wrap(_title, "tmrs-h1");
    wrap(_intro, "tmrs-text2");

    _map_link.set_label("▦ See the full map");
    cls(_map_link, "tmrs-link");
    _map_link.signal_clicked().connect([this] { open_dialog("TutorialMap"); });
    _links.set_spacing(16);
    UI::pack_start(_links, _map_link, false, false);

    _pathways.set_spacing(8);
    _machines.set_spacing(8);
    wrap(_machine_note, "tmrs-small");
    _machine_note.set_text("The machine sets your page size, cut colours and the pre-flight checks. "
                           "You can change it any time.");

    for (auto w : std::vector<Gtk::Widget *>{&_eyebrow, &_title, &_intro, &_continue, &_links, &_pathway_head,
                                             &_pathways, &_machine_head, &_machines, &_machine_note}) {
        UI::pack_start(_body, *w, false, false);
    }
    _pathway_head.set_margin_top(8);
    _machine_head.set_margin_top(8);
    _scroll.add(_body);
    _scroll.set_policy(Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC);
    UI::pack_start(*this, _scroll, true, true);

    cls(_footer, "tmrs-footer");
    _footer.set_spacing(8);
    wrap(_summary, "tmrs-text2");
    cls(_start_btn, "tmrs-primary");
    _start_btn.signal_clicked().connect(sigc::mem_fun(*this, &TutorialWelcome::on_start));
    UI::pack_start(_footer, _summary, false, false);
    UI::pack_start(_footer, _start_btn, false, false);
    UI::pack_end(*this, _footer, false, false);

    _changed = Manager::get().signal_changed().connect(sigc::mem_fun(*this, &TutorialWelcome::queue_rebuild));
    auto prefs = Preferences::get();
    _pathway_obs = prefs->createObserver(Tutorial::PREF_PATHWAY, [this] {
        _pathway = Preferences::get()->getString(Tutorial::PREF_PATHWAY).raw();
        queue_rebuild();
    });
    _machine_obs = prefs->createObserver(Tutorial::PREF_MACHINE, [this] {
        _machine = Preferences::get()->getString(Tutorial::PREF_MACHINE).raw();
        queue_rebuild();
    });

    show_all_children();
    _continue.set_no_show_all(true); // hidden for first-timers; the dock's show_all() must not reveal it
    rebuild();
}

TutorialWelcome::~TutorialWelcome()
{
    _changed.disconnect();
    _idle.disconnect();
}

/// Rebuild after the current signal handler returns (a card may be the one being clicked).
void TutorialWelcome::queue_rebuild()
{
    if (_rebuild_queued) return;
    _rebuild_queued = true;
    _idle = Glib::signal_idle().connect([this] {
        _rebuild_queued = false;
        rebuild();
        return false;
    });
}

void TutorialWelcome::rebuild()
{
    fill_continue();
    fill_pathways();
    fill_machines();
    update_footer();
}

void TutorialWelcome::fill_continue()
{
    auto &m = Manager::get();
    auto &c = Curriculum::get();
    clear(_continue);
    bool any_done = false;
    for (auto const &l : m.lessons()) any_done = any_done || m.completed(l.id);
    bool first_time = !any_done && !m.current();

    _eyebrow.set_text(first_time ? "WELCOME" : "WELCOME BACK");
    _title.set_text(first_time ? "Welcome to the makerspace" : "Ready to make something?");
    _intro.set_text(first_time ? "Choose a pathway and the machine you want to use. Every tool unlocks as you go, "
                                 "so there's nothing to get wrong."
                               : "Pick up where you left off, or choose a new pathway. Every tool unlocks as you "
                                 "go, so there's nothing to get wrong.");
    if (!c.error().empty()) {
        UI::pack_start(_continue, *label(c.error(), "tmrs-error"), false, false);
        _continue.show_all();
        _continue.set_visible(true);
    }
    if (first_time) {
        _continue.set_visible(!c.error().empty());
        return;
    }

    auto lesson = m.current() ? m.current() : c.next_lesson(c.chosen_pathway());
    if (!lesson) lesson = m.next_lesson();
    auto card = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_VERTICAL, 6);
    cls(*card, "tmrs-continue");
    auto eyebrow = label(lesson ? "CONTINUE" : "ALL CAUGHT UP", "tmrs-continue-eyebrow", false);
    UI::pack_start(*card, *eyebrow, false, false);
    if (lesson) {
        auto in_module = c.lessons_of(lesson->module);
        int index = 0, done = 0;
        for (int i = 0; i < (int)in_module.size(); ++i) {
            if (in_module[i] == lesson) index = i;
            done += m.completed(in_module[i]->id) ? 1 : 0;
        }
        auto title = label("Lesson " + lesson->module + "." + std::to_string(index + 1) + "  " + lesson->title,
                           "tmrs-continue-title");
        std::string meta = lesson->module_title + " · " + std::to_string(done) + " of " +
                           std::to_string(in_module.size()) + " lessons";
        if (auto p = c.chosen_pathway()) meta += " · " + p->title;
        UI::pack_start(*card, *title, false, false);
        UI::pack_start(*card, *label(meta, "tmrs-continue-meta"), false, false);
        auto btn = Gtk::make_managed<Gtk::Button>(m.current() ? "Continue →" : "Start →");
        cls(*btn, "tmrs-yellow");
        btn->set_halign(Gtk::ALIGN_START);
        btn->set_margin_top(4);
        btn->signal_clicked().connect(sigc::mem_fun(*this, &TutorialWelcome::on_continue));
        UI::pack_start(*card, *btn, false, false);
    } else {
        UI::pack_start(*card, *label("Every lesson so far is done. New modules are on the way.", "tmrs-continue-meta"),
                       false, false);
    }
    UI::pack_start(_continue, *card, false, false);
    _continue.show_all();
    _continue.set_visible(true);
}

void TutorialWelcome::fill_pathways()
{
    auto &c = Curriculum::get();
    fill_heading(_pathway_head, 1, "Choose a pathway");
    clear(_pathways);
    for (auto const &p : c.pathways()) {
        bool missing = false;
        int minutes = c.pathway_minutes(p, missing);
        std::string time = minutes ? duration(minutes) + (missing ? "+" : "") : "Coming soon";
        auto card = radio_card(p.title, time, p.blurb, p.note, p.id == _pathway);
        if (minutes == 0) card->set_tooltip_text("No lessons in this pathway yet. You can still pick it.");
        auto id = p.id;
        card->signal_clicked().connect([this, id] {
            _pathway = id;
            Preferences::get()->setString(Tutorial::PREF_PATHWAY, id);
            queue_rebuild();
        });
        UI::pack_start(_pathways, *card, false, false);
    }
    _pathways.show_all();
}

void TutorialWelcome::fill_machines()
{
    auto &c = Curriculum::get();
    fill_heading(_machine_head, 2, "Which machine will you use?");
    clear(_machines);
    auto add = [this](std::string const &id, std::string const &name, std::string const &sub) {
        auto card = radio_card(name, "", sub, "", id == _machine);
        card->signal_clicked().connect([this, id] {
            _machine = id;
            Preferences::get()->setString(Tutorial::PREF_MACHINE, id);
            queue_rebuild();
        });
        UI::pack_start(_machines, *card, false, false);
    };
    for (auto const &m : c.machines()) {
        std::string sub = m.kind;
        if (m.bed_w_mm > 0) {
            sub += (sub.empty() ? "" : " · ") + std::string("bed ") + std::to_string((int)m.bed_w_mm) + " × " +
                   std::to_string((int)m.bed_h_mm) + " mm";
        }
        add(m.id, m.name, sub);
    }
    add(Tutorial::MACHINE_NONE, "Not sure yet", "Choose later. Pre-flight skips the machine checks.");
    _machines.show_all();
}

void TutorialWelcome::update_footer()
{
    auto &c = Curriculum::get();
    auto p = c.find_pathway(_pathway);
    auto mach = c.find_machine(_machine);
    if (!p) {
        _summary.set_text("Choose a pathway to start.");
    } else {
        _summary.set_text(p->title + (mach ? " on " + mach->name : ""));
    }
    _start_btn.set_label("Start pathway →");
    _start_btn.set_sensitive(p != nullptr);
}

void TutorialWelcome::open_dialog(char const *name)
{
    if (auto dt = getDesktop()) {
        if (auto container = dt->getContainer()) {
            container->new_dialog(name);
        }
    }
}

void TutorialWelcome::on_continue()
{
    auto &m = Manager::get();
    auto &c = Curriculum::get();
    if (!m.current()) {
        auto lesson = c.next_lesson(c.chosen_pathway());
        if (!lesson) lesson = m.next_lesson();
        if (lesson) m.start(lesson->id, getDesktop());
    }
    open_dialog("Tutorial");
}

void TutorialWelcome::on_start()
{
    auto &m = Manager::get();
    auto &c = Curriculum::get();
    auto p = c.find_pathway(_pathway);
    if (!p) return;
    Preferences::get()->setString(Tutorial::PREF_PATHWAY, _pathway);
    if (!_machine.empty()) Preferences::get()->setString(Tutorial::PREF_MACHINE, _machine);

    // Already on a lesson in this pathway: carry on rather than restart it.
    if (auto cur = m.current(); cur && c.in_pathway(*p, cur->module)) {
        open_dialog("Tutorial");
        return;
    }
    if (auto lesson = c.next_lesson(p)) {
        m.start(lesson->id, getDesktop());
        open_dialog("Tutorial");
    } else {
        _summary.set_text("No lessons are ready in " + p->title + " yet. Have a look at the map.");
        open_dialog("TutorialMap");
    }
}

} // namespace Inkscape::UI::Dialog
