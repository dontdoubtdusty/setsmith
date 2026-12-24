//+----------------------------------------------------------------------------+
//| Description:  Setsmith - a little window inside the window                 |
//| License:      GNU General Public License 2 or later (see file COPYING)     |
//+----------------------------------------------------------------------------+

// ----------------------------------------------------------------------------- : Includes

#include <util/prec.hpp>
#include <gui/control/window_box.hpp>
#include <gui/theme.hpp>
#include <gui/icons.hpp>
#include <wx/dcbuffer.h>

// ----------------------------------------------------------------------------- : WindowBox

static int title_height() { return theme::dip(30); }
static int edge()         { return theme::dip(6); } // black outline and bevel
static int shade()        { return theme::dip(8); }
static int well_pad()     { return theme::dip(8); }

WindowBox::WindowBox(wxWindow* parent, const String& title, bool yellow, bool well, int button_id)
  : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL | wxFULL_REPAINT_ON_RESIZE | wxCLIP_CHILDREN)
  , title(title), yellow(yellow), well(well), button_id(button_id)
{
  SetBackgroundStyle(wxBG_STYLE_PAINT);
  Bind(wxEVT_PAINT,     &WindowBox::onPaint, this);
  Bind(wxEVT_SIZE,      &WindowBox::onSize,  this);
  Bind(wxEVT_LEFT_DOWN, &WindowBox::onMouse, this);
  Bind(wxEVT_LEFT_UP,   &WindowBox::onMouse, this);
}

void WindowBox::setChild(wxWindow* c) {
  child = c;
  Layout();
}

void WindowBox::setTitle(const String& t) {
  if (t == title) return;
  title = t;
  RefreshRect(wxRect(0, 0, GetClientSize().x, edge() + title_height()), false);
}

// ----------------------------------------------------------------------------- : Layout

wxRect WindowBox::frameRect() const {
  wxSize cs = GetClientSize();
  return wxRect(0, 0, cs.x - shade(), cs.y - shade());
}

wxRect WindowBox::innerRect() const {
  wxRect f = frameRect();
  return wxRect(f.x + edge(), f.y + edge() + title_height(), f.width - 2 * edge(), f.height - 2 * edge() - title_height());
}

wxRect WindowBox::buttonRect() const {
  wxRect f = frameRect();
  return wxRect(f.GetRight() + 1 - edge() - theme::dip(4 + 26), f.y + edge() + theme::dip(4), theme::dip(26), theme::dip(22));
}

wxSize WindowBox::frameSize() const {
  int pad = well ? 2 * well_pad() : 0;
  return wxSize(2 * edge() + shade() + pad, 2 * edge() + title_height() + shade() + pad);
}

bool WindowBox::Layout() {
  if (!child) return false;
  wxRect in = innerRect();
  if (well) {
    wxSize s = child->GetBestSize();
    child->SetSize(in.x + (in.width - s.x) / 2, in.y + (in.height - s.y) / 2, s.x, s.y);
  } else {
    child->SetSize(in.x, in.y, std::max(0, in.width), std::max(0, in.height));
  }
  return true;
}

void WindowBox::onSize(wxSizeEvent& ev) {
  Layout();
  ev.Skip();
}

// ----------------------------------------------------------------------------- : Drawing

void WindowBox::onPaint(wxPaintEvent&) {
  wxAutoBufferedPaintDC dc(this);
  wxSize cs = GetClientSize();
  theme::draw_desktop(dc, wxRect(0, 0, cs.x, cs.y));
  wxRect in = theme::draw_window(dc, frameRect(), title, theme::font(11, true), title_height(), yellow, 0, button_id ? theme::dip(30) : 0);
  if (well) {
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(theme::well()));
    dc.DrawRectangle(in);
  }
  if (button_id) {
    wxRect b = buttonRect();
    theme::draw_bevel(dc, b, pressed);
    dc.DrawBitmap(wxBitmap(draw_icon(_("minimize"), theme::dip(16))), b.x + (b.width - theme::dip(16)) / 2, b.y + (b.height - theme::dip(16)) / 2);
  }
}

// ----------------------------------------------------------------------------- : Mouse

void WindowBox::onMouse(wxMouseEvent& ev) {
  bool over = button_id && buttonRect().Contains(ev.GetPosition());
  bool click = over && pressed && ev.LeftUp();
  pressed = over && ev.LeftDown();
  if (button_id) RefreshRect(buttonRect(), false);
  if (click) {
    wxCommandEvent cmd(wxEVT_BUTTON, button_id);
    cmd.SetEventObject(this);
    ProcessEvent(cmd);
  }
}
