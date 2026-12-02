// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: shared look. See tmr-ui.h.
 */

#include "tutorial/tmr-ui.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <regex>
#include <utility>

#include <gdkmm/screen.h>
#include <gtkmm/cssprovider.h>
#include <gtkmm/settings.h>
#include <gtkmm/stylecontext.h>
#include <gtkmm/widget.h>

#include "preferences.h"
#include "tutorial/tutorial-manager.h"

namespace Inkscape::Tutorial::UiKit {

namespace {

// Light, dark. Same values as the Tutorial panel.
struct Tokens
{
    char const *surface, *ink, *text2, *border, *newtint;
};
constexpr Tokens LIGHT = {"#FFFFFF", "#1A1A1A", "#5E5E5E", "#E3E3E1", "#FBF3C2"};
constexpr Tokens DARK = {"#1E1E1E", "#F2F2F2", "#A9A9A9", "#333333", "#3A3305"};

std::string build_css(Tokens const &t)
{
    // clang-format off
    std::string css = R"(
/* Tool bar: newly unlocked tool, demo target */
.tmr-tool-new { background-image: none; background-color: @newtint; box-shadow: inset 0 0 0 1px #EBCA02; border-color: #EBCA02; }
.tmr-demo-target { box-shadow: 0 0 0 3px #EBCA02, 0 0 12px 2px rgba(235, 202, 2, 0.6); }

/* Locked tooltip (ink, 236 wide) */
.tmr-tip { background-color: #1A1A1A; padding: 10px 12px; border-radius: 6px; min-width: 212px; }
.tmr-tip-lock { color: #EBCA02; }
.tmr-tip-title { color: #F2F2F2; font-weight: 700; }
.tmr-tip-body { color: #D6D6D6; }
.tmr-tip-meta { color: #9A9A9A; font-size: 10.4pt; }

/* Celebration toast */
.tmr-toast { background-color: @surface; border: 1px solid @border; border-radius: 12px; box-shadow: 0 8px 18px rgba(0, 0, 0, 0.15); }
.tmr-toast-title { color: @ink; font-weight: 700; font-size: 16.9pt; }
.tmr-toast-body { color: @text2; }

/* Unlock callout */
.tmr-callout { background-color: #1A1A1A; border-radius: 10px; padding: 16px; box-shadow: 0 6px 16px rgba(0, 0, 0, 0.25); }
.tmr-callout-icon { background-color: #EBCA02; border-radius: 8px; min-width: 40px; min-height: 40px; }
.tmr-callout-eyebrow { color: #EBCA02; font-weight: 700; font-size: 9.8pt; letter-spacing: 1px; }
.tmr-callout-title { color: #F2F2F2; font-weight: 700; font-size: 15.6pt; }
.tmr-callout-body { color: #D6D6D6; }
.tmr-btn-yellow, .tmr-btn-yellow label { background-image: none; background-color: #EBCA02; color: #1A1A1A; border: none; border-radius: 6px; box-shadow: none; text-shadow: none; font-weight: 700; }
.tmr-btn-yellow { padding: 4px 12px; min-height: 28px; }
.tmr-btn-yellow label { padding: 0; }
.tmr-btn-ghost, .tmr-btn-ghost label { background-image: none; background-color: transparent; color: #F2F2F2; box-shadow: none; text-shadow: none; font-weight: 700; }
.tmr-btn-ghost { border: 1px solid #3A3A3A; border-radius: 6px; padding: 4px 12px; min-height: 28px; }
.tmr-btn-ghost label { border: none; }

/* Demo controls pill */
.tmr-pill { background-color: #1A1A1A; border-radius: 24px; padding: 6px 6px 6px 14px; box-shadow: 0 6px 16px rgba(0, 0, 0, 0.25); }
.tmr-pill-title { color: #F2F2F2; font-weight: 700; }
.tmr-pill-time { color: #9A9A9A; font-size: 10.4pt; }
.tmr-pill-btn, .tmr-pill-btn label { background-image: none; background-color: #2A2A2A; color: #F2F2F2; box-shadow: none; text-shadow: none; font-weight: 700; }
.tmr-pill-btn { border: none; border-radius: 16px; min-height: 30px; padding: 0 12px; }
.tmr-pill-primary, .tmr-pill-primary label { background-color: #EBCA02; color: #1A1A1A; }

/* Title strip */
.tmr-strip { background-color: #1A1A1A; padding: 4px 16px; min-height: 32px; }
.tmr-strip-badge { background-color: #EBCA02; color: #1A1A1A; font-weight: 800; font-size: 10.4pt; padding: 1px 6px; border-radius: 3px; }
.tmr-strip-name { color: #F2F2F2; font-weight: 700; }
.tmr-strip-chip { background-color: #2A2A2A; border-radius: 11px; padding: 2px 10px; }
.tmr-strip-chip-icon { color: #EBCA02; }
.tmr-strip-chip-text { color: #F2F2F2; font-size: 11.1pt; }
.tmr-strip-label { color: #BDBDBD; font-size: 11.1pt; }
.tmr-strip switch { background-image: none; background-color: #3A3A3A; border: none; min-height: 16px; }
.tmr-strip switch:checked { background-color: #EBCA02; }
.tmr-strip switch slider { background-image: none; background-color: #F2F2F2; border: none; min-width: 12px; min-height: 12px; }
.tmr-strip switch:checked slider { background-color: #1A1A1A; }
.tmr-avatar { background-image: none; background-color: #333333; color: #EBCA02; border: none; box-shadow: none; border-radius: 13px; min-width: 26px; min-height: 26px; padding: 0 8px; font-weight: 700; font-size: 10.4pt; }
.tmr-avatar:hover { background-color: #4A4A4A; }
.tmr-avatar-empty { color: #F2F2F2; font-weight: 400; }
)";
    // clang-format on
    std::pair<char const *, char const *> const map[] = {
        {"@surface", t.surface}, {"@ink", t.ink}, {"@text2", t.text2}, {"@border", t.border}, {"@newtint", t.newtint}};
    for (auto const &[key, val] : map) {
        css = std::regex_replace(css, std::regex(key + std::string("\\b")), val);
    }
    return css;
}

std::string strip_markup(std::string const &s)
{
    return std::regex_replace(s, std::regex("<[^>]*>"), "");
}

} // namespace

void ensure_css()
{
    // Reloaded when the learner switches light/dark.
    static Glib::RefPtr<Gtk::CssProvider> css;
    static std::unique_ptr<Preferences::PreferencesObserver> dark_observer;
    if (css) return;
    css = Gtk::CssProvider::create();
    auto reload = [] {
        try {
            css->load_from_data(build_css(dark() ? DARK : LIGHT));
        } catch (Glib::Error const &e) {
            g_warning("TMR tutorial CSS: %s", e.what().c_str());
        }
    };
    reload();
    Gtk::StyleContext::add_provider_for_screen(Gdk::Screen::get_default(), css,
                                               GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    dark_observer = Preferences::get()->createObserver("/theme/preferDarkTheme", reload);
}

bool dark()
{
    return Preferences::get()->getBool("/theme/preferDarkTheme", false);
}

bool animations_enabled()
{
    auto settings = Gtk::Settings::get_default();
    return !settings || settings->property_gtk_enable_animations().get_value();
}

void add_class(Gtk::Widget &widget, char const *name)
{
    widget.get_style_context()->add_class(name);
}

void set_class(Gtk::Widget &widget, char const *name, bool on)
{
    auto ctx = widget.get_style_context();
    if (on) {
        ctx->add_class(name);
    } else {
        ctx->remove_class(name);
    }
}

void set_rgb(Cairo::RefPtr<Cairo::Context> const &cr, unsigned rgb, double alpha)
{
    cr->set_source_rgba(((rgb >> 16) & 0xff) / 255.0, ((rgb >> 8) & 0xff) / 255.0, (rgb & 0xff) / 255.0, alpha);
}

void rounded_rect(Cairo::RefPtr<Cairo::Context> const &cr, double x, double y, double w, double h, double r)
{
    r = std::min({r, w / 2, h / 2});
    cr->begin_new_sub_path();
    cr->arc(x + w - r, y + r, r, -M_PI / 2, 0);
    cr->arc(x + w - r, y + h - r, r, 0, M_PI / 2);
    cr->arc(x + r, y + h - r, r, M_PI / 2, M_PI);
    cr->arc(x + r, y + r, r, M_PI, 3 * M_PI / 2);
    cr->close_path();
}

std::string step_name(std::string const &say)
{
    // Same rule as the panel: the first sentence is the title when it has no markup.
    std::string first = say;
    auto nl = say.find('\n');
    auto dot = say.find(". ");
    if (nl != std::string::npos && say.substr(0, nl).find('<') == std::string::npos) {
        first = say.substr(0, nl); // the outcome line
    } else if (dot != std::string::npos && say.substr(0, dot).find('<') == std::string::npos) {
        first = say.substr(0, dot + 1);
    }
    auto plain = strip_markup(first);
    while (!plain.empty() && (plain.back() == '.' || plain.back() == ' ' || plain.back() == '\n')) {
        plain.pop_back();
    }
    return plain;
}

std::string lesson_number(std::string const &lesson_id)
{
    std::smatch m;
    if (std::regex_search(lesson_id, m, std::regex(R"(^L(\d+)-(\d+))"))) {
        return "Lesson " + std::to_string(std::stoi(m[1])) + "." + std::to_string(std::stoi(m[2]));
    }
    return "";
}

std::string tool_title(Glib::ustring const &inkscape_tool)
{
    auto &m = Manager::get();
    if (auto info = m.tool_for_target("tool", inkscape_tool.raw())) {
        return m.friendly_label(info->name);
    }
    static std::map<std::string, std::string> const names = {
        {"Select", "Select tool"},       {"Node", "Node tool"},           {"Booleans", "Shape builder"},
        {"Rect", "Rectangle tool"},      {"Arc", "Ellipse tool"},         {"Star", "Star and polygon"},
        {"3DBox", "3D box tool"},        {"Spiral", "Spiral tool"},       {"Pen", "Pen tool"},
        {"Pencil", "Pencil tool"},       {"Calligraphic", "Calligraphy tool"}, {"Text", "Text tool"},
        {"Gradient", "Gradient tool"},   {"Mesh", "Mesh tool"},           {"Dropper", "Dropper tool"},
        {"PaintBucket", "Paint bucket"}, {"Tweak", "Tweak tool"},         {"Spray", "Spray tool"},
        {"Eraser", "Eraser tool"},       {"Connector", "Connector tool"}, {"LPETool", "LPE tool"},
        {"Measure", "Measure tool"},     {"Zoom", "Zoom tool"},           {"Pages", "Pages tool"},
        {"Marker", "Marker tool"},
    };
    auto it = names.find(inkscape_tool.raw());
    return it != names.end() ? it->second : inkscape_tool.raw() + " tool";
}

} // namespace Inkscape::Tutorial::UiKit
