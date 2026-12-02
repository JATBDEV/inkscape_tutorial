// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: Laser pre-flight dialog. See laser-preflight.h.
 */

#include "ui/dialog/laser-preflight.h"

#include <cstdio>

#include <glib/gstdio.h>
#include <glibmm/datetime.h>
#include <glibmm/main.h>
#include <glibmm/miscutils.h>

#include "desktop.h"
#include "document.h"
#include "file.h"
#include "inkscape-window.h"
#include "io/resource.h"
#include "tutorial/curriculum.h"
#include "ui/dialog/tutorial-style.h"
#include "ui/pack.h"

namespace Inkscape::UI::Dialog {

using Tutorial::Curriculum;
using namespace Tutorial::Preflight;
using namespace TutorialStyle;

namespace {

// PLACEHOLDER staff check: one shared PIN in preferences (default "0000").
// Replace with real staff accounts (TMR sync) before this is used for real induction sign-off.
constexpr char const *PREF_STAFF_PIN = "/tutorial/staff_pin";
constexpr char const *DEFAULT_STAFF_PIN = "0000";
constexpr char const *SIGNOFF_LOG = "tmr-laser-signoff.log";

std::string one_line(std::string s)
{
    for (auto &ch : s) {
        if (ch == '\t' || ch == '\n' || ch == '\r') ch = ' ';
    }
    return s;
}

/// Icon + word, never colour alone.
void status_label(Gtk::Label &l, Status s)
{
    switch (s) {
        case Status::Pass:
            l.set_text("✔ Pass");
            cls(l, "tmrs-icon-pass");
            break;
        case Status::Fix:
            l.set_text("⚠ Needs fixing");
            cls(l, "tmrs-icon-fix");
            break;
        case Status::Staff:
            l.set_text("◆ Staff check");
            cls(l, "tmrs-icon-staff");
            break;
    }
}

} // namespace

LaserPreflight::LaserPreflight()
    : DialogBase("/dialogs/laser-preflight", "LaserPreflight")
{
    ensure_css();
    cls(*this, "tmrs-dialog");

    cls(_body, "tmrs-body");
    _body.set_spacing(10);
    _eyebrow.set_xalign(0.0);
    cls(_eyebrow, "tmrs-section");
    wrap(_title, "tmrs-h1");
    _title.set_text("Laser pre-flight check");

    _file.set_xalign(0.0);
    _file.set_ellipsize(Pango::ELLIPSIZE_MIDDLE);
    cls(_file, "tmrs-bold");
    _recheck.set_label("↻ Check again");
    cls(_recheck, "tmrs-link");
    _recheck.signal_clicked().connect([this] { run_checks(); });
    _file_row.set_spacing(8);
    UI::pack_start(_file_row, _file, true, true);
    UI::pack_end(_file_row, _recheck, false, false);

    _counts.set_spacing(6);
    wrap(_status, "tmrs-text2");
    _rows.set_spacing(4);

    // Staff sign-off
    cls(_signoff, "tmrs-signoff");
    _signoff.set_spacing(8);
    _signoff_title.set_text("Staff sign-off");
    _signoff_title.set_xalign(0.0);
    cls(_signoff_title, "tmrs-bold");
    _gate.set_xalign(1.0);
    UI::pack_start(_signoff_head, _signoff_title, true, true);
    UI::pack_end(_signoff_head, _gate, false, false);
    _staff.set_placeholder_text("Staff name");
    _pin.set_placeholder_text("Staff PIN");
    _pin.set_visibility(false);
    _pin.set_input_purpose(Gtk::INPUT_PURPOSE_PIN);
    _pin.signal_activate().connect(sigc::mem_fun(*this, &LaserPreflight::on_sign_off));
    wrap(_pin_note, "tmrs-small");
    _pin_note.set_text("Placeholder check: one shared PIN set in preferences (" + std::string(PREF_STAFF_PIN) +
                       "). Staff accounts come later.");
    _export_btn.set_label("Sign off and export…");
    cls(_export_btn, "tmrs-primary");
    _export_btn.signal_clicked().connect(sigc::mem_fun(*this, &LaserPreflight::on_sign_off));
    wrap(_result, "tmrs-text2");
    for (auto w : std::vector<Gtk::Widget *>{&_signoff_head, &_staff, &_pin, &_pin_note, &_export_btn, &_result}) {
        UI::pack_start(_signoff, *w, false, false);
    }

    for (auto w : std::vector<Gtk::Widget *>{&_eyebrow, &_title, &_file_row, &_counts, &_status, &_rows, &_signoff}) {
        UI::pack_start(_body, *w, false, false);
    }
    _signoff.set_margin_top(8);
    _scroll.add(_body);
    _scroll.set_policy(Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC);
    UI::pack_start(*this, _scroll, true, true);

    _machine_obs = Preferences::get()->createObserver(Tutorial::PREF_MACHINE, [this] { queue_run(0); });

    show_all_children();
    // Shown only when there is something to say; the dock's show_all() must not reveal them empty.
    _status.set_no_show_all(true);
    _result.set_no_show_all(true);
    _status.hide();
    _result.hide();
    run_checks();
}

LaserPreflight::~LaserPreflight()
{
    _doc_modified.disconnect();
    _timer.disconnect();
}

void LaserPreflight::documentReplaced()
{
    _doc_modified.disconnect();
    if (auto doc = getDocument()) {
        // Re-check shortly after edits stop, so rows tick over as the learner fixes things.
        _doc_modified = doc->connectModified([this](unsigned) { queue_run(700); });
    }
    _result.hide();
    queue_run(0);
}

void LaserPreflight::queue_run(int delay_ms)
{
    _timer.disconnect();
    _timer = Glib::signal_timeout().connect(
        [this] {
            run_checks();
            return false;
        },
        delay_ms);
}

void LaserPreflight::run_checks()
{
    auto &c = Curriculum::get();
    auto machine = c.chosen_machine();
    auto doc = getDocument();
    _report = doc ? Tutorial::Preflight::run(doc, machine) : Report{};

    std::string eyebrow = "BEFORE YOU EXPORT · " + (machine ? machine->name : std::string("NO MACHINE CHOSEN"));
    for (auto &ch : eyebrow) ch = g_ascii_toupper(ch);
    _eyebrow.set_text(eyebrow);
    if (doc) {
        auto name = doc->getDocumentName();
        _file.set_text(name ? name : "Untitled drawing");
    } else {
        _file.set_text("No drawing open");
    }

    clear(_counts);
    auto add_count = [this](int n, char const *word, char const *css) {
        auto l = Gtk::make_managed<Gtk::Label>(std::to_string(n) + " " + word);
        cls(*l, css);
        UI::pack_start(_counts, *l, false, false);
    };
    add_count(_report.passed, "passed", "tmrs-count-pass");
    add_count(_report.to_fix, "to fix", "tmrs-count-fix");
    add_count(_report.staff, "for staff", "tmrs-count-staff");
    _counts.show_all();

    if (!c.error().empty()) {
        _status.set_text(c.error());
        _status.show();
    }
    fill_rows();
    update_gate();
}

void LaserPreflight::fill_rows()
{
    clear(_rows);
    for (auto const &row : _report.rows) {
        auto line = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_VERTICAL, 3);
        cls(*line, "tmrs-row");
        if (row.status == Status::Fix) cls(*line, "tmrs-row-fix");

        auto head = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_HORIZONTAL, 8);
        auto title = label(row.title, "tmrs-bold");
        auto state = Gtk::make_managed<Gtk::Label>();
        status_label(*state, row.status);
        state->set_valign(Gtk::ALIGN_START);
        UI::pack_start(*head, *title, true, true);
        UI::pack_end(*head, *state, false, false);
        UI::pack_start(*line, *head, false, false);
        UI::pack_start(*line, *label(row.detail, "tmrs-text2"), false, false);

