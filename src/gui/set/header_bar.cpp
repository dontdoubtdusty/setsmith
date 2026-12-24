//+----------------------------------------------------------------------------+
//| Description:  Setsmith - the editor's title bar, menus, tools and tabs     |
//| License:      GNU General Public License 2 or later (see file COPYING)     |
//+----------------------------------------------------------------------------+

// ----------------------------------------------------------------------------- : Includes

#include <util/prec.hpp>
#include <gui/set/header_bar.hpp>
#include <gui/control/themed_toolbar.hpp>
#include <gui/theme.hpp>
#include <gui/icons.hpp>
#include <gui/util.hpp>
#include <util/window_id.hpp>
#include <wx/dcbuffer.h>
#include <wx/stdpaths.h>
#ifdef __WXMSW__
  #include <windows.h>
#endif

using theme::dip;

// Heights of the rows
static int title_row() { return dip(42); }
static int menu_row()  { return dip(30); }
static int tool_row()  { return dip(48); }
static int tab_row()   { return dip(42); }

// ----------------------------------------------------------------------------- : HeaderBar

HeaderBar::HeaderBar(wxWindow* parent)
  : wxWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE)
  , logo(theme::logo_icon())
{
  SetBackgroundStyle(wxBG_STYLE_PAINT);
  SetBackgroundColour(theme::panel());
  toolbar = new ThemedToolBar(this, wxID_ANY);
  toolbar->SetExtraStyle(wxWS_EX_PROCESS_UI_UPDATES);
  SetMinSize(wxSize(-1, tool_row() + tab_row()));
}

void HeaderBar::addTab(int id, const String& label, const String&, const String& help) {
  tabs.push_back({id, label, help});
  Refresh(false);
}

void HeaderBar::selectTab(int id) {
  selected = id;
  Refresh(false);
}

void HeaderBar::setFullscreen(bool on) {
  fullscreen = on;
  SetMinSize(wxSize(-1, titleHeight() + tool_row() + tab_row()));
  if (GetParent()) GetParent()->Layout();
  arrange();
}

// ----------------------------------------------------------------------------- : Layout

int HeaderBar::titleHeight() const {
  return fullscreen ? title_row() + menu_row() : 0;
}

void HeaderBar::arrange() {
  // Realize sends a size event to this window, which would arrange again
  if (arranging) return;
  arranging = true;
  toolbar->Realize();
  arranging = false;
  wxSize tb = toolbar->GetBestSize();
  toolbar->SetSize(dip(6), titleHeight() + (tool_row() - tb.y) / 2, tb.x, tb.y);
  Refresh(false);
}

void HeaderBar::onSize(wxSizeEvent& ev) {
  // only when the band itself changed width (the toolbar also sends size events here)
  if (GetClientSize().x != last_width) {
    last_width = GetClientSize().x;
    arrange();
  }
  ev.Skip();
}

// ----------------------------------------------------------------------------- : Drawing

