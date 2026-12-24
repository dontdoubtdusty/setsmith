//+----------------------------------------------------------------------------+
//| Description:  Magic Set Editor - Program to make Magic (tm) cards          |
//| Copyright:    (C) Twan van Laarhoven and the other MSE developers          |
//| License:      GNU General Public License 2 or later (see file COPYING)     |
//+----------------------------------------------------------------------------+

#pragma once

// ----------------------------------------------------------------------------- : Includes

#include <util/prec.hpp>
#include <gui/set_library.hpp>
#include <climits>

DECLARE_POINTER_TYPE(Set);

// ----------------------------------------------------------------------------- : WelcomeWindow

/// Setsmith: the home screen, the first window you see at startup, drawn like the desktop of an old PC.
/** A window with every set (in the watched folders and recent sets) and tabs per game, a "Last opened"
 *  window with a Continue button, and a taskbar with recent sets. Everything is drawn by the window itself.
 */
class WelcomeWindow : public wxFrame {
public:
  WelcomeWindow();

private:
  DECLARE_EVENT_TABLE();

  // One clickable thing on the page and where it was last drawn
  struct Hit { int id; wxRect rect; };
  // Ids of the fixed buttons; tiles use their index in `shown`; tabs use HIT_FILTER - n, the taskbar HIT_TASK - n
  enum { HIT_OPEN = -1, HIT_FOLDERS = -2, HIT_CONTINUE = -3, HIT_FULLSCREEN = -4, HIT_MINIMIZE = -5, HIT_CLOSE = -6,
         HIT_NEW = -7, HIT_ABOUT = -8, HIT_THUMB = -9, HIT_TASK = -50, HIT_FILTER = -100 };

  Bitmap logo;                  ///< icon and name, enlarged
  wxIcon icon;
  vector<SetSummary> sets;      ///< every set found, newest first
  vector<size_t> shown;         ///< indices into sets that pass the game filter
  vector<String> games;         ///< games present, for the tabs
  vector<String> tasks;         ///< recent sets on the taskbar
  String game_filter;           ///< empty for all games
  vector<Hit> hits;             ///< rebuilt on every paint
  map<pair<String, int>, wxBitmap> pictures; ///< set pictures cut to size, per set path and width
  int hover = INT_MIN;          ///< hit id under the mouse
  int pressed = INT_MIN;        ///< hit id the mouse button went down on
  int scroll = 0, max_scroll = 0;
  int drag_from = 0, drag_scroll = 0, drag_range = 1; ///< dragging the scroll bar

  void rescan();
  void refilter();
  int hitAt(const wxPoint& pos) const;
  void setScroll(int to);
  const SetSummary* lastOpened() const;

  void onPaint(wxPaintEvent&);
  void draw(wxDC& dc);
  void drawSets(wxDC& dc, const wxRect& r);
  void drawTile(wxDC& dc, const SetSummary& s, const wxRect& r, bool hot);
  void drawPicture(wxDC& dc, const SetSummary& s, const wxRect& r);
  void drawTaskbar(wxDC& dc, const wxRect& r);
  /// A beveled button with an optional icon; the gold one is the main button. Returns its width when r has none.
  int drawButton(wxDC& dc, int id, wxRect r, const String& label, const String& icon = String(), bool gold = false);

  void onMouseMove (wxMouseEvent&);
  void onMouseLeave(wxMouseEvent&);
  void onLeftDown  (wxMouseEvent&);
  void onLeftUp    (wxMouseEvent&);
  void onRightUp   (wxMouseEvent&);
  void onWheel     (wxMouseEvent&);
  void onSize      (wxSizeEvent&);
  void onActivate  (wxActivateEvent&);
  void onCaptureLost(wxMouseCaptureLostEvent&);
  void onIdle      (wxIdleEvent& ev);
  void onKey       (wxCommandEvent& ev); ///< Ctrl+O, Ctrl+N and F11
  void setFullscreen(bool on);

  void openSet(const String& path);
  void onOpenSet();
  void onNewSet();
  void showFoldersMenu(const wxRect& below);
  void showTileMenu(size_t set_index);

  /// Close the welcome window, and show the given set
  void close(const SetP& set);
};
