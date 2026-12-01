// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: the curriculum around the lessons (module tree, pathways,
 * machines) for the Welcome, Curriculum map and Laser pre-flight dialogs.
 *
 * Read from the same share/tutorial-mode/lessons.xml as the lessons. The
 * <curriculum>, <pathway> and <machine> elements are written by
 * tutorial/lessons2xml.py from curriculum.yaml and lasers/*.yaml
 * (see tutorial/patches/screens.patch). Nothing here is hard-coded data:
 * when the XML has no curriculum, error() says so and the lists are empty.
 *
 * Module state comes from Manager progress:
 *   - Coming soon: the module has no lessons yet.
 *   - Done: every lesson in it is completed.
 *   - In progress: some lesson in it is completed or is the current lesson.
 *   - Ready to start: every prerequisite module is done (a prerequisite that
 *     is "coming soon" does not block, otherwise nothing would ever open).
 *   - Locked: otherwise.
 */
#ifndef SEEN_TUTORIAL_CURRICULUM_H
#define SEEN_TUTORIAL_CURRICULUM_H

#include <string>
#include <vector>

namespace Inkscape::Tutorial {

struct Lesson;

struct CurriculumModule
{
    std::string id;    // F1, L1, ...
    std::string title; // Meet the canvas
    std::string track; // foundations, laser, vinyl, illustration, type, advanced
    std::vector<std::string> prereq;
};

struct Pathway
{
    std::string id;    // first-steps, laser-induction, junior, full
    std::string title; // falls back to the id with dashes as spaces
    std::string blurb;
    std::string note;    // e.g. "Staff sign-off required at end of L1"
    std::string variant; // e.g. junior
    bool all = false;    // modules: all
    std::vector<std::string> modules;
};

struct Machine
{
    std::string id;   // xtool-p2
    std::string name; // xTool P2
    std::string kind; // CO2 laser (may be empty)
    double bed_w_mm = 0, bed_h_mm = 0;
    std::string cut_stroke, cut_name;
    double cut_max_mm = 0;
    std::string score_stroke, score_name;
    double score_max_mm = 0;
    std::string engrave_fill;
    double kerf_mm = 0;
    double min_feature_mm = 0;
};

enum class ModuleState
{
    Done,
    InProgress,
    Ready,
    Locked,
    ComingSoon,
};

// Preference keys shared by the dialogs.
constexpr char const *PREF_PATHWAY = "/tutorial/pathway";
constexpr char const *PREF_MACHINE = "/tutorial/machine"; // machine id, or "none" for "Not sure yet"
constexpr char const *MACHINE_NONE = "none";

class Curriculum
{
public:
    static Curriculum &get();

    std::string const &error() const { return _error; }
    std::string const &title() const { return _title; }
    std::vector<CurriculumModule> const &modules() const { return _modules; }
    std::vector<Pathway> const &pathways() const { return _pathways; }
    std::vector<Machine> const &machines() const { return _machines; }

    CurriculumModule const *find_module(std::string const &id) const;
    Pathway const *find_pathway(std::string const &id) const;
    Machine const *find_machine(std::string const &id) const;

    /// Display name of a track id ("vinyl" -> "Vinyl and print").
    static std::string track_title(std::string const &track);
    /// Track order of the map: foundations, then laser / vinyl / illustration side by side, then type, advanced.
    static std::vector<std::vector<std::string>> track_rows();

    bool in_pathway(Pathway const &p, std::string const &module_id) const;

    /// Lessons of a module, in lesson-file order (from Manager).
    std::vector<Lesson const *> lessons_of(std::string const &module_id) const;
    int completed_in(std::string const &module_id) const;
    ModuleState state(std::string const &module_id) const;
    /// Minutes of the lessons that exist so far for a pathway; sets missing when some modules have no lessons yet.
    int pathway_minutes(Pathway const &p, bool &missing) const;
    /// First lesson that is open and not done, limited to a pathway's modules (nullptr: any module).
    Lesson const *next_lesson(Pathway const *p) const;

    // Saved choices (preferences).
    Pathway const *chosen_pathway() const;
    Machine const *chosen_machine() const; // nullptr for "Not sure yet" or no choice
    std::string chosen_machine_id() const;

    /// Re-read lessons.xml (e.g. after lessons2xml.py was re-run).
    void reload();

private:
    Curriculum();
    void load();

    std::string _error;
    std::string _title;
    std::vector<CurriculumModule> _modules;
    std::vector<Pathway> _pathways;
    std::vector<Machine> _machines;
};

} // namespace Inkscape::Tutorial

#endif // SEEN_TUTORIAL_CURRICULUM_H
