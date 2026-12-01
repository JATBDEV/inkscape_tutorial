// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: laser pre-flight checks. See preflight.h.
 */

#include "tutorial/preflight.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <map>
#include <sstream>

#include <giomm/application.h>
#include <glib.h>

#include "desktop.h"
#include "document-undo.h"
#include "document.h"
#include "selection.h"
#include "style.h"
#include "display/curve.h"
#include "object/sp-flowtext.h"
#include "object/sp-image.h"
#include "object/sp-item-group.h"
#include "object/sp-item.h"
#include "object/sp-root.h"
#include "object/sp-shape.h"
#include "object/sp-text.h"
#include "object/sp-use.h"
#include "tutorial/curriculum.h"
#include "util/units.h"
#include "xml/repr.h"

namespace Inkscape::Tutorial::Preflight {

namespace {

struct Entry
{
    SPItem *item = nullptr;
    bool hidden = false; // itself or an ancestor
    bool locked = false;
};

struct Scan
{
    std::vector<Entry> leaves;       // drawable things (no groups or layers)
    std::vector<SPItem *> flagged;   // items (incl. groups and layers) that are themselves hidden or locked
};

void collect(SPObject *parent, bool hidden, bool locked, Scan &scan)
{
    for (auto &child : parent->children) {
        auto item = cast<SPItem>(&child);
        if (!item) continue; // defs, metadata, namedview...
        bool own_hidden = item->isHidden();
        // isLocked() also looks at ancestors; only flag the object that carries the lock.
        bool own_locked = item->getAttribute("sodipodi:insensitive") != nullptr;
        if (own_hidden || own_locked) scan.flagged.push_back(item);
        bool h = hidden || own_hidden;
        bool l = locked || own_locked;
        if (auto group = cast<SPGroup>(item)) {
            collect(group, h, l, scan); // do not descend into text (tspans) or clones
        } else {
            scan.leaves.push_back({item, h, l});
        }
    }
}

Scan scan_document(SPDocument *doc)
{
    Scan s;
    if (doc && doc->getRoot()) collect(doc->getRoot(), false, false, s);
    return s;
}

double px_to_mm(double px)
{
    return Util::Quantity::convert(px, "px", "mm");
}

double mm_to_px(double mm)
{
    return Util::Quantity::convert(mm, "mm", "px");
}

std::string fmt(double v)
{
    std::ostringstream o;
    o.imbue(std::locale::classic());
    o << std::fixed << std::setprecision(std::fabs(v) < 10 ? 2 : 0) << v;
    auto s = o.str();
    if (s.find('.') != std::string::npos) {
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
    }
    return s;
}

std::string plural(int n, char const *one, char const *many)
{
    return std::to_string(n) + " " + (n == 1 ? one : many);
}

/// "#ff0000", "none", or "" for a gradient / pattern / unset paint. Same as tutorial-manager.cpp.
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

bool is_text(SPItem *item)
{
    return is<SPText>(item) || is<SPFlowtext>(item);
}

std::string stroke_of(SPItem *item)
{
    return item->style ? paint_string(item->style->stroke) : "";
}

std::string fill_of(SPItem *item)
{
    return item->style ? paint_string(item->style->fill) : "";
}

double stroke_mm(SPItem *item)
{
    if (!item->style) return 0;
    return px_to_mm(item->style->stroke_width.computed * item->i2doc_affine().descrim());
}

void add_id(Row &row, SPItem *item)
{
    if (item->getId()) row.ids.emplace_back(item->getId());
}

Geom::Rect page_rect(SPDocument *doc)
{
    auto b = doc->preferredBounds();
    return b ? *b : Geom::Rect(0, 0, 0, 0);
}

// --- per-check finders, shared by run() and fix() so a fix acts on what is there now

std::vector<SPItem *> fully_off_page(SPDocument *doc, Scan const &s)
{
    std::vector<SPItem *> out;
    auto page = page_rect(doc);
    for (auto const &e : s.leaves) {
        auto bb = e.item->documentVisualBounds();
        if (bb && !page.intersects(*bb)) out.push_back(e.item);
    }
    return out;
}

std::vector<SPItem *> partly_off_page(SPDocument *doc, Scan const &s)
{
    std::vector<SPItem *> out;
    auto page = page_rect(doc);
    auto loose = page;
    loose.expandBy(mm_to_px(0.01));
    for (auto const &e : s.leaves) {
        auto bb = e.item->documentVisualBounds();
        if (bb && page.intersects(*bb) && !loose.contains(*bb)) out.push_back(e.item);
    }
    return out;
}

std::vector<SPItem *> texts(Scan const &s)
{
    std::vector<SPItem *> out;
    for (auto const &e : s.leaves) {
        if (is_text(e.item)) out.push_back(e.item);
    }
    return out;
}

bool is_line_colour(std::string const &c, Machine const &m)
{
    return !c.empty() && (c == m.cut_stroke || c == m.score_stroke);
}

/// Cut or score lines wider than the machine allows.
std::vector<SPItem *> too_wide(Scan const &s, Machine const &m)
{
    std::vector<SPItem *> out;
    for (auto const &e : s.leaves) {
        if (is_text(e.item)) continue;
        auto c = stroke_of(e.item);
        double max = c == m.cut_stroke ? m.cut_max_mm : c == m.score_stroke ? m.score_max_mm : 0;
        if (max > 0 && is_line_colour(c, m) && stroke_mm(e.item) > max + 1e-6) out.push_back(e.item);
    }
    return out;
}

bool has_open_subpath(SPItem *item)
{
    auto shape = cast<SPShape>(item);
    auto curve = shape ? shape->curve() : nullptr;
    if (!curve) return false;
    for (auto const &path : curve->get_pathvector()) {
        if (path.size_default() == 0) continue;
        if (!path.closed() && !Geom::are_near(path.initialPoint(), path.finalPoint(), 1e-3)) return true;
    }
    return false;
}

/// Exact copies stacked on top of each other: same kind, same bounds, same node count, same paint.
/// Returns the extra copies (every copy but the first in document order).
std::vector<SPItem *> duplicates(Scan const &s)
{
    std::vector<SPItem *> out;
    std::map<std::string, SPItem *> seen;
    for (auto const &e : s.leaves) {
        auto shape = cast<SPShape>(e.item);
        if (!shape || !shape->curve()) continue;
        auto bb = e.item->documentGeometricBounds();
        if (!bb) continue;
        size_t nodes = 0;
        for (auto const &p : shape->curve()->get_pathvector()) nodes += p.size_default();
        std::ostringstream key;
        key.imbue(std::locale::classic());
        key << e.item->tag() << '|' << std::llround(bb->left() * 100) << ',' << std::llround(bb->top() * 100)
            << ',' << std::llround(bb->right() * 100) << ',' << std::llround(bb->bottom() * 100) << '|' << nodes
            << '|' << stroke_of(e.item) << '|' << fill_of(e.item);
        if (!seen.emplace(key.str(), e.item).second) out.push_back(e.item);
    }
    return out;
}

void finish(Report &r)
{
    for (auto const &row : r.rows) {
        switch (row.status) {
            case Status::Pass: ++r.passed; break;
            case Status::Fix: ++r.to_fix; break;
            case Status::Staff: ++r.staff; break;
        }
    }
}

} // namespace

Report run(SPDocument *doc, Machine const *machine)
{
    Report r;
    if (!doc || !doc->getRoot()) return r;
    auto s = scan_document(doc);

    // 1. Page size fits the bed
    if (machine && machine->bed_w_mm > 0) {
        Row row{"page_size", "Page size fits the bed"};
        double w = doc->getWidth().value("mm"), h = doc->getHeight().value("mm");
        bool ok = w <= machine->bed_w_mm + 0.5 && h <= machine->bed_h_mm + 0.5;
        row.detail = fmt(w) + " × " + fmt(h) + " mm, " + (ok ? "inside " : "bigger than ") + fmt(machine->bed_w_mm) +
                     " × " + fmt(machine->bed_h_mm) + " mm." +
                     (ok ? "" : " Set the page size in Document Properties.");
        row.status = ok ? Status::Pass : Status::Fix;
        r.rows.push_back(row);
    }

    // 2. Everything on the page
    {
        Row row{"inside_page", "Everything is on the page"};
        auto off = fully_off_page(doc, s);
        auto part = partly_off_page(doc, s);
        if (off.empty() && part.empty()) {
            row.detail = "Nothing hangs over the edge.";
        } else {
            row.status = Status::Fix;
            std::string d;
            if (!off.empty()) d += plural(off.size(), "object is", "objects are") + " right off the page. ";
            if (!part.empty()) d += plural(part.size(), "object goes", "objects go") + " over the edge: move them in. ";
            row.detail = d + "The laser only sees what is on the page.";
            row.can_fix = !off.empty() && part.empty();
            row.fix_label = "Delete off-page objects";
            for (auto i : off) add_id(row, i);
            for (auto i : part) add_id(row, i);
        }
        r.rows.push_back(row);
    }

    // 3. Text turned into paths
    {
        Row row{"text", "Text is turned into paths"};
        auto t = texts(s);
        if (t.empty()) {
            row.detail = "No live text.";
        } else {
            row.status = Status::Fix;
            row.title = "Text is still editable";
            row.detail = plural(t.size(), "text object", "text objects") +
                         ". The laser can't read live text. Turn it into a path so it cuts the same every time.";
            row.can_fix = true;
            row.fix_label = "Fix it for me";
            for (auto i : t) add_id(row, i);
        }
        r.rows.push_back(row);
    }

    if (machine) {
        auto const &m = *machine;
        // 4. Cut and score lines thin enough
        {
            Row row{"stroke_width", "Cut and score lines are thin enough"};
            int lines = 0;
            for (auto const &e : s.leaves) lines += !is_text(e.item) && is_line_colour(stroke_of(e.item), m) ? 1 : 0;
            auto wide = too_wide(s, m);
            if (wide.empty()) {
                row.detail = plural(lines, "line", "lines") + " at " + fmt(std::max(m.cut_max_mm, m.score_max_mm)) +
                             " mm or less.";
            } else {
                row.status = Status::Fix;
                row.detail = plural(wide.size(), "line is", "lines are") + " too thick. Cut and score lines must be " +
                             fmt(m.cut_max_mm) + " mm or thinner, or the laser may treat them as engraving.";
                row.can_fix = true;
                row.fix_label = "Make them thin";
                for (auto i : wide) add_id(row, i);
            }
            r.rows.push_back(row);
        }

        // 5. Colours match the machine key
        {
            Row row{"colours", "Colours match the " + m.name + " key"};
            std::vector<SPItem *> bad;
            for (auto const &e : s.leaves) {
                if (is_text(e.item) || is<SPImage>(e.item)) continue;
                auto st = stroke_of(e.item);
                auto fi = fill_of(e.item);
                bool stroke_ok = st == "none" || is_line_colour(st, m);
                bool fill_ok = fi == "none" || fi == m.engrave_fill;
                if (!stroke_ok || !fill_ok) bad.push_back(e.item);
            }
            std::string key = "Cut " + m.cut_name + " (" + m.cut_stroke + "), score " + m.score_name + " (" +
                              m.score_stroke + "), engrave fill " + m.engrave_fill + ".";
            if (bad.empty()) {
                row.detail = key;
            } else {
                row.status = Status::Fix;
                row.detail = plural(bad.size(), "object uses", "objects use") +
                             " a colour the laser does not know. " + key;
                for (auto i : bad) add_id(row, i);
            }
            r.rows.push_back(row);
        }

        // 6. Cut paths closed
        {
            Row row{"closed", "Cut lines are closed shapes"};
            std::vector<SPItem *> open;
            for (auto const &e : s.leaves) {
                if (stroke_of(e.item) == m.cut_stroke && has_open_subpath(e.item)) open.push_back(e.item);
            }
            if (open.empty()) {
                row.detail = "Every cut goes all the way round.";
            } else {
                row.status = Status::Fix;
                row.detail = plural(open.size(), "cut line has", "cut lines have") +
                             " a gap, so the piece will not drop out. Join the end nodes with the Node tool.";
                for (auto i : open) add_id(row, i);
            }
            r.rows.push_back(row);
        }

        // 7. Not filled and cut at once
        {
            Row row{"fill_and_cut", "Nothing is both engraved and cut"};
            std::vector<SPItem *> both;
            for (auto const &e : s.leaves) {
                if (is_text(e.item)) continue;
                auto fi = fill_of(e.item);
                if (stroke_of(e.item) == m.cut_stroke && fi != "none") both.push_back(e.item);
            }
            if (both.empty()) {
                row.detail = "Cut shapes have no fill.";
            } else {
                row.status = Status::Fix;
                row.detail = plural(both.size(), "shape has", "shapes have") +
                             " a fill and a cut line. Remove the fill, or make a separate copy to engrave.";
                for (auto i : both) add_id(row, i);
            }
            r.rows.push_back(row);
        }
    }

    // 8. No duplicates
    {
        Row row{"duplicates", "No overlapping copies"};
        auto d = duplicates(s);
        if (d.empty()) {
            row.detail = "Nothing cuts twice.";
        } else {
            row.status = Status::Fix;
            row.detail = plural(d.size(), "object sits", "objects sit") +
                         " exactly on top of a copy. The laser would cut it twice and may burn through.";
            row.can_fix = true;
            row.fix_label = "Delete the extra copies";
            for (auto i : d) add_id(row, i);
        }
        r.rows.push_back(row);
    }

    // 9. Tiny objects
    if (machine && machine->min_feature_mm > 0) {
        Row row{"tiny", "No bits too small to cut"};
        double min_px = mm_to_px(machine->min_feature_mm);
        std::vector<SPItem *> tiny;
        for (auto const &e : s.leaves) {
            auto bb = e.item->documentVisualBounds();
            if (bb && bb->width() < min_px && bb->height() < min_px) tiny.push_back(e.item);
        }
        if (tiny.empty()) {
            row.detail = "Everything is at least " + fmt(machine->min_feature_mm) + " mm.";
        } else {
            row.status = Status::Fix;
            row.detail = plural(tiny.size(), "object is", "objects are") + " smaller than " +
                         fmt(machine->min_feature_mm) + " mm. Make them bigger or delete them (stray dots?).";
            for (auto i : tiny) add_id(row, i);
        }
        r.rows.push_back(row);
    }

    // 10. Hidden or locked
    {
        Row row{"hidden", "Nothing hidden or locked"};
        if (s.flagged.empty()) {
            row.detail = "What you see is what gets cut.";
        } else {
            row.status = Status::Fix;
            row.detail = plural(s.flagged.size(), "object or layer is", "objects or layers are") +
                         " hidden or locked. Hidden things can still be sent to the laser.";
            row.can_fix = true;
            row.fix_label = "Show and unlock them";
            for (auto i : s.flagged) add_id(row, i);
        }
        r.rows.push_back(row);
    }

    // 11. Staff
    if (machine) {
        Row row{"staff", "Settings checked by staff"};
        row.status = Status::Staff;
        row.detail = "Material, power, speed and air assist. A member of staff checks these with you.";
        r.rows.push_back(row);
    } else {
        Row row{"staff", "Machine not chosen"};
        row.status = Status::Staff;
        row.detail = "Pick a machine in the Welcome screen to check page size, colours and line widths. Staff will "
                     "check those by hand.";
        r.rows.push_back(row);
    }

    finish(r);
    return r;
}

std::string fix(Row const &row, SPDesktop *desktop, Machine const *machine)
{
    auto doc = desktop ? desktop->getDocument() : nullptr;
    if (!doc) return "No drawing open.";
    auto s = scan_document(doc);

    if (row.id == "text") {
        auto t = texts(s);
        auto sel = desktop->getSelection();
        if (t.empty() || !sel) return "No text to convert.";
        sel->clear();
        for (auto i : t) sel->add(i);
        // Same as Path > Object to Path, on this desktop's selection (it records its own undo step).
        sel->toCurves();
        auto left = texts(scan_document(doc)).size();
        if (left == t.size()) return "Couldn't convert the text. Try Path \u203A Object to Path.";
        return "Turned " + plural(t.size() - left, "text object", "text objects") + " into paths.";
    }
    if (row.id == "inside_page") {
        auto off = fully_off_page(doc, s);
        for (auto i : off) i->deleteObject();
        if (!off.empty()) DocumentUndo::done(doc, "Pre-flight: delete off-page objects", "");
        return "Deleted " + plural(off.size(), "object", "objects") + " off the page.";
    }
    if (row.id == "duplicates") {
        auto d = duplicates(s);
        for (auto i : d) i->deleteObject();
        if (!d.empty()) DocumentUndo::done(doc, "Pre-flight: delete duplicate copies", "");
        return "Deleted " + plural(d.size(), "extra copy", "extra copies") + ".";
    }
    if (row.id == "stroke_width" && machine) {
        auto wide = too_wide(s, *machine);
        for (auto i : wide) {
            bool cut = stroke_of(i) == machine->cut_stroke;
            double target_mm = cut ? machine->cut_max_mm : machine->score_max_mm;
            double scale = i->i2doc_affine().descrim();
            if (scale <= 0 || !i->getRepr()) continue;
            char buf[G_ASCII_DTOSTR_BUF_SIZE];
            g_ascii_dtostr(buf, sizeof(buf), mm_to_px(target_mm) / scale);
            auto css = sp_repr_css_attr_new();
            sp_repr_css_set_property(css, "stroke-width", buf);
            sp_repr_css_change(i->getRepr(), css, "style");
            sp_repr_css_attr_unref(css);
        }
        if (!wide.empty()) DocumentUndo::done(doc, "Pre-flight: thin cut and score lines", "");
        return "Made " + plural(wide.size(), "line", "lines") + " thin enough.";
    }
    if (row.id == "hidden") {
        for (auto i : s.flagged) {
            if (i->isHidden()) i->setHidden(false);
            if (i->getAttribute("sodipodi:insensitive")) i->setLocked(false);
        }
        if (!s.flagged.empty()) DocumentUndo::done(doc, "Pre-flight: show and unlock", "");
        return "Showed and unlocked " + plural(s.flagged.size(), "object", "objects") + ". Check they should be cut.";
    }
    return "This one needs fixing by hand.";
}

void show(Row const &row, SPDesktop *desktop)
{
    auto doc = desktop ? desktop->getDocument() : nullptr;
    auto sel = desktop ? desktop->getSelection() : nullptr;
    if (!doc || !sel) return;
    sel->clear();
    for (auto const &id : row.ids) {
        if (auto obj = doc->getObjectById(id)) {
            auto item = cast<SPItem>(obj);
            if (item && !item->isLocked()) sel->add(obj);
        }
    }
}

} // namespace Inkscape::Tutorial::Preflight
