//+----------------------------------------------------------------------------+
//| Description:  Setsmith - the old PC look                           |
//| License:      GNU General Public License 2 or later (see file COPYING)     |
//+----------------------------------------------------------------------------+

// ----------------------------------------------------------------------------- : Includes

#include <util/prec.hpp>
#include <gui/theme.hpp>
#include <gui/control/themed_toolbar.hpp>
#include <wx/stdpaths.h>
#include <wx/dir.h>
#include <wx/listctrl.h>
#include <wx/textctrl.h>
#include <wx/choice.h>
#include <wx/combobox.h>
#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/toolbar.h>
#include <wx/statline.h>
#include <wx/splitter.h>
#include <wx/dcmemory.h>
#include <wx/control.h>
#include <algorithm>
#ifdef __WXMSW__
  #include <windows.h>
  #include <commctrl.h>
  #include <uxtheme.h>
#endif

namespace theme {

// ----------------------------------------------------------------------------- : Palette

// Setsmith: grey windows on a teal desktop, with the coral and gold of the app icon (2026-12-23).
wxColour desktop()     { return wxColour(0x0f, 0x8f, 0x8c); }
wxColour shadow()      { return wxColour(0x0a, 0x66, 0x64); }
wxColour panel()       { return wxColour(0xcf, 0xcf, 0xcf); }
wxColour field()       { return wxColour(0xff, 0xff, 0xff); }
wxColour border()      { return wxColour(0x6a, 0x6a, 0x6a); }
wxColour text()        { return wxColour(0x00, 0x00, 0x00); }
wxColour text_dim()    { return wxColour(0x50, 0x50, 0x50); }
wxColour accent()      { return wxColour(0x0c, 0x80, 0x7d); }
wxColour accent_text() { return wxColour(0xff, 0xff, 0xff); }
wxColour well()        { return wxColour(0x5a, 0x60, 0x70); }
wxColour title()       { return wxColour(0xc0, 0x40, 0x38); }
wxColour gold()        { return wxColour(0xff, 0xd2, 0x3a); }
wxColour gold_dark()   { return wxColour(0xb0, 0x60, 0x08); }

wxColour colour(wxSystemColour c) {
  // An if-chain, because several wx names are aliases of the same value.
  if (c == wxSYS_COLOUR_WINDOW || c == wxSYS_COLOUR_LISTBOX)       return field();
  if (c == wxSYS_COLOUR_WINDOWTEXT || c == wxSYS_COLOUR_BTNTEXT
   || c == wxSYS_COLOUR_LISTBOXTEXT || c == wxSYS_COLOUR_MENUTEXT)  return text();
  if (c == wxSYS_COLOUR_BTNFACE || c == wxSYS_COLOUR_MENU
   || c == wxSYS_COLOUR_FRAMEBK)                                    return panel();
  if (c == wxSYS_COLOUR_BTNSHADOW || c == wxSYS_COLOUR_3DLIGHT)    return border();
  if (c == wxSYS_COLOUR_3DDKSHADOW)                                 return wxColour(0x22, 0x22, 0x22);
  if (c == wxSYS_COLOUR_BTNHIGHLIGHT)                               return *wxWHITE;
  if (c == wxSYS_COLOUR_GRAYTEXT)                                   return text_dim();
  if (c == wxSYS_COLOUR_HIGHLIGHT) return accent();
  if (c == wxSYS_COLOUR_HIGHLIGHTTEXT || c == wxSYS_COLOUR_LISTBOXHIGHLIGHTTEXT)                              return accent_text();
  if (c == wxSYS_COLOUR_APPWORKSPACE)                               return desktop();
  return wxSystemSettings::GetColour(c);
}

// ----------------------------------------------------------------------------- : Fonts

// Tahoma ships with every Windows; elsewhere wx picks the nearest sans-serif font.
wxFont font(int point_size, bool bold) {
  wxFontInfo info(point_size > 0 ? point_size : 9);
  info.Family(wxFONTFAMILY_SWISS).FaceName(_("Tahoma"));
  if (bold) info.Bold();
  return wxFont(info);
}

void init() {
  wxString dir = wxStandardPaths::Get().GetDataDir() + _("/resource/fonts/");
  wxArrayString files;
  wxDir::GetAllFiles(dir, &files, _("Figtree-*.ttf"), wxDIR_FILES);
  for (size_t i = 0; i < files.size(); ++i) wxFont::AddPrivateFont(files[i]);
}

// ----------------------------------------------------------------------------- : Applying

static bool is_input(wxWindow* w) {
  return dynamic_cast<wxListCtrl*>(w) || dynamic_cast<wxTextCtrl*>(w)
      || dynamic_cast<wxChoice*>(w)   || dynamic_cast<wxComboBox*>(w);
}

static void apply_one(wxWindow* w) {
  // Our own custom-drawn controls (card viewer, value editors) draw themselves with theme::colour,
  // so only the standard controls need their colors set here.
  bool input = is_input(w);
  bool splitter = dynamic_cast<wxSplitterWindow*>(w) != nullptr; // the gap between windows shows the desktop
  // a button given colors is drawn by wx, without its bevel; its own grey is close enough
  if (!dynamic_cast<wxAnyButton*>(w)) {
    w->SetBackgroundColour(input ? field() : splitter ? desktop() : panel());
    w->SetForegroundColour(text());
  }
  if (dynamic_cast<wxListCtrl*>(w)) {
    w->SetFont(font(11));
  } else if (input || dynamic_cast<wxButton*>(w) || dynamic_cast<wxCheckBox*>(w)
      || dynamic_cast<wxStaticText*>(w)) {
    w->SetFont(font());
  }
  #ifdef __WXMSW__
    // Without a visual style, Windows draws a control the classic way: bevels, square scroll bars.
    if (!w->IsTopLevel() && w->GetHWND()) SetWindowTheme((HWND)w->GetHWND(), L"", L"");
  #endif
}

void apply(wxWindow* window) {
  if (!window) return;
  apply_one(window);
  const wxWindowList& kids = window->GetChildren();
  for (wxWindowList::const_iterator it = kids.begin(); it != kids.end(); ++it) {
    apply(*it);
  }
  window->Refresh();
}

// ----------------------------------------------------------------------------- : Drawing

int dip(int size) { return wxWindow::FromDIP(size, nullptr); }

static void fill_rect(wxDC& dc, const wxRect& r, const wxColour& c) {
  dc.SetPen(*wxTRANSPARENT_PEN);
  dc.SetBrush(wxBrush(c));
  dc.DrawRectangle(r);
}

void draw_bevel(wxDC& dc, const wxRect& r, bool sunken, const wxColour& face, const wxColour& light, const wxColour& dark) {
  int w = dip(2);
  const wxColour& top = sunken ? dark : light;
  const wxColour& bottom = sunken ? light : dark;
  fill_rect(dc, r, face);
  fill_rect(dc, wxRect(r.x, r.y, r.width, w), top);
  fill_rect(dc, wxRect(r.x, r.y, w, r.height), top);
  fill_rect(dc, wxRect(r.x, r.y + r.height - w, r.width, w), bottom);
  fill_rect(dc, wxRect(r.x + r.width - w, r.y, w, r.height), bottom);
}

void draw_bevel(wxDC& dc, const wxRect& r, bool sunken) {
  draw_bevel(dc, r, sunken, panel(), *wxWHITE, border());
}

void draw_desktop(wxDC& dc, const wxRect& r) {
  // a fine two-tone checker, like an old 16 color wallpaper
  static wxBrush brush;
  if (!brush.IsOk()) {
    wxBitmap tile(4, 4);
    wxMemoryDC m(tile);
    fill_rect(m, wxRect(0, 0, 4, 4), desktop());
    fill_rect(m, wxRect(0, 0, 2, 2), wxColour(0x0d, 0x85, 0x83));
    fill_rect(m, wxRect(2, 2, 2, 2), wxColour(0x0d, 0x85, 0x83));
    m.SelectObject(wxNullBitmap);
    brush = wxBrush(tile);
  }
  dc.SetPen(*wxTRANSPARENT_PEN);
  dc.SetBrush(brush);
  dc.DrawRectangle(r);
}

wxRect draw_window(wxDC& dc, const wxRect& r, const String& caption, const wxFont& f, int title_height, bool yellow, int text_left, int text_right) {
  int b = dip(2);
  fill_rect(dc, wxRect(r.x + dip(8), r.y + dip(8), r.width, r.height), shadow());
  fill_rect(dc, r, text());
  wxRect face = wxRect(r).Deflate(b);
  draw_bevel(dc, face, false);
  wxRect bar(face.x + 2 * b, face.y + 2 * b, face.width - 4 * b, title_height);
  fill_rect(dc, bar, yellow ? wxColour(0xf0, 0xa0, 0x10) : title());
  dc.SetFont(f);
  dc.SetTextForeground(yellow ? *wxBLACK : *wxWHITE);
  draw_text(dc, caption, wxRect(bar.x + dip(8) + text_left, bar.y, bar.width - dip(16) - text_left - text_right, bar.height));
  return wxRect(bar.x, bar.GetBottom() + 1, bar.width, face.GetBottom() + 1 - 2 * b - bar.GetBottom() - 1);
}

void draw_text(wxDC& dc, const String& text, const wxRect& r, bool centre) {
  if (r.width <= 0) return;
  String s = wxControl::Ellipsize(text, dc, wxELLIPSIZE_END, r.width, wxELLIPSIZE_FLAGS_NONE);
  wxSize size = dc.GetTextExtent(s);
  dc.DrawText(s, r.x + (centre ? (r.width - size.x) / 2 : 0), r.y + (r.height - size.y) / 2);
}

void draw_tab(wxDC& dc, const wxRect& r, const String& label, bool active, bool hover) {
  int b = dip(2);
  // the selected tab stands taller and covers the line it sits on
  wxRect t = active ? wxRect(r.x, r.y, r.width, r.height) : wxRect(r.x, r.y + dip(6), r.width, r.height - dip(6) - b);
  wxColour face = active ? panel() : hover ? wxColour(0xdc, 0xdc, 0xdc) : wxColour(0xb9, 0xb9, 0xb9);
  fill_rect(dc, wxRect(t.x, t.y + b, t.width, t.height - b), face);
  fill_rect(dc, wxRect(t.x + b, t.y, t.width - 2 * b, b), *wxWHITE);
  fill_rect(dc, wxRect(t.x, t.y + b, b, t.height - b), *wxWHITE);
  fill_rect(dc, wxRect(t.GetRight() + 1 - b, t.y + b, b, t.height - b), border());
  dc.SetFont(font(11, active));
  dc.SetTextForeground(theme::text());
  draw_text(dc, label, t, true);
}

void draw_status(wxDC& dc, const wxRect& r, int split, const String& left, const String& right) {
  fill_rect(dc, r, panel());
  dc.SetFont(font(10));
  dc.SetTextForeground(text());
  auto field = [&](const wxRect& f, const String& s) {
    fill_rect(dc, f, border());
    fill_rect(dc, wxRect(f.x + 1, f.y + 1, f.width - 1, f.height - 1), *wxWHITE);
    fill_rect(dc, wxRect(f.x + 1, f.y + 1, f.width - 2, f.height - 2), panel());
    draw_text(dc, s, wxRect(f.x + dip(8), f.y, f.width - dip(16), f.height));
  };
  int g = dip(3);
  field(wxRect(r.x + g, r.y + g, split, r.height - 2 * g), left);
  field(wxRect(r.x + 2 * g + split, r.y + g, r.width - 3 * g - split, r.height - 2 * g), right);
}

wxIcon logo_icon() {
  wxLogNull quiet; // without the file, title bars just have no icon
  return wxIcon(wxStandardPaths::Get().GetDataDir() + _("/resource/icon/app.ico"), wxBITMAP_TYPE_ICO, 32, 32);
}

int tab_width(wxDC& dc, const String& label) {
  dc.SetFont(font(11, true));
  return dc.GetTextExtent(label).x + dip(40);
}

long fullscreen_style() {
  return wxFULLSCREEN_NOBORDER | wxFULLSCREEN_NOCAPTION | wxFULLSCREEN_NOMENUBAR;
}

// ----------------------------------------------------------------------------- : Menu bar

#ifdef __WXMSW__
// Windows has no supported way to color a menu bar. These undocumented messages (used by Windows'
// own dark apps, and by Notepad++ and others) let the window paint the bar and its items itself.
namespace {
  const UINT WM_UAHDRAWMENU     = 0x0091;
  const UINT WM_UAHDRAWMENUITEM = 0x0092;
  struct UAHMENU { HMENU hmenu; HDC hdc; DWORD dwFlags; };
  union  UAHMENUITEMMETRICS { struct { DWORD cx, cy; } rgsizeBar[2]; struct { DWORD cx, cy; } rgsizePopup[4]; };
  struct UAHMENUPOPUPMETRICS { DWORD rgcx[4]; DWORD fUpdateMaxWidths : 2; };
  struct UAHMENUITEM { int iPosition; UAHMENUITEMMETRICS umim; UAHMENUPOPUPMETRICS umpm; };
  struct UAHDRAWMENUITEM { DRAWITEMSTRUCT dis; UAHMENU um; UAHMENUITEM umi; };