void HeaderBar::onPaint(wxPaintEvent&) {
  wxAutoBufferedPaintDC dc(this);
  hits.clear();
  wxSize cs = GetClientSize();
  dc.SetPen(*wxTRANSPARENT_PEN);
  dc.SetBrush(wxBrush(theme::panel()));
  dc.DrawRectangle(0, 0, cs.x, cs.y);
  int bw = dip(32), bh = dip(28);
  auto button = [&](int id, const String& icon, int right, int y) {
    wxRect r(right - bw, y, bw, bh);
    int is = dip(16), push = pressed == id ? dip(1) : 0;
    theme::draw_bevel(dc, r, pressed == id);
    dc.DrawBitmap(wxBitmap(draw_icon(icon, is)), r.x + (bw - is) / 2 + push, r.y + (bh - is) / 2 + push);
    hits.push_back({id, r});
  };

  // Title bar and menus
  wxFrame* frame = dynamic_cast<wxFrame*>(wxGetTopLevelParent(const_cast<HeaderBar*>(this)));
  if (fullscreen && frame) {
    dc.SetBrush(wxBrush(theme::title()));
    dc.DrawRectangle(0, 0, cs.x, title_row());
    if (logo.IsOk()) dc.DrawIcon(logo, dip(8), (title_row() - logo.GetHeight()) / 2);
    dc.SetFont(theme::font(13, true));
    dc.SetTextForeground(*wxWHITE);
    theme::draw_text(dc, frame->GetTitle(), wxRect(dip(16) + logo.GetWidth(), 0, cs.x - dip(160) - logo.GetWidth(), title_row()));
    int by = (title_row() - bh) / 2, right = cs.x - by;
    button(BTN_CLOSE,      _("close"),           right, by);
    button(BTN_FULLSCREEN, _("fullscreen_exit"), right - bw - dip(5), by);
    button(BTN_MINIMIZE,   _("minimize"),        right - 2 * bw - dip(7), by);
    if (wxMenuBar* bar = frame->GetMenuBar()) {
      dc.SetFont(theme::font(11));
      int x = dip(6);
      for (size_t i = 0; i < bar->GetMenuCount(); ++i) {
        String label = bar->GetMenuLabelText(i);
        int id = BTN_MENU - (int)i;
        wxRect r(x, title_row() + dip(2), dc.GetTextExtent(label).x + dip(22), menu_row() - dip(4));
        bool hot = hover == id || pressed == id;
        if (hot) {
          dc.SetPen(*wxTRANSPARENT_PEN);
          dc.SetBrush(wxBrush(theme::accent()));
          dc.DrawRectangle(r);
        }
        dc.SetTextForeground(hot ? theme::accent_text() : theme::text());
        theme::draw_text(dc, label, r, true);
        hits.push_back({id, r});
        x += r.width;
      }
    }
  }

  // A groove above the toolbar
  int line = dip(1);
  dc.SetPen(*wxTRANSPARENT_PEN);
  dc.SetBrush(wxBrush(wxColour(0x9a, 0x9a, 0x9a)));
  dc.DrawRectangle(0, titleHeight(), cs.x, line);
  dc.SetBrush(*wxWHITE_BRUSH);
  dc.DrawRectangle(0, titleHeight() + line, cs.x, line);

  // Tabs, standing on a line that the selected one covers
  int top = titleHeight() + tool_row(), b = dip(2);
  dc.DrawRectangle(0, cs.y - b, cs.x, b);
  int x = dip(14);
  wxRect front;
  String front_label;
  for (const Tab& t : tabs) {
    wxRect r(x, top + dip(2), theme::tab_width(dc, t.label), tab_row() - dip(2));
    if (t.id == selected) { front = r; front_label = t.label; }
    else theme::draw_tab(dc, r, t.label, false, hover == t.id);
    hits.push_back({t.id, r});
    x += r.width + dip(3);
  }
  if (!front.IsEmpty()) theme::draw_tab(dc, front, front_label, true, false);
  if (!fullscreen) button(BTN_FULLSCREEN, _("fullscreen"), cs.x - dip(8), top + dip(6));
}

// ----------------------------------------------------------------------------- : Mouse

int HeaderBar::hitAt(const wxPoint& p) const {
  for (const Hit& h : hits) if (h.rect.Contains(p)) return h.id;
  return INT_MIN;
}

void HeaderBar::onMotion(wxMouseEvent& ev) {
  int h = hitAt(ev.GetPosition());
  if (h != hover) {
    hover = h;
    String tip;
    for (const Tab& t : tabs) if (t.id == h) tip = t.help;
    if (h == BTN_FULLSCREEN) tip = fullscreen ? _("Leave full screen (F11)") : _("Full screen (F11)");
    if (h == BTN_MINIMIZE)   tip = _("Minimize");
    if (h == BTN_CLOSE)      tip = _("Close this set");
    SetToolTip(tip);
    Refresh(false);
  }
}

void HeaderBar::onLeave(wxMouseEvent&) {
  hover = pressed = INT_MIN;
  Refresh(false);
}

