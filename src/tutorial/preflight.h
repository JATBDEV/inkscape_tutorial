// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: laser pre-flight checks on the open drawing.
 *
 * Pure logic, no widgets: ui/dialog/laser-preflight shows the rows.
 * The machine values (bed size, cut/score colours and widths, engrave fill,
 * minimum feature size) come from lasers/<id>.yaml via lessons.xml
 * (see tutorial/curriculum.h). Units: the document's user space is px
 * (SPItem::i2doc_affine includes the root viewBox), converted to mm here.
 */
#ifndef SEEN_TUTORIAL_PREFLIGHT_H
#define SEEN_TUTORIAL_PREFLIGHT_H

#include <string>
#include <vector>

class SPDesktop;
class SPDocument;

namespace Inkscape::Tutorial {

struct Machine;

namespace Preflight {

enum class Status
{
    Pass,  // teal
    Fix,   // amber: must be fixed before a signed export
    Staff, // cobalt: a member of staff checks this at sign-off
};

struct Row
{
    std::string id;     // page_size, inside_page, text, closed, stroke_width, colours, fill_and_cut, duplicates, tiny, hidden, staff
    std::string title;  // "Cut lines are thin enough"
    std::string detail; // plain words: why, or what was found
    Status status = Status::Pass;
    bool can_fix = false;       // a safe automatic fix exists
    std::string fix_label;      // "Fix it for me"
    std::vector<std::string> ids; // objects involved (for "Show me")
};

struct Report
{
    std::vector<Row> rows;
    int passed = 0;
    int to_fix = 0;
    int staff = 0;
};

/// Run every check. machine may be nullptr ("Not sure yet"): machine checks are skipped.
Report run(SPDocument *doc, Machine const *machine);

/// Apply the safe fix of one row. Returns a short message for the status line.
std::string fix(Row const &row, SPDesktop *desktop, Machine const *machine);

/// Select the row's objects on the canvas.
void show(Row const &row, SPDesktop *desktop);

} // namespace Preflight
} // namespace Inkscape::Tutorial

#endif // SEEN_TUTORIAL_PREFLIGHT_H
