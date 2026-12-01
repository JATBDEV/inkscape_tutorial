// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: Curriculum map. See tutorial-map.h.
 */

#include "ui/dialog/tutorial-map.h"

#include <algorithm>

#include <glibmm/main.h>
#include <glibmm/markup.h>
#include <gtkmm/flowbox.h>

#include "desktop.h"
#include "tutorial/curriculum.h"
#include "tutorial/tutorial-manager.h"
#include "ui/dialog/dialog-container.h"
#include "ui/dialog/tutorial-style.h"
#include "ui/pack.h"

namespace Inkscape::UI::Dialog {

using Tutorial::Curriculum;
using Tutorial::Lesson;
using Tutorial::Manager;
using Tutorial::ModuleState;
using namespace TutorialStyle;

namespace {

// Always icon + word, never colour alone.
char const *state_word(ModuleState s)
{
    switch (s) {
        case ModuleState::Done: return "✔ Done";
        case ModuleState::InProgress: return "◐ In progress";
        case ModuleState::Ready: return "▶ Ready to start";
        case ModuleState::Locked: return "\U0001F512 Locked";
        case ModuleState::ComingSoon: return "… Coming soon";
    }
    return "";
}

char const *state_class(ModuleState s)
{
    switch (s) {
        case ModuleState::Done: return "tmrs-tag-done";
        case ModuleState::InProgress: return "tmrs-tag-progress";
        case ModuleState::Ready: return "tmrs-tag-ready";
        case ModuleState::Locked: return "tmrs-tag-locked";
        case ModuleState::ComingSoon: return "tmrs-tag-soon";
    }
    return "tmrs-tag-locked";
}

Gtk::FlowBox *flow(int max_per_line)
{
    auto f = Gtk::make_managed<Gtk::FlowBox>();
    f->set_selection_mode(Gtk::SELECTION_NONE);
    f->set_homogeneous(false);
    f->set_min_children_per_line(1);
    f->set_max_children_per_line(max_per_line);
    f->set_column_spacing(8);
    f->set_row_spacing(8);
    f->set_valign(Gtk::ALIGN_START);
    return f;
}

std::string lesson_number(Lesson const &l)
{
    auto in_module = Curriculum::get().lessons_of(l.module);
    auto it = std::find(in_module.begin(), in_module.end(), &l);
    return l.module + "." + std::to_string(it - in_module.begin() + 1);
}

} // namespace

TutorialMap::TutorialMap()
    : DialogBase("/dialogs/tutorial-map", "TutorialMap")
{
    ensure_css();
    cls(*this, "tmrs-dialog");

    _filter = Preferences::get()->getString(Tutorial::PREF_PATHWAY).raw();

    cls(_top, "tmrs-body");
    _top.set_spacing(6);
    wrap(_title, "tmrs-h1");
    _title.set_text("Your learning map");
    wrap(_sub, "tmrs-text2");
    _sub.set_text("Finish a module to open the next. You can't break anything, so explore.");
    UI::pack_start(_top, _title, false, false);
    UI::pack_start(_top, _sub, false, false);
    UI::pack_start(_top, _chips, false, false);
    _chips.set_margin_top(6);
    UI::pack_start(*this, _top, false, false);

    cls(_map, "tmrs-body");
    _map.set_spacing(8);
    _map_scroll.add(_map);
    _map_scroll.set_policy(Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC);
    _map_scroll.set_size_request(-1, 220);

    cls(_detail, "tmrs-detail");
    _detail.set_spacing(8);
    _detail_scroll.add(_detail);
    _detail_scroll.set_policy(Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC);
    _detail_scroll.set_size_request(-1, 160);

    _paned.pack1(_map_scroll, true, false);
    _paned.pack2(_detail_scroll, true, false);
    UI::pack_start(*this, _paned, true, true);

    cls(_footer, "tmrs-footer");
    cls(_primary, "tmrs-primary");
    _primary.signal_clicked().connect(sigc::mem_fun(*this, &TutorialMap::on_primary));
    UI::pack_start(_footer, _primary, false, false);
    UI::pack_end(*this, _footer, false, false);

    _changed = Manager::get().signal_changed().connect(sigc::mem_fun(*this, &TutorialMap::queue_rebuild));
    _pathway_obs = Preferences::get()->createObserver(Tutorial::PREF_PATHWAY, [this] {
        _filter = Preferences::get()->getString(Tutorial::PREF_PATHWAY).raw();
        queue_rebuild();
    });

    pick_default_module();
    show_all_children();
    rebuild();
}

TutorialMap::~TutorialMap()
{
    _changed.disconnect();
    _idle.disconnect();
}

void TutorialMap::queue_rebuild()
{
    if (_rebuild_queued) return;
    _rebuild_queued = true;
    _idle = Glib::signal_idle().connect([this] {
        _rebuild_queued = false;
        rebuild();
        return false;
    });
}

void TutorialMap::rebuild()
{
    if (!Curriculum::get().find_module(_selected)) pick_default_module();
    fill_chips();
    fill_map();
    fill_detail();
}

/// Where the learner is: the current lesson's module, else the first open module in the pathway.
void TutorialMap::pick_default_module()
{
    auto &c = Curriculum::get();
    if (auto cur = Manager::get().current()) {
        _selected = cur->module;
        return;
    }
    auto p = c.find_pathway(_filter);
    for (auto const &mod : c.modules()) {
        if (p && !c.in_pathway(*p, mod.id)) continue;
        auto s = c.state(mod.id);
        if (s == ModuleState::InProgress || s == ModuleState::Ready) {
            _selected = mod.id;
            return;
        }
    }
    _selected = c.modules().empty() ? "" : c.modules().front().id;
}

void TutorialMap::fill_chips()
{
    auto &c = Curriculum::get();
    clear(_chips);
    _chips.set_spacing(8);
    auto head = label("Pathway", "tmrs-small", false);
    head->set_valign(Gtk::ALIGN_CENTER);
    UI::pack_start(_chips, *head, false, false);
    auto f = flow(6);
    for (auto const &p : c.pathways()) {
        bool on = p.id == _filter;
        auto chip = Gtk::make_managed<Gtk::Button>(on ? "✔ " + p.title : p.title);
        cls(*chip, "tmrs-chip");
        if (on) cls(*chip, "tmrs-chip-on");
        chip->set_tooltip_text(on ? "Click again to show every module" : "Fade the modules outside " + p.title);
        auto id = p.id;
        chip->signal_clicked().connect([this, id] {
            _filter = _filter == id ? "" : id; // a preview filter; the saved pathway is chosen on the Welcome screen
            queue_rebuild();
        });
        f->insert(*chip, -1);
    }
    UI::pack_start(_chips, *f, true, true);
    _chips.show_all();
}

void TutorialMap::fill_map()
{
    auto &c = Curriculum::get();
    clear(_map);
    if (!c.error().empty()) {
        UI::pack_start(_map, *label(c.error(), "tmrs-error"), false, false);
    }
    auto pathway = c.find_pathway(_filter);
    bool first_row = true;
    for (auto const &row : Curriculum::track_rows()) {
        bool row_has_modules = false;
        for (auto const &track : row) {
            for (auto const &mod : c.modules()) row_has_modules = row_has_modules || mod.track == track;
        }
        if (!row_has_modules) continue;
        if (!first_row) {
            auto arrow = label("↓", "tmrs-arrow", false);
            arrow->set_xalign(0.5);
            UI::pack_start(_map, *arrow, false, false);
        }
        first_row = false;
        for (auto const &track : row) {
            std::vector<Tutorial::CurriculumModule const *> mods;
            for (auto const &mod : c.modules()) {
                if (mod.track == track) mods.push_back(&mod);
            }
            if (mods.empty()) continue;
            std::string heading = Curriculum::track_title(track);
            for (auto &ch : heading) ch = g_ascii_toupper(ch);
            auto head = label(heading, "tmrs-track", false);
            head->set_margin_top(4);
            UI::pack_start(_map, *head, false, false);

            auto f = flow(3);
            for (auto mod : mods) {
                auto state = c.state(mod->id);
                int total = c.lessons_of(mod->id).size();
                int done = c.completed_in(mod->id);

                auto tag_row = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_HORIZONTAL, 6);
                UI::pack_start(*tag_row, *label(state_word(state), state_class(state), false), true, true);
                if (total > 0) {
                    UI::pack_end(*tag_row, *label(std::to_string(done) + "/" + std::to_string(total), "tmrs-small", false),
                                 false, false);
                }
                auto title = label(mod->title, state == ModuleState::Locked ? "tmrs-text2" : "tmrs-bold");
                title->set_max_width_chars(22);
                auto box = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_VERTICAL, 4);
                UI::pack_start(*box, *tag_row, false, false);
                UI::pack_start(*box, *title, false, false);
                UI::pack_start(*box, *label(mod->id, "tmrs-small", false), false, false);

                auto card = Gtk::make_managed<Gtk::Button>();
                card->add(*box);
                card->set_size_request(190, -1);
                cls(*card, "tmrs-module");
                if (state == ModuleState::Done) cls(*card, "tmrs-module-done");
                if (mod->id == _selected) cls(*card, "tmrs-module-selected");
                bool faded = pathway && !c.in_pathway(*pathway, mod->id);
                if (faded) {
                    card->set_opacity(0.45); // still clickable to preview
                    card->set_tooltip_text("Not in the " + pathway->title + " pathway");
                }
                auto id = mod->id;
                card->signal_clicked().connect([this, id] {
                    _selected = id;
                    queue_rebuild();
                });
                f->insert(*card, -1);
            }
            UI::pack_start(_map, *f, false, false);
        }
    }

    // Legend
    auto legend = label("✔ Done   ◐ In progress   ▶ Ready to start   \U0001F512 Locked   … Coming soon"
                        "\nFaded = not in this pathway",
                        "tmrs-small");
    legend->set_margin_top(8);
    UI::pack_start(_map, *legend, false, false);
    _map.show_all();
}