        if (row.status == Status::Fix && (row.can_fix || !row.ids.empty())) {
            auto actions = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_HORIZONTAL, 12);
            actions->set_margin_top(4);
            if (row.can_fix) {
                auto fix = Gtk::make_managed<Gtk::Button>(row.fix_label.empty() ? "Fix it for me" : row.fix_label);
                cls(*fix, "tmrs-primary");
                fix->signal_clicked().connect([this, row] { on_fix(row); });
                UI::pack_start(*actions, *fix, false, false);
            }
            if (!row.ids.empty()) {
                auto show_btn = Gtk::make_managed<Gtk::Button>("Show me");
                cls(*show_btn, "tmrs-link");
                show_btn->set_tooltip_text("Select these objects on the canvas");
                show_btn->signal_clicked().connect([this, row] { Tutorial::Preflight::show(row, getDesktop()); });
                UI::pack_start(*actions, *show_btn, false, false);
            }
            UI::pack_start(*line, *actions, false, false);
        }
        UI::pack_start(_rows, *line, false, false);
    }
    _rows.show_all();
}

void LaserPreflight::update_gate()
{
    int n = _report.to_fix;
    bool have_doc = getDocument() != nullptr;
    if (n > 0) {
        _gate.set_text("Fix " + std::to_string(n) + (n == 1 ? " item" : " items") + " first");
        cls(_gate, "tmrs-gate");
        uncls(_gate, "tmrs-ok");
    } else {
        _gate.set_text(have_doc ? "✔ Ready for sign-off" : "");
        cls(_gate, "tmrs-ok");
        uncls(_gate, "tmrs-gate");
    }
    // The export button stays locked until every amber item is fixed.
    _export_btn.set_sensitive(have_doc && n == 0);
}

