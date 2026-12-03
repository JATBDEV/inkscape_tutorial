// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: shared look for the screens dialogs. See tutorial-style.h.
 */

#include "ui/dialog/tutorial-style.h"

#include <regex>
#include <utility>

#include <gdkmm/screen.h>
#include <gtkmm/cssprovider.h>
#include <gtkmm/stylecontext.h>

#include "preferences.h"
#include "ui/pack.h"

namespace Inkscape::UI::Dialog::TutorialStyle {

namespace {

// Same tokens as the tutorial panel (tutorial-panel.cpp), plus a yellow tint
// for selected radio cards. Order: light, dark.
struct Tokens
{
    char const *surface, *muted, *ink, *text2, *text3, *border, *teal, *tealtint, *cobalt, *cobalttint, *amber,
        *ambertint, *yellowtint, *primary_bg, *primary_fg;
};
constexpr Tokens LIGHT = {"#FFFFFF", "#F0F0EE", "#1A1A1A", "#5E5E5E", "#8C8C8C", "#E3E3E1", "#0E7C70", "#E1F3F0",
                          "#2350C4", "#E6ECFB", "#B36A00", "#FDF0DC", "#FCF5CC", "#1A1A1A", "#EBCA02"};
constexpr Tokens DARK = {"#1E1E1E", "#262626", "#F2F2F2", "#A9A9A9", "#7A7A7A", "#333333", "#33B8A8", "#0F2F2B",
                         "#6B8EF2", "#18213D", "#F0A83C", "#3A2808", "#3A3306", "#EBCA02", "#1A1A1A"};

Tokens const &tokens()
{
    return dark() ? DARK : LIGHT;
}

std::string build_css(Tokens const &t)
{
    // clang-format off
    std::string css = R"(
.tmrs-dialog { background-color: @surface; font-size: 11.5pt; }
.tmrs-header { background-color: #1A1A1A; padding: 14px 18px 12px 18px; }
.tmrs-eyebrow { color: #EBCA02; font-weight: 700; font-size: 10.4pt; letter-spacing: 1px; }
.tmrs-header-title { color: #F2F2F2; font-family: "Archivo", sans-serif; font-weight: 700; font-size: 16.9pt; }
.tmrs-header-meta { color: #A9A9A9; font-size: 10.4pt; }
.tmrs-body { padding: 16px 18px; }
.tmrs-h1 { color: @ink; font-family: "Archivo", sans-serif; font-weight: 700; font-size: 22.1pt; }
.tmrs-h2 { color: @ink; font-family: "Archivo", sans-serif; font-weight: 700; font-size: 15.6pt; }
.tmrs-section { color: @text3; font-size: 10.4pt; font-weight: 700; letter-spacing: 1px; }
.tmrs-text { color: @ink; }
.tmrs-text2 { color: @text2; }
.tmrs-small { color: @text3; font-size: 10.4pt; }
.tmrs-bold { color: @ink; font-weight: 700; }
.tmrs-stepnum { background-color: @ink; color: @surface; border-radius: 10px; min-width: 20px; min-height: 20px; font-weight: 700; font-size: 10.4pt; }

.tmrs-continue { background-color: #1A1A1A; border-radius: 10px; padding: 14px 16px; }
.tmrs-continue-eyebrow { color: #EBCA02; font-weight: 700; font-size: 10.4pt; letter-spacing: 1px; }
.tmrs-continue-title { color: #F2F2F2; font-family: "Archivo", sans-serif; font-weight: 700; font-size: 15.6pt; }
.tmrs-continue-meta { color: #BDBDBD; font-size: 10.4pt; }
.tmrs-yellow { background-image: none; background-color: #EBCA02; color: #1A1A1A; border: none; border-radius: 6px; min-height: 32px; font-weight: 700; box-shadow: none; }

.tmrs-radio { background-image: none; background-color: @surface; border: 1px solid @border; border-radius: 10px; padding: 10px 12px; box-shadow: none; }
.tmrs-radio:hover { border-color: @ink; }
.tmrs-radio-on { background-color: @yellowtint; border: 2px solid #EBCA02; }
.tmrs-radio-on:hover { border-color: #EBCA02; }

.tmrs-chip { background-image: none; background-color: @surface; color: @ink; border: 1px solid @border; border-radius: 14px; padding: 2px 10px; min-height: 24px; font-weight: 700; font-size: 11.7pt; box-shadow: none; }
.tmrs-chip-on { background-color: @primary_bg; color: @primary_fg; border-color: @primary_bg; }

.tmrs-track { color: @text3; font-size: 10.4pt; font-weight: 700; letter-spacing: 1px; }
.tmrs-arrow { color: @text3; }
.tmrs-module { background-image: none; background-color: @surface; border: 1px solid @border; border-radius: 10px; padding: 12px 14px; box-shadow: none; }
.tmrs-module:hover { border-color: @ink; }
.tmrs-module-done { border-color: @teal; }
.tmrs-module-selected { border: 2px solid @cobalt; }
.tmrs-tag-done { color: @teal; font-weight: 700; font-size: 10.4pt; }
.tmrs-tag-progress { color: @cobalt; font-weight: 700; font-size: 10.4pt; }
.tmrs-tag-ready { color: @ink; font-weight: 700; font-size: 10.4pt; }
.tmrs-tag-locked { color: @text3; font-weight: 700; font-size: 10.4pt; }
.tmrs-tag-soon { color: @text3; font-weight: 700; font-size: 10.4pt; font-style: italic; }
.tmrs-detail { background-color: @muted; border-top: 1px solid @border; padding: 14px 18px; }
.tmrs-lesson-done { color: @teal; }
.tmrs-lesson-now { color: @ink; font-weight: 700; }
.tmrs-lesson-future { color: @text2; }

.tmrs-row { border-bottom: 1px solid @border; padding: 10px 6px; }
.tmrs-row-fix { background-color: @ambertint; border-radius: 6px; border-bottom-color: transparent; }
.tmrs-icon-pass { color: @teal; font-weight: 700; }
.tmrs-icon-fix { color: @amber; font-weight: 700; }
.tmrs-icon-staff { color: @cobalt; font-weight: 700; }
.tmrs-count-pass { color: @teal; background-color: @tealtint; border-radius: 10px; padding: 1px 8px; font-weight: 700; font-size: 10.4pt; }
.tmrs-count-fix { color: @amber; background-color: @ambertint; border-radius: 10px; padding: 1px 8px; font-weight: 700; font-size: 10.4pt; }
.tmrs-count-staff { color: @cobalt; background-color: @cobalttint; border-radius: 10px; padding: 1px 8px; font-weight: 700; font-size: 10.4pt; }
.tmrs-signoff { background-color: @cobalttint; border-radius: 10px; padding: 12px 14px; }
.tmrs-gate { color: @amber; font-weight: 700; font-size: 10.4pt; }
.tmrs-error { color: @amber; font-weight: 700; }
.tmrs-ok { color: @teal; font-weight: 700; }

.tmrs-footer { background-color: @surface; border-top: 1px solid @border; padding: 12px 18px; }
.tmrs-primary { background-image: none; background-color: @primary_bg; color: @primary_fg; border: none; border-radius: 6px; min-height: 36px; font-weight: 700; box-shadow: none; }
.tmrs-primary:disabled { background-color: @muted; color: @text3; }
.tmrs-outline { background-image: none; background-color: @surface; color: @ink; border: 1px solid @ink; border-radius: 6px; min-height: 30px; font-weight: 700; box-shadow: none; }
.tmrs-outline:disabled { border-color: @border; color: @text3; }
.tmrs-link { color: @ink; background-image: none; background-color: transparent; border: none; box-shadow: none; padding: 0; min-height: 0; text-decoration-line: underline; }
.tmrs-link:disabled { color: @text3; }
)";
    // clang-format on
    // Longest names first so "@amber" does not eat "@ambertint".
    std::pair<char const *, char const *> const map[] = {
        {"@primary_bg", t.primary_bg}, {"@primary_fg", t.primary_fg}, {"@yellowtint", t.yellowtint},
        {"@cobalttint", t.cobalttint}, {"@ambertint", t.ambertint},   {"@tealtint", t.tealtint},
        {"@surface", t.surface},       {"@muted", t.muted},           {"@border", t.border},
        {"@cobalt", t.cobalt},         {"@amber", t.amber},           {"@teal", t.teal},
        {"@text2", t.text2},           {"@text3", t.text3},           {"@ink", t.ink}};
    for (auto const &[key, val] : map) {
        css = std::regex_replace(css, std::regex(key + std::string("\\b")), val);
    }
    return css;
}

} // namespace

bool dark()
{
    return Preferences::get()->getBool("/theme/preferDarkTheme", false);
}

char const *token(char const *name)
{
    auto const &t = tokens();
    std::string n = name;
    if (n == "teal") return t.teal;
    if (n == "amber") return t.amber;
    if (n == "cobalt") return t.cobalt;
    if (n == "text2") return t.text2;
    if (n == "text3") return t.text3;
    return t.ink;
}

void ensure_css()
{
    // Reloaded when the learner switches light/dark.
    static Glib::RefPtr<Gtk::CssProvider> css;
    static std::unique_ptr<Preferences::PreferencesObserver> dark_observer;
    if (css) return;
    css = Gtk::CssProvider::create();
    auto reload = [] {
        try {
            css->load_from_data(build_css(tokens()));
        } catch (Glib::Error const &e) {
            g_warning("Tutorial screens CSS: %s", e.what().c_str());
        }
    };
    reload();
    Gtk::StyleContext::add_provider_for_screen(Gdk::Screen::get_default(), css,
                                               GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    dark_observer = Preferences::get()->createObserver("/theme/preferDarkTheme", reload);
}

void cls(Gtk::Widget &w, char const *name)
{
    w.get_style_context()->add_class(name);
}

void uncls(Gtk::Widget &w, char const *name)
{
    w.get_style_context()->remove_class(name);
}

Gtk::Label &wrap(Gtk::Label &l, char const *css_class, int max_chars)
{
    l.set_line_wrap(true);
    l.set_xalign(0.0);
    l.set_max_width_chars(max_chars);
    if (css_class) cls(l, css_class);
    return l;
}

Gtk::Label *label(std::string const &text, char const *css_class, bool wrapped)
{
    auto l = Gtk::make_managed<Gtk::Label>(text);
    if (wrapped) {
        wrap(*l, css_class);
    } else {
        l->set_xalign(0.0);
        if (css_class) cls(*l, css_class);
    }
    return l;
}

void clear(Gtk::Box &box)
{
    for (auto child : box.get_children()) {
        box.remove(*child); // children are managed, so removing frees them
    }
}

} // namespace Inkscape::UI::Dialog::TutorialStyle