  COLORREF ref(const wxColour& c) { return (COLORREF)(c.Red() | (c.Green() << 8) | (c.Blue() << 16)); }

  void fill(HDC dc, const RECT& r, const wxColour& c) {
    HBRUSH b = CreateSolidBrush(ref(c));
    FillRect(dc, &r, b);
    DeleteObject(b);
  }

  // The menu bar's rectangle in window coordinates
  bool menu_bar_rect(HWND h, RECT& out) {
    MENUBARINFO mbi = {};
    mbi.cbSize = sizeof(mbi);
    if (!GetMenuBarInfo(h, OBJID_MENU, 0, &mbi)) return false;
    RECT wr;
    GetWindowRect(h, &wr);
    out = mbi.rcBar;
    OffsetRect(&out, -wr.left, -wr.top);
    return true;
  }

  HFONT menu_font() {
    static HFONT f = nullptr;
    if (!f) {
      NONCLIENTMETRICSW m = {};
      m.cbSize = sizeof(m);
      SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(m), &m, 0);
      f = CreateFontIndirectW(&m.lfMenuFont);
    }
    return f;
  }
}

bool menu_bar_message(wxWindow* frame, WXUINT msg, WXWPARAM, WXLPARAM lp, WXLRESULT* result) {
  HWND h = (HWND)frame->GetHWND();
  if (msg == WM_UAHDRAWMENU) {
    UAHMENU* um = (UAHMENU*)lp;
    RECT r;
    if (!menu_bar_rect(h, r)) return false;
    fill(um->hdc, r, panel());
    *result = TRUE;
    return true;
  }
  if (msg == WM_UAHDRAWMENUITEM) {
    UAHDRAWMENUITEM* d = (UAHDRAWMENUITEM*)lp;
    wchar_t label[256] = {};
    MENUITEMINFOW mii = {};
    mii.cbSize = sizeof(mii);
    mii.fMask = MIIM_STRING;
    mii.dwTypeData = label;
    mii.cch = 255;
    GetMenuItemInfoW(d->um.hmenu, d->umi.iPosition, TRUE, &mii);
    UINT state = d->dis.itemState;
    bool hot  = state & (ODS_HOTLIGHT | ODS_SELECTED);
    bool dim  = state & (ODS_GRAYED | ODS_DISABLED | ODS_INACTIVE);
    fill(d->um.hdc, d->dis.rcItem, hot ? accent() : panel());
    HGDIOBJ old = SelectObject(d->um.hdc, menu_font());
    SetBkMode(d->um.hdc, TRANSPARENT);
    SetTextColor(d->um.hdc, ref(hot ? accent_text() : dim ? text_dim() : text()));
    UINT flags = DT_CENTER | DT_SINGLELINE | DT_VCENTER;
    if (state & ODS_NOACCEL) flags |= DT_HIDEPREFIX;
    DrawTextW(d->um.hdc, label, -1, &d->dis.rcItem, flags);
    SelectObject(d->um.hdc, old);
    *result = TRUE;
    return true;
  }
  return false;
}

void cover_menu_bar_line(wxWindow* frame, WXUINT msg) {
  if (msg != WM_NCPAINT && msg != WM_NCACTIVATE) return;
  HWND h = (HWND)frame->GetHWND();
  RECT bar;
  if (!menu_bar_rect(h, bar)) return;
  RECT line = bar;
  line.top = bar.bottom;
  line.bottom = bar.bottom + 1;
  HDC dc = GetWindowDC(h);
  fill(dc, line, panel());
  ReleaseDC(h, dc);
}
#else
bool menu_bar_message(wxWindow*, WXUINT, WXWPARAM, WXLPARAM, WXLRESULT*) { return false; }
void cover_menu_bar_line(wxWindow*, WXUINT) {}
#endif

void show_fullscreen(wxFrame* frame, bool on) {
  frame->ShowFullScreen(on, fullscreen_style());
  #ifdef __WXMSW__
    // We go full screen before the window is first shown, so wx saved it as "hidden" and puts that back on leaving:
    // Windows then never paints it or sends it clicks again. Show it for real.
    if (!on && frame->IsShown()) ::ShowWindow((HWND)frame->GetHWND(), SW_SHOWNA);
  #endif
}

}