void LaserPreflight::on_fix(Row const &row)
{
    auto msg = Tutorial::Preflight::fix(row, getDesktop(), Curriculum::get().chosen_machine());
    _status.set_text(msg);
    _status.show();
    queue_run(0);
}

void LaserPreflight::on_sign_off()
{
    auto show_result = [this](std::string const &text, bool ok) {
        _result.set_text(text);
        cls(_result, ok ? "tmrs-ok" : "tmrs-error");
        uncls(_result, ok ? "tmrs-error" : "tmrs-ok");
        _result.show();
    };

    run_checks(); // the drawing may have changed since the last run
    if (_report.to_fix > 0) {
        show_result("Fix the amber items first.", false);
        return;
    }
    auto staff = one_line(_staff.get_text().raw());
    if (staff.empty()) {
        show_result("Staff: type your name.", false);
        _staff.grab_focus();
        return;
    }
    // PLACEHOLDER: shared PIN from preferences, see PREF_STAFF_PIN above.
    auto pin = Preferences::get()->getString(PREF_STAFF_PIN, DEFAULT_STAFF_PIN);
    if (_pin.get_text() != pin) {
        show_result("That PIN is not right. Ask a member of staff.", false);
        _pin.set_text("");
        _pin.grab_focus();
        return;
    }
    auto win = getDesktop() ? getDesktop()->getInkscapeWindow() : nullptr;
    if (!win) return;

    // The normal File > Save a Copy flow (same as the win.document-save-copy action),
    // called directly so we know whether the learner actually saved.
    if (!sp_file_save_a_copy(*win, nullptr, nullptr)) {
        show_result("Export cancelled. Nothing was logged.", false);
        return;
    }
    _pin.set_text("");
    if (write_log(staff)) {
        show_result("Signed off by " + staff + " and exported. Logged in " + std::string(SIGNOFF_LOG) + ".", true);
    } else {
        show_result("Exported, but the sign-off log could not be written. Tell staff.", false);
    }
}

/// Append "time<TAB>staff<TAB>machine<TAB>file<TAB>copy" to the log in the profile folder.
bool LaserPreflight::write_log(std::string const &staff)
{
    auto doc = getDocument();
    auto machine = Curriculum::get().chosen_machine();
    std::string file = doc && doc->getDocumentFilename() ? doc->getDocumentFilename() : "(unsaved drawing)";
    // Save a Copy remembers where it saved in this preference.
    std::string copy = Preferences::get()->getString("/dialogs/save_copy/path").raw();
    std::string line = Glib::DateTime::create_now_local().format("%Y-%m-%d %H:%M:%S").raw() + "\tstaff=" + staff +
                       "\tmachine=" + one_line(machine ? machine->name : "not chosen") + "\tfile=" + one_line(file) +
                       "\tcopy=" + one_line(copy) + "\n";
    auto path = IO::Resource::profile_path(SIGNOFF_LOG);
    FILE *f = g_fopen(path.c_str(), "ab");
    if (!f) {
        g_warning("Laser pre-flight: could not open %s", path.c_str());
        return false;
    }
    bool ok = std::fwrite(line.data(), 1, line.size(), f) == line.size();
    ok = std::fclose(f) == 0 && ok;
    return ok;
}

} // namespace Inkscape::UI::Dialog
