// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: shared look for the canvas and tool bar extras
 * (colour tokens, one CSS provider, small drawing helpers).
 *
 * Tokens come from pen.dev/tmr-inkscape-trainer.pen and match
 * ui/dialog/tutorial-panel.cpp.
 */
#ifndef SEEN_TUTORIAL_TMR_UI_H
#define SEEN_TUTORIAL_TMR_UI_H

#include <string>

#include <cairomm/context.h>
#include <glibmm/ustring.h>

namespace Gtk {
class Widget;
} // namespace Gtk

namespace Inkscape::Tutorial::UiKit {

// Brand colours as 0xRRGGBB.
constexpr unsigned YELLOW = 0xEBCA02;
constexpr unsigned INK = 0x1A1A1A;
constexpr unsigned TEAL = 0x0E7C70;
constexpr unsigned COBALT = 0x2350C4;
constexpr unsigned AMBER = 0xB36A00;
constexpr unsigned WHITE = 0xFFFFFF;

/// Load the CSS for the TMR tool bar, canvas layer and title strip (once per process).
void ensure_css();

/// Dark theme in use (same test as the Tutorial panel).
bool dark();

/// GTK "enable animations" setting (off = reduced motion: no confetti).
bool animations_enabled();

void add_class(Gtk::Widget &widget, char const *name);
void set_class(Gtk::Widget &widget, char const *name, bool on);

void set_rgb(Cairo::RefPtr<Cairo::Context> const &cr, unsigned rgb, double alpha = 1.0);
void rounded_rect(Cairo::RefPtr<Cairo::Context> const &cr, double x, double y, double w, double h, double r);

/// Plain text of a step's first sentence ("Draw a rectangle"), without markup or the full stop.
std::string step_name(std::string const &say);

/// "Lesson 1.3" from a lesson id such as "L1-03-cut-lines", or "" if the id has another shape.
std::string lesson_number(std::string const &lesson_id);

/// Friendly name for an Inkscape tool target ("Pen" -> "Pen tool"), also for tools outside the course.
std::string tool_title(Glib::ustring const &inkscape_tool);

} // namespace Inkscape::Tutorial::UiKit

#endif // SEEN_TUTORIAL_TMR_UI_H