void HeaderBar::onDown(wxMouseEvent& ev) {
  pressed = hitAt(ev.GetPosition());
  Refresh(false);
  // menus open as soon as the button goes down
  if (pressed != INT_MIN && pressed <= BTN_MENU) {
    Update();
    for (const Hit& h : hits) if (h.id == pressed) { Hit hit = h; showMenu(BTN_MENU - hit.id, hit.rect); break; }
    hover = pressed = INT_MIN;
    Refresh(false);
  }
}

void HeaderBar::onUp(wxMouseEvent& ev) {
  int h = hitAt(ev.GetPosition());
  bool click = h != INT_MIN && h == pressed;
  pressed = INT_MIN;
  Refresh(false);
  if (!click) return;
  wxWindow* frame = wxGetTopLevelParent(this);
  if (h == BTN_MINIMIZE) {
    static_cast<wxTopLevelWindow*>(frame)->Iconize();
  } else if (h == BTN_CLOSE) {
    frame->Close();
  } else {
    wxCommandEvent cmd(wxEVT_TOOL, h == BTN_FULLSCREEN ? (int)ID_WINDOW_FULLSCREEN : h);
    cmd.SetEventObject(this);
    frame->GetEventHandler()->ProcessEvent(cmd);
  }
}

// One menu of the menu bar as a popup. In full screen the menu bar is hidden but still owned by the frame
// (so its shortcuts keep working); wx won't pop up a menu that belongs to a menu bar, so Windows is asked directly.
void HeaderBar::showMenu(int index, const wxRect& below) {
  #ifdef __WXMSW__
    wxFrame* frame = dynamic_cast<wxFrame*>(wxGetTopLevelParent(this));
    if (!frame || !frame->GetMenuBar() || (size_t)index >= frame->GetMenuBar()->GetMenuCount()) return;
    wxPoint p = ClientToScreen(wxPoint(below.x, below.GetBottom() + 1));
    TrackPopupMenu((HMENU)frame->GetMenuBar()->GetMenu(index)->GetHMenu(), TPM_LEFTALIGN | TPM_TOPALIGN, p.x, p.y, 0, (HWND)frame->GetHWND(), nullptr);
  #endif
}

// Double clicking the title bar leaves full screen, like any title bar
void HeaderBar::onDoubleClick(wxMouseEvent& ev) {
  if (!fullscreen || hitAt(ev.GetPosition()) != INT_MIN || ev.GetPosition().y > title_row()) return;
  wxCommandEvent cmd(wxEVT_TOOL, ID_WINDOW_FULLSCREEN);
  cmd.SetEventObject(this);
  wxGetTopLevelParent(this)->GetEventHandler()->ProcessEvent(cmd);
}

BEGIN_EVENT_TABLE(HeaderBar, wxWindow)
  EVT_PAINT        (HeaderBar::onPaint)
  EVT_SIZE         (HeaderBar::onSize)
  EVT_MOTION       (HeaderBar::onMotion)
  EVT_LEAVE_WINDOW (HeaderBar::onLeave)
  EVT_LEFT_DOWN    (HeaderBar::onDown)
  EVT_LEFT_UP      (HeaderBar::onUp)
  EVT_LEFT_DCLICK  (HeaderBar::onDoubleClick)
END_EVENT_TABLE()

// ----------------------------------------------------------------------------- : StatusStrip

StatusStrip::StatusStrip(wxWindow* parent)
  : wxWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE)
{
  SetBackgroundStyle(wxBG_STYLE_PAINT);
  SetMinSize(wxSize(-1, dip(30)));
}

void StatusStrip::setText(const String& t) {
  if (t == text) return;
  text = t;
  Refresh(false);
}

void StatusStrip::setCard(const String& t) {
  if (t == card) return;
  card = t;
  Refresh(false);
}

void StatusStrip::onPaint(wxPaintEvent&) {
  wxAutoBufferedPaintDC dc(this);
  wxSize cs = GetClientSize();
  int split = dip(200);
  theme::draw_status(dc, wxRect(0, 0, cs.x, cs.y), split, card, text);
}

BEGIN_EVENT_TABLE(StatusStrip, wxWindow)
  EVT_PAINT(StatusStrip::onPaint)
END_EVENT_TABLE()
