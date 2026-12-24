//+----------------------------------------------------------------------------+
//| Description:  Setsmith - the editor's title bar, menus, tools and tabs     |
//| License:      GNU General Public License 2 or later (see file COPYING)     |
//+----------------------------------------------------------------------------+

#pragma once

#include <util/prec.hpp>
#include <climits>

class ThemedToolBar;

// ----------------------------------------------------------------------------- : HeaderBar

/// Setsmith: the top of the set window, like a program on an old PC (2026-12-23).
/** From top to bottom: a title bar and a menu row (full screen only; as a window, Windows shows those),
 *  the toolbar, and the panel tabs.
 *  Tab clicks are sent to the parent as tool events with the tab's id; the full screen button sends
 *  ID_WINDOW_FULLSCREEN.
 */
class HeaderBar : public wxWindow {
public:
  HeaderBar(wxWindow* parent);

  ThemedToolBar* tools() const { return toolbar; }

  void addTab(int id, const String& label, const String& icon, const String& help);
  void selectTab(int id);
  void setFullscreen(bool on);
  /// Place the toolbar again; call after tools were added or removed
  void arrange();

private:
  DECLARE_EVENT_TABLE();

  struct Tab { int id; String label, help; };
  // Menus use BTN_MENU - their position in the menu bar
  enum { BTN_FULLSCREEN = -1, BTN_MINIMIZE = -2, BTN_CLOSE = -3, BTN_MENU = -100 };
  struct Hit { int id; wxRect rect; };

  ThemedToolBar* toolbar;
  wxIcon logo;
  vector<Tab> tabs;
  vector<Hit> hits;
  int selected = INT_MIN, hover = INT_MIN, pressed = INT_MIN;
  bool fullscreen = false;
  bool arranging = false;
  int last_width = -1;

  int titleHeight() const;   ///< title bar and menu row, 0 when Windows shows them
  void showMenu(int index, const wxRect& below);
  int hitAt(const wxPoint& p) const;

  void onPaint(wxPaintEvent&);
  void onSize(wxSizeEvent&);
  void onMotion(wxMouseEvent&);
  void onLeave(wxMouseEvent&);
  void onDown(wxMouseEvent&);
  void onUp(wxMouseEvent&);
  void onDoubleClick(wxMouseEvent&);
};

// ----------------------------------------------------------------------------- : StatusStrip

/// Setsmith: the status bar of the set window: which card is selected, and help for the thing under the mouse
class StatusStrip : public wxWindow {
public:
  StatusStrip(wxWindow* parent);
  void setText(const String& text);
  void setCard(const String& text);

private:
  DECLARE_EVENT_TABLE();
  String text, card;
  void onPaint(wxPaintEvent&);
};
