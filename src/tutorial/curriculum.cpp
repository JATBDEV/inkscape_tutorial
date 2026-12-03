// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: curriculum, pathways and machines. See curriculum.h.
 */

#include "tutorial/curriculum.h"

#include <algorithm>
#include <map>
#include <sstream>

#include <glib.h>
#include <glibmm/fileutils.h>
#include <glibmm/miscutils.h>

#include "gc-anchored.h"
#include "preferences.h"
#include "tutorial/tutorial-manager.h"
#include "xml/node.h"
#include "xml/repr.h"

namespace Inkscape::Tutorial {

namespace {

std::string attr(XML::Node const *node, char const *key)
{
    auto v = node->attribute(key);
    return v ? v : "";
}

double num(XML::Node const *node, char const *key)
{
    auto v = node->attribute(key);
    return v ? g_ascii_strtod(v, nullptr) : 0.0;
}

bool is_element(XML::Node const *node, char const *name)
{
    return node->type() == XML::NodeType::ELEMENT_NODE && node->name() && std::string(node->name()) == name;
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

std::string pretty_id(std::string id)
{
    std::replace(id.begin(), id.end(), '-', ' ');
    if (!id.empty()) id[0] = g_ascii_toupper(id[0]);
    return id;
}

} // namespace

Curriculum &Curriculum::get()
{
    static Curriculum instance;
    return instance;
}

Curriculum::Curriculum()
{
    load();
}

void Curriculum::reload()
{
    _error.clear();
    _title.clear();
    _modules.clear();
    _pathways.clear();
    _machines.clear();
    load();
}

void Curriculum::load()
{
    auto path = Glib::build_filename(Manager::get().data_dir(), "lessons.xml");
    if (!Glib::file_test(path, Glib::FILE_TEST_EXISTS)) {
        _error = "Lesson file not found: " + path;
        return;
    }
    auto doc = sp_repr_read_file(path.c_str(), nullptr);
    if (!doc) {
        _error = "Could not read lesson file: " + path;
        return;
    }
    auto root = doc->root();
    bool have_curriculum = false;
    for (auto n = root ? root->firstChild() : nullptr; n; n = n->next()) {
        if (is_element(n, "curriculum")) {
            have_curriculum = true;
            _title = attr(n, "title");
            for (auto c = n->firstChild(); c; c = c->next()) {
                if (is_element(c, "cmodule")) {
                    CurriculumModule m;
                    m.id = attr(c, "id");
                    m.title = attr(c, "title");
                    m.track = attr(c, "track");
                    m.prereq = split_words(attr(c, "prereq"));
                    _modules.push_back(std::move(m));
                } else if (is_element(c, "pathway")) {
                    Pathway p;
                    p.id = attr(c, "id");
                    p.title = attr(c, "title");
                    if (p.title.empty()) p.title = pretty_id(p.id);
                    p.blurb = attr(c, "blurb");
                    p.note = attr(c, "note");
                    p.variant = attr(c, "variant");
                    p.all = attr(c, "all") == "true";
                    p.modules = split_words(attr(c, "modules"));
                    _pathways.push_back(std::move(p));
                }
            }
        } else if (is_element(n, "machine")) {
            Machine m;
            m.id = attr(n, "id");
            m.name = attr(n, "name");
            if (m.name.empty()) m.name = m.id;
            m.kind = attr(n, "kind");
            m.bed_w_mm = num(n, "bed_w_mm");
            m.bed_h_mm = num(n, "bed_h_mm");
            m.cut_stroke = attr(n, "cut_stroke");
            m.cut_name = attr(n, "cut_name");
            m.cut_max_mm = num(n, "cut_max_mm");
            m.score_stroke = attr(n, "score_stroke");
            m.score_name = attr(n, "score_name");
            m.score_max_mm = num(n, "score_max_mm");
            m.engrave_fill = attr(n, "engrave_fill");
            m.kerf_mm = num(n, "kerf_mm");
            m.min_feature_mm = num(n, "min_feature_mm");
            for (auto s : {&m.cut_stroke, &m.score_stroke, &m.engrave_fill}) {
                for (auto &ch : *s) ch = g_ascii_tolower(ch);
            }
            _machines.push_back(std::move(m));
        }
    }
    GC::release(doc);
    if (!have_curriculum) {
        _error = "lessons.xml has no curriculum yet. Re-run tutorial/lessons2xml.py (with screens.patch applied).";
    }
}

CurriculumModule const *Curriculum::find_module(std::string const &id) const
{
    for (auto const &m : _modules) {
        if (m.id == id) return &m;
    }
    return nullptr;
}

Pathway const *Curriculum::find_pathway(std::string const &id) const
{
    for (auto const &p : _pathways) {
        if (p.id == id) return &p;
    }
    return nullptr;
}

Machine const *Curriculum::find_machine(std::string const &id) const
{
    for (auto const &m : _machines) {
        if (m.id == id) return &m;
    }
    return nullptr;
}

std::string Curriculum::track_title(std::string const &track)
{
    static std::map<std::string, std::string> const names = {
        {"foundations", "Foundations"}, {"laser", "Laser"}, {"vinyl", "Vinyl and print"},
        {"illustration", "Illustration"}, {"type", "Type"}, {"advanced", "Advanced"}};
    auto it = names.find(track);
    return it != names.end() ? it->second : pretty_id(track);
}

std::vector<std::vector<std::string>> Curriculum::track_rows()
{
    return {{"foundations"}, {"laser", "vinyl", "illustration"}, {"type"}, {"advanced"}};
}

bool Curriculum::in_pathway(Pathway const &p, std::string const &module_id) const
{
    return p.all || std::find(p.modules.begin(), p.modules.end(), module_id) != p.modules.end();
}

std::vector<Lesson const *> Curriculum::lessons_of(std::string const &module_id) const
{
    std::vector<Lesson const *> out;
    for (auto const &l : Manager::get().lessons()) {
        if (l.module == module_id) out.push_back(&l);
    }
    return out;
}

int Curriculum::completed_in(std::string const &module_id) const
{
    int n = 0;
    for (auto l : lessons_of(module_id)) {
        n += Manager::get().completed(l->id) ? 1 : 0;
    }
    return n;
}

ModuleState Curriculum::state(std::string const &module_id) const
{
    auto lessons = lessons_of(module_id);
    if (lessons.empty()) {
        return ModuleState::ComingSoon;
    }
    auto &m = Manager::get();
    int done = completed_in(module_id);
    if (done == (int)lessons.size()) {
        return ModuleState::Done;
    }
    auto current = m.current();
    if (done > 0 || (current && current->module == module_id)) {
        return ModuleState::InProgress;
    }
    if (auto mod = find_module(module_id)) {
        for (auto const &p : mod->prereq) {
            auto s = state(p);
            if (s != ModuleState::Done && s != ModuleState::ComingSoon) {
                return ModuleState::Locked;
            }
        }
    }
    return ModuleState::Ready;
}

int Curriculum::pathway_minutes(Pathway const &p, bool &missing) const
{
    int minutes = 0;
    missing = false;
    for (auto const &mod : _modules) {
        if (!in_pathway(p, mod.id)) continue;
        auto lessons = lessons_of(mod.id);
        if (lessons.empty()) missing = true;
        for (auto l : lessons) minutes += l->minutes;
    }
    return minutes;
}

Lesson const *Curriculum::next_lesson(Pathway const *p) const
{
    auto &m = Manager::get();
    for (auto const &l : m.lessons()) {
        if (p && !in_pathway(*p, l.module)) continue;
        if (!m.completed(l.id) && m.available(l)) return &l;
    }
    return nullptr;
}

Pathway const *Curriculum::chosen_pathway() const
{
    return find_pathway(Preferences::get()->getString(PREF_PATHWAY).raw());
}

std::string Curriculum::chosen_machine_id() const
{
    return Preferences::get()->getString(PREF_MACHINE).raw();
}

Machine const *Curriculum::chosen_machine() const
{
    return find_machine(chosen_machine_id());
}

} // namespace Inkscape::Tutorial
