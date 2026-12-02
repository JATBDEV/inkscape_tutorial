// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * TMR "Choose how it looks" start menu. See tmr-start-menu.h.
 */

#include "ui/dialog/tmr-start-menu.h"

#include <algorithm>
#include <vector>

#include <gdk/gdkkeysyms.h>
#include <gdkmm/pixbuf.h>
#include <gdkmm/screen.h>
#include <giomm/application.h>
#include <glibmm/fileutils.h>
#include <glibmm/i18n.h>
#include <glibmm/miscutils.h>
#include <gtkmm/cssprovider.h>
#include <gtkmm/image.h>
#include <gtkmm/settings.h>
#include <gtkmm/stylecontext.h>

#include "actions/actions-extra-data.h"
#include "inkscape-application.h"
#include "tutorial/self-test.h"
#include "inkscape-window.h"
#include "inkscape.h"
#include "preferences.h"
#include "tutorial/tutorial-manager.h"
#include "ui/pack.h"
#include "ui/themes.h"

namespace Inkscape::UI::Dialog {

namespace {

struct Look
{
    char const *id;      // stored in /tutorial/look
    char const *name;    // shown on the card and the Continue button
    char const *tag;     // the pill next to the name
    char const *desc;    // one line under the name
    char const *preview; // file in <tutorial-mode data dir>/looks
    char const *theme;   // GTK theme, nullptr = the stock theme
    bool dark;
};

// Text from pen.dev/tmr-inkscape-trainer.pen, frame "00 Start Menu — Choose a look".
constexpr std::array<Look, 3> LOOKS = {{
    {"light", "TMR Light", "Best for beginners", "Bright and calm, with the lesson panel front and centre.",
     "light.png", "TMR-Light", false},
    {"dark", "TMR Dark", "Easy on the eyes", "The same friendly layout, darker for long sessions and dim rooms.",
     "dark.png", "TMR-Dark", true},
    {"classic", "TMR Classic", "Closest to Inkscape",
     "Looks like standard Inkscape, with lessons in a docked tab. Good if you already know it.", "classic.png",
     nullptr, false},
}};

// Preview thumbnails are exported at 374 × 210; shown a little smaller so the
// dialog fits a 1366 × 768 screen with room to spare.
constexpr int PREVIEW_W = 300;
constexpr int PREVIEW_H = 168;

// The start menu is always ink, whatever look is active (it is the brand screen).
// Tokens from the design: ink #1A1A1A, yellow #EBCA02, card #222222 / #262316 when chosen.
constexpr char const *CSS = R"(
window.tmr-start, window.tmr-start > box, .tmr-start-root { background-color: #1A1A1A; color: #F2F2F2; }
.tmr-start-root { padding: 28px 36px 24px 36px; }
.tmr-badge { background-color: #EBCA02; color: #1A1A1A; border-radius: 4px; padding: 2px 7px; font-family: "Archivo", sans-serif; font-weight: 700; font-size: 9pt; }
.tmr-appname { color: #F2F2F2; font-family: "Archivo", sans-serif; font-weight: 700; font-size: 12pt; }
.tmr-credit { color: #8C8C8C; font-size: 9pt; }
.tmr-start-eyebrow { color: #EBCA02; font-weight: 700; font-size: 8pt; letter-spacing: 1px; }
.tmr-start-title { color: #F2F2F2; font-family: "Archivo", sans-serif; font-weight: 700; font-size: 24pt; }
.tmr-start-sub { color: #BDBDBD; font-size: 11pt; }
.tmr-look { background-image: none; background-color: #222222; color: #F2F2F2; border: 2px solid #333333; border-radius: 12px; padding: 10px; box-shadow: none; text-shadow: none; }
.tmr-look:hover { border-color: #5A5A5A; background-color: #262626; }
.tmr-look:checked, .tmr-look:checked:hover { background-color: #262316; border-color: #EBCA02; }
.tmr-look:focus { outline-color: #EBCA02; outline-style: solid; outline-width: 2px; outline-offset: 3px; -gtk-outline-radius: 14px; }
.tmr-preview { border: 1px solid #3A3A3A; border-radius: 6px; }
.tmr-radio { min-width: 16px; min-height: 16px; border-radius: 10px; border: 2px solid #5A5A5A; background-color: transparent; }
.tmr-look:checked .tmr-radio { border-color: #EBCA02; background-color: #1A1A1A; }
.tmr-radio-dot { min-width: 8px; min-height: 8px; border-radius: 4px; background-color: transparent; }
.tmr-look:checked .tmr-radio-dot { background-color: #EBCA02; }
.tmr-look-name { color: #F2F2F2; font-family: "Archivo", sans-serif; font-weight: 700; font-size: 13pt; }
.tmr-look-tag { background-color: #333333; color: #D6D6D6; border-radius: 10px; padding: 1px 8px; font-weight: 700; font-size: 8pt; }
.tmr-look:checked .tmr-look-tag { background-color: #EBCA02; color: #1A1A1A; }
.tmr-look-desc { color: #BDBDBD; font-size: 10pt; }
.tmr-remember { color: #F2F2F2; }
.tmr-remember label { color: #F2F2F2; }
.tmr-remember check { background-image: none; background-color: #1A1A1A; border: 1px solid #5A5A5A; border-radius: 4px; }
.tmr-remember check:checked { background-color: #EBCA02; border-color: #EBCA02; color: #1A1A1A; }
.tmr-remember:focus { outline-color: #EBCA02; }
.tmr-start-note { color: #8C8C8C; font-size: 9pt; }
.tmr-continue { background-image: none; background-color: #EBCA02; color: #1A1A1A; border: none; border-radius: 6px; min-height: 40px; padding: 0 22px; box-shadow: none; text-shadow: none; }
.tmr-continue:hover { background-color: #F5D61F; }
.tmr-continue:focus { outline-color: #F2F2F2; outline-style: solid; outline-width: 2px; outline-offset: 2px; }
.tmr-continue label { color: #1A1A1A; font-family: "Archivo", sans-serif; font-weight: 700; font-size: 11pt; }
)";

void cls(Gtk::Widget &w, char const *name)
{
    w.get_style_context()->add_class(name);
}

int look_index(std::string const &id)
{
    for (int i = 0; i < (int)LOOKS.size(); ++i) {
        if (id == LOOKS[i].id) return i;
    }
    return 0;
}

/// The theme to restore for Classic: GTK's own default, as recorded by
/// ThemeContext::add_gtk_css() at startup (never one of ours).
Glib::ustring stock_theme()
{
    auto prefs = Preferences::get();
    Glib::ustring theme = prefs->getString("/theme/defaultGtkTheme", "Adwaita");
    if (theme.empty() || theme.find("TMR-") == 0) {
        theme = "Adwaita";
    }
    return theme;
}

} // namespace

// ------------------------------------------------------------------ looks

std::string TmrStartMenu::current_look()
{
    return LOOKS[look_index(Preferences::get()->getString("/tutorial/look", "light"))].id;
}

void TmrStartMenu::apply_look(std::string const &look_id)
{
    auto const &look = LOOKS[look_index(look_id)];
    auto prefs = Preferences::get();
    prefs->setString("/tutorial/look", look.id);

    // Same preference keys the stock StartScreen::theme_changed() writes.
    Glib::ustring theme = look.theme ? Glib::ustring(look.theme) : stock_theme();
    prefs->setString("/theme/gtkTheme", theme);
    prefs->setBool("/theme/preferDarkTheme", look.dark);
    prefs->setBool("/theme/darkTheme", look.dark);

    // Apply now, the way InkscapePreferences::themeChange() does.
    auto const screen = Gdk::Screen::get_default();
    auto const themecontext = Inkscape::Application::exists() ? INKSCAPE.themecontext : nullptr;
    if (!screen || !themecontext) {
        return; // no GUI yet: add_gtk_css(false) picks the prefs up at startup
    }
    if (themecontext->getContrastThemeProvider()) {
        Gtk::StyleContext::remove_provider_for_screen(screen, themecontext->getContrastThemeProvider());
    }
    if (themecontext->getThemeProvider()) {
        Gtk::StyleContext::remove_provider_for_screen(screen, themecontext->getThemeProvider());
    }
    if (auto settings = Gtk::Settings::get_default()) {
        settings->property_gtk_theme_name() = theme;
        settings->property_gtk_application_prefer_dark_theme() = look.dark;
    }
    themecontext->getChangeThemeSignal().emit();
    themecontext->add_gtk_css(true);
}

void TmrStartMenu::show_on_launch()
{
    if (Tutorial::SelfTest::active()) return; // the automatic playthrough runs unattended
    auto prefs = Preferences::get();
    // The colour strip at the bottom of the window shows only the laser colours (big swatches,
    // one row). Set once, so a learner who picks another palette keeps it.
    if (!prefs->getBool("/tutorial/palette_set", false)) {
        prefs->setString("/embedded/swatches/palette", "TMR Laser");
        prefs->setInt("/embedded/swatches/tile_size", 28);
        prefs->setInt("/embedded/swatches/rows", 1);
        prefs->setBool("/tutorial/palette_set", true);
    }
    if (prefs->getBool("/tutorial/look_remembered", false)) {
        return; // the theme prefs are already applied by ThemeContext at startup
    }
    TmrStartMenu menu;
    menu.set_position(Gtk::WIN_POS_CENTER_ALWAYS);
    if (menu.run() == Gtk::RESPONSE_OK) {
        prefs->setBool("/tutorial/look_remembered", menu.remember());
        apply_look(menu.selected_look());
    }
    menu.hide();
}

void TmrStartMenu::choose(Gtk::Window *parent)
{
    TmrStartMenu menu;
    if (parent) {
        menu.set_transient_for(*parent);
        menu.set_position(Gtk::WIN_POS_CENTER_ON_PARENT);
    } else {
        menu.set_position(Gtk::WIN_POS_CENTER);
    }
    if (menu.run() == Gtk::RESPONSE_OK) {
        Preferences::get()->setBool("/tutorial/look_remembered", menu.remember());
        apply_look(menu.selected_look());
    }
    menu.hide();
}

// ------------------------------------------------------------------ dialog

TmrStartMenu::TmrStartMenu()
    : Gtk::Dialog(_("Choose how it looks"), true)
{
    static bool css_loaded = false;
    if (!css_loaded) {
        auto css = Gtk::CssProvider::create();
        try {
            css->load_from_data(CSS);
        } catch (Glib::Error const &e) {
            g_warning("TMR start menu CSS: %s", e.what().c_str());
        }
        // One above APPLICATION so the TMR/stock GTK theme and Inkscape's style.css can't repaint the brand screen.
        Gtk::StyleContext::add_provider_for_screen(Gdk::Screen::get_default(), css,
                                                   GTK_STYLE_PROVIDER_PRIORITY_APPLICATION + 1);
        css_loaded = true;
    }
    cls(*this, "tmr-start");
    set_resizable(false);

    // ---- Top bar: TMR badge, app name, maker credit
    _badge.set_text("TMR");
    cls(_badge, "tmr-badge");
    _app_name.set_text("Inkscape Trainer");
    cls(_app_name, "tmr-appname");
    _credit.set_text("Made by The Making Rooms, Blackburn");
    cls(_credit, "tmr-credit");
    _top_bar.set_spacing(10);
    UI::pack_start(_top_bar, _badge, false, false);
    UI::pack_start(_top_bar, _app_name, false, false);
    UI::pack_end(_top_bar, _credit, true, false); // expand: right-align

    // ---- Heading
    _eyebrow.set_text("WELCOME");
    _eyebrow.set_xalign(0.0);
    _eyebrow.set_margin_top(28);
    cls(_eyebrow, "tmr-start-eyebrow");
    _title.set_text(_("Choose how it looks"));
    _title.set_xalign(0.0);
    cls(_title, "tmr-start-title");
    _subtitle.set_text(_("Pick the one that feels comfortable. Your lessons and drawings are the same in all "
                         "three, and you can switch any time."));
    _subtitle.set_xalign(0.0);
    _subtitle.set_line_wrap(true);
    _subtitle.set_max_width_chars(80);
    cls(_subtitle, "tmr-start-sub");

    // ---- Three radio cards
    auto const looks_dir = Glib::build_filename(Tutorial::Manager::get().data_dir(), "looks");
    _options.set_spacing(16);
    _options.set_homogeneous(true);
    _options.set_margin_top(24);
    for (int i = 0; i < (int)LOOKS.size(); ++i) {
        auto const &look = LOOKS[i];
        auto card = Gtk::make_managed<Gtk::RadioButton>(_group);
        card->set_mode(false); // draw as a card; the round indicator is drawn by .tmr-radio below
        card->set_relief(Gtk::RELIEF_NONE);
        cls(*card, "tmr-look");

        auto body = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_VERTICAL, 12);

        auto preview = Gtk::make_managed<Gtk::Image>();
        auto const file = Glib::build_filename(looks_dir, look.preview);
        if (Glib::file_test(file, Glib::FILE_TEST_EXISTS)) {
            try {
                preview->set(Gdk::Pixbuf::create_from_file(file, PREVIEW_W, PREVIEW_H, true));
            } catch (Glib::Error const &e) {
                g_warning("TMR start menu: could not load %s: %s", file.c_str(), e.what().c_str());
            }
        } else {
            g_warning("TMR start menu: preview missing: %s", file.c_str());
        }
        preview->set_size_request(PREVIEW_W, PREVIEW_H);
        cls(*preview, "tmr-preview");
        UI::pack_start(*body, *preview, false, false);

        auto title_row = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_HORIZONTAL, 10);
        auto radio = Gtk::make_managed<Gtk::Box>();
        radio->set_valign(Gtk::ALIGN_CENTER);
        cls(*radio, "tmr-radio");
        auto dot = Gtk::make_managed<Gtk::Box>();
        dot->set_halign(Gtk::ALIGN_CENTER);
        dot->set_valign(Gtk::ALIGN_CENTER);
        cls(*dot, "tmr-radio-dot");
        UI::pack_start(*radio, *dot, true, false);
        auto name = Gtk::make_managed<Gtk::Label>(look.name);
        cls(*name, "tmr-look-name");
        auto tag = Gtk::make_managed<Gtk::Label>(look.tag);
        tag->set_valign(Gtk::ALIGN_CENTER);
        cls(*tag, "tmr-look-tag");
        UI::pack_start(*title_row, *radio, false, false);
        UI::pack_start(*title_row, *name, false, false);
        UI::pack_end(*title_row, *tag, true, false); // expand: right-align
        UI::pack_start(*body, *title_row, false, false);

        auto desc = Gtk::make_managed<Gtk::Label>(look.desc);
        desc->set_xalign(0.0);
        desc->set_line_wrap(true);
        desc->set_max_width_chars(36);
        cls(*desc, "tmr-look-desc");
        UI::pack_start(*body, *desc, false, false);

        card->add(*body);
        card->set_tooltip_text(Glib::ustring(look.name) + ": " + look.desc);
        card->signal_toggled().connect([this] { update_continue(); });
        _cards[i] = card;
        UI::pack_start(_options, *card, true, true);
    }

    // ---- Bottom row: remember, note, keyboard hint, Continue
    _remember.set_label(_("Remember my choice"));
    _remember.set_active(true);
    _remember.set_tooltip_text(_("Untick to be asked again next time Inkscape starts."));
    cls(_remember, "tmr-remember");
    _later.set_text(_("Change it later in Help › TMR Appearance…"));
    cls(_later, "tmr-start-note");
    // Key caps drawn with Pango spans, like the design's ← → hint.
    _keys.set_markup("Use <span background='#333333' foreground='#D6D6D6'> ← </span> "
                     "<span background='#333333' foreground='#D6D6D6'> → </span> to choose");
    cls(_keys, "tmr-start-note");
    _continue.add(_continue_label);
    cls(_continue, "tmr-continue");
    _continue.set_can_default(true);
    _continue.signal_clicked().connect([this] { response(Gtk::RESPONSE_OK); });
    _bottom.set_spacing(16);
    _bottom.set_margin_top(40);
    UI::pack_start(_bottom, _remember, false, false);
    UI::pack_start(_bottom, _later, false, false);
    UI::pack_end(_bottom, _continue, false, false);
    UI::pack_end(_bottom, _keys, true, false); // expand: right-align the end group

    cls(_root, "tmr-start-root");
    for (auto w : std::vector<Gtk::Widget *>{&_top_bar, &_eyebrow, &_title, &_subtitle, &_options, &_bottom}) {
        UI::pack_start(_root, *w, false, false);
    }
    UI::pack_start(*get_content_area(), _root, true, true);

    // Arrow keys move the choice (and focus) between the cards; Enter continues.
    signal_key_press_event().connect(
        [this](GdkEventKey *ev) -> bool {
            switch (ev->keyval) {
                case GDK_KEY_Left:
                case GDK_KEY_KP_Left:
                case GDK_KEY_Up:
                case GDK_KEY_KP_Up:
                    move(-1);
                    return true;
                case GDK_KEY_Right:
                case GDK_KEY_KP_Right:
                case GDK_KEY_Down:
                case GDK_KEY_KP_Down:
                    move(+1);
                    return true;
                case GDK_KEY_Return:
                case GDK_KEY_KP_Enter:
                    response(Gtk::RESPONSE_OK);
                    return true;
                default:
                    return false;
            }
        },
        false);

    select(look_index(current_look()));
    show_all_children();
    _cards[selected_index()]->grab_focus();
}

TmrStartMenu::~TmrStartMenu() = default;

int TmrStartMenu::selected_index() const
{
    for (int i = 0; i < (int)_cards.size(); ++i) {
        if (_cards[i] && _cards[i]->get_active()) return i;
    }
    return 0;
}

std::string TmrStartMenu::selected_look() const
{
    return LOOKS[selected_index()].id;
}

void TmrStartMenu::select(int index)
{
    index = std::clamp(index, 0, (int)_cards.size() - 1);
    _cards[index]->set_active(true);
    update_continue();
}

void TmrStartMenu::move(int delta)
{
    int const n = _cards.size();
    int const next = (selected_index() + delta + n) % n;
    select(next);
    _cards[next]->grab_focus();
}

void TmrStartMenu::update_continue()
{
    _continue_label.set_text(Glib::ustring(_("Continue with ")) + LOOKS[selected_index()].name + "  →");
}

} // namespace Inkscape::UI::Dialog

// ------------------------------------------------------------------ action

namespace {

void tmr_choose_look()
{
    Gtk::Window *parent = nullptr;
    if (auto app = InkscapeApplication::instance()) {
        parent = app->get_active_window();
    }
    Inkscape::UI::Dialog::TmrStartMenu::choose(parent);
}

std::vector<std::vector<Glib::ustring>> raw_data_tmr_look = {
    // clang-format off
    {"app.tmr-choose-look", N_("TMR Appearance..."), N_("Tutorial"), N_("Choose TMR Light, TMR Dark or TMR Classic")},
    // clang-format on
};

} // namespace

void add_actions_tmr_look(InkscapeApplication *app)
{
    if (!app->gtk_app()) {
        return;
    }
    app->gio_app()->add_action("tmr-choose-look", &tmr_choose_look);
    app->get_action_extra_data().add_data(raw_data_tmr_look);
}

/*
  Local Variables:
  mode:c++
  c-file-style:"stroustrup"
  c-file-offsets:((innamespace . 0)(inline-open . 0)(case-label . +))
  indent-tabs-mode:nil
  fill-column:99
  End:
*/
// vim: filetype=cpp:expandtab:shiftwidth=4:tabstop=8:softtabstop=4 :
