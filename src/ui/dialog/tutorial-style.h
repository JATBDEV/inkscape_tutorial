// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR tutorial mode: shared look for the Welcome, Curriculum map and Laser
 * pre-flight dialogs. Same colour tokens as the tutorial panel
 * (pen.dev/tmr-inkscape-trainer.pen), light or dark from /theme/preferDarkTheme.
 * TMR brand: ink #1A1A1A, yellow #EBCA02, Archivo headings.
 */
#ifndef SEEN_TUTORIAL_STYLE_H
#define SEEN_TUTORIAL_STYLE_H

#include <string>

#include <gtkmm/box.h>
#include <gtkmm/label.h>

namespace Inkscape::UI::Dialog::TutorialStyle {

/// Install the CSS once per process (safe to call from every constructor).
void ensure_css();

/// True when the dark tokens are in use.
bool dark();

/// Colour token by name ("teal", "amber", "cobalt", "ink", ...) for Pango markup.
char const *token(char const *name);

void cls(Gtk::Widget &w, char const *name);
void uncls(Gtk::Widget &w, char const *name);
Gtk::Label &wrap(Gtk::Label &l, char const *css_class = nullptr, int max_chars = 34);
Gtk::Label *label(std::string const &text, char const *css_class = nullptr, bool wrapped = true);
void clear(Gtk::Box &box);

} // namespace Inkscape::UI::Dialog::TutorialStyle

#endif // SEEN_TUTORIAL_STYLE_H
