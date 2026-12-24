//+----------------------------------------------------------------------------+
//| Description:  Setsmith - the old PC look                           |
//| License:      GNU General Public License 2 or later (see file COPYING)     |
//+----------------------------------------------------------------------------+

#pragma once

// Setsmith: the look of the app, a friendly old PC: grey beveled windows on a teal desktop, coral title
// bars, pixel icons (owner's choice from four mockups, 2026-12-23). One place for the palette and the
// drawing helpers. Everything is flat rectangles, so it is quick to draw.

#include <util/prec.hpp>

namespace theme {

// ----------------------------------------------------------------------------- : Palette

wxColour desktop();    ///< teal: behind the windows
wxColour shadow();     ///< dark teal: a window's shadow on the desktop
wxColour panel();      ///< grey: window faces, buttons, dialogs
wxColour field();      ///< white: lists and text boxes
wxColour border();     ///< dark edge of a bevel
wxColour text();
wxColour text_dim();   ///< secondary text
wxColour accent();     ///< teal: selection
wxColour accent_text();///< text on top of the accent
wxColour well();       ///< slate: behind the card being edited
wxColour title();      ///< coral: title bars
wxColour gold();       ///< the main button
wxColour gold_dark();

/// Replacement for wxSystemSettings::GetColour
wxColour colour(wxSystemColour c);

// ----------------------------------------------------------------------------- : Fonts and colors

/// The UI font, Tahoma
wxFont font(int point_size = 0, bool bold = false);

/// Register the bundled Figtree fonts, which UniVersus cards use. Call once at startup.
void init();

/// Color a window and everything inside it. Safe to call again.
void apply(wxWindow* window);

// ----------------------------------------------------------------------------- : Drawing

/// A size in pixels on the current screen
int dip(int size);

/// A raised (or sunken) rectangle with a light and a dark edge
void draw_bevel(wxDC& dc, const wxRect& r, bool sunken);
void draw_bevel(wxDC& dc, const wxRect& r, bool sunken, const wxColour& face, const wxColour& light, const wxColour& dark);

/// The patterned teal desktop
void draw_desktop(wxDC& dc, const wxRect& r);

/// A window frame with a title bar and a shadow; returns the area inside.
/** text_left and text_right leave room in the title bar for an icon and buttons. */
wxRect draw_window(wxDC& dc, const wxRect& r, const String& caption, const wxFont& font, int title_height, bool yellow = false, int text_left = 0, int text_right = 0);

/// One line of text, centred vertically and cut off with dots when it doesn't fit
void draw_text(wxDC& dc, const String& text, const wxRect& r, bool centre = false);

/// A notebook tab standing on the bottom of r
void draw_tab(wxDC& dc, const wxRect& r, const String& label, bool active, bool hover);
/// A status bar: two sunken fields, the first one split pixels wide
void draw_status(wxDC& dc, const wxRect& r, int split, const String& left, const String& right);

/// The app icon, 32 x 32, for title bars
wxIcon logo_icon();

int tab_width(wxDC& dc, const String& label);

/// Full screen as Setsmith uses it: no title bar, border or menu bar (the header draws its own)
long fullscreen_style();
/// Turn full screen on or off for a frame
void show_fullscreen(wxFrame* frame, bool on);

// ----------------------------------------------------------------------------- : Windows only

/// Paint the menu bar of a frame grey. Call first thing in the frame's MSWWindowProc;
/// returns true when the message was handled and *result must be returned.
bool menu_bar_message(wxWindow* frame, WXUINT msg, WXWPARAM wp, WXLPARAM lp, WXLRESULT* result);

/// Paint over the light line Windows draws under the menu bar. Call after the default
/// MSWWindowProc for WM_NCPAINT and WM_NCACTIVATE.
void cover_menu_bar_line(wxWindow* frame, WXUINT msg);

}