void TutorialMap::fill_detail()
{
    auto &c = Curriculum::get();
    auto &m = Manager::get();
    clear(_detail);
    _target_lesson.clear();
    auto mod = c.find_module(_selected);
    if (!mod) {
        _primary.set_label("Nothing to start yet");
        _primary.set_sensitive(false);
        return;
    }
    auto state = c.state(mod->id);
    auto lessons = c.lessons_of(mod->id);

    UI::pack_start(_detail, *label("MODULE " + mod->id + " · " + Curriculum::track_title(mod->track), "tmrs-section"),
                   false, false);
    UI::pack_start(_detail, *label(mod->title, "tmrs-h2"), false, false);
    UI::pack_start(_detail, *label(state_word(state), state_class(state), false), false, false);

    if (!mod->prereq.empty()) {
        std::string needs;
        for (auto const &p : mod->prereq) {
            auto pm = c.find_module(p);
            needs += (needs.empty() ? "" : ", ") + p + (pm ? " " + pm->title : "");
        }
        UI::pack_start(_detail, *label("Needs: " + needs, "tmrs-text2"), false, false);
    }
    if (lessons.empty()) {
        UI::pack_start(_detail, *label("The lessons for this module are still being written.", "tmrs-text2"), false,
                       false);
    }

    auto current = m.current();
    for (auto l : lessons) {
        bool done = m.completed(l->id);
        bool now = current == l;
        bool open = m.available(*l) && state != ModuleState::Locked;
        std::string icon = done ? "✔" : now ? "◐" : open ? "▶" : "\U0001F512";
        auto row = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_VERTICAL, 2);
        auto title = label(icon + "  " + lesson_number(*l) + "  " + l->title,
                           done ? "tmrs-lesson-done" : (now || open) ? "tmrs-lesson-now" : "tmrs-lesson-future");
        UI::pack_start(*row, *title, false, false);
        std::string unlocks;
        for (auto const &u : l->unlocks) unlocks += (unlocks.empty() ? "" : ", ") + m.friendly_label(u);
        std::string meta = std::to_string(l->minutes) + " min";
        if (!unlocks.empty()) meta += " · Unlocks " + unlocks;
        if (now) meta += " · You are here";
        auto sub = label(meta, "tmrs-small");
        sub->set_margin_start(22);
        UI::pack_start(*row, *sub, false, false);
        UI::pack_start(_detail, *row, false, false);
    }
    _detail.show_all();

    // One primary action.
    Lesson const *target = nullptr;
    std::string verb = "Start lesson ";
    if (current && current->module == mod->id) {
        target = current;
        verb = "Continue lesson ";
    } else if (state != ModuleState::Locked) {
        for (auto l : lessons) {
            if (!m.completed(l->id) && m.available(*l)) {
                target = l;
                break;
            }
        }
        if (!target && state == ModuleState::Done && !lessons.empty()) {
            target = lessons.front();
            verb = "Go over lesson ";
        }
    }
    if (target) {
        _target_lesson = target->id;
        _primary.set_label(verb + lesson_number(*target) + " →");
        _primary.set_sensitive(true);
    } else if (state == ModuleState::ComingSoon) {
        _primary.set_label("Coming soon");
        _primary.set_sensitive(false);
    } else {
        std::string blocker = "the earlier lessons";
        for (auto const &p : mod->prereq) {
            auto s = c.state(p);
            if (s != ModuleState::Done && s != ModuleState::ComingSoon) {
                auto pm = c.find_module(p);
                blocker = p + (pm ? " " + pm->title : "");
                break;
            }
        }
        _primary.set_label("\U0001F512 Finish " + blocker + " first");
        _primary.set_sensitive(false);
    }
}

void TutorialMap::on_primary()
{
    if (_target_lesson.empty()) return;
    auto &m = Manager::get();
    if (!m.current() || m.current()->id != _target_lesson) {
        m.start(_target_lesson, getDesktop());
    }
    if (auto dt = getDesktop()) {
        if (auto container = dt->getContainer()) {
            container->new_dialog("Tutorial");
        }
    }
}

} // namespace Inkscape::UI::Dialog
