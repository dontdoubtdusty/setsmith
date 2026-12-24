//+----------------------------------------------------------------------------+
//| Description:  Magic Set Editor - Program to make Magic (tm) cards          |
//| Copyright:    (C) Twan van Laarhoven and the other MSE developers          |
//| License:      GNU General Public License 2 or later (see file COPYING)     |
//+----------------------------------------------------------------------------+

// ----------------------------------------------------------------------------- : Includes

#include <util/prec.hpp>
#include <gui/welcome_window.hpp>
#include <gui/util.hpp>
#include <gui/theme.hpp>
#include <gui/icons.hpp>
#include <gui/new_window.hpp>
#include <gui/about_window.hpp>
#include <gui/set/window.hpp>
#include <util/window_id.hpp>
#include <data/settings.hpp>
#include <data/format/formats.hpp>
#include <wx/dcbuffer.h>
#include <wx/filename.h>
#include <wx/dirdlg.h>
#include <wx/choicdlg.h>
#include <wx/menu.h>
#include <algorithm>

// ----------------------------------------------------------------------------- : Look

using theme::dip;

// Setsmith: the home screen is the desktop of a friendly old PC (2026-12-23; before that, a dark dashboard).
namespace {
  const int TASKBAR = 52, TITLE = 42, LAST_WIDTH = 448;

  // The background of a set without a picture: always the same bright color for the same set
  wxColour set_colour(const SetSummary& s) {
    static const wxColour colours[] = {
      wxColour(0xc2, 0x2f, 0x35), wxColour(0x3a, 0x9b, 0x35), wxColour(0xb8, 0x75, 0x2a), wxColour(0x74, 0x46, 0xb8),
      wxColour(0x2f, 0x6f, 0xd0), wxColour(0xe2, 0x54, 0x2c), wxColour(0x0f, 0x8f, 0x8c), wxColour(0xb8, 0x3a, 0x80)};
    unsigned sum = 0;
    for (size_t i = 0; i < s.path.size(); ++i) sum = sum * 31 + (unsigned)(wxChar)s.path[i];
    return colours[sum % 8];
  }

  String game_label(const String& game) {
    if (game == _("magic")) return _("Magic");
    if (game == _("uvs"))   return _("UniVersus");
    return game;
  }

  // "UniVersus, 41 cards"
  String about_set(const SetSummary& s) {
    int n = (int)s.card_names.size();
    return game_label(s.game) + String::Format(n == 1 ? _(", %d card") : _(", %d cards"), n);
  }

  // "today", "yesterday", "5 days ago", else the date
  String when(const wxDateTime& t) {
    if (!t.IsValid()) return String();
    int days = (wxDateTime::Today() - wxDateTime(t).ResetTime()).GetDays();
    if (days <= 0) return _("Edited today");
    if (days == 1) return _("Edited yesterday");
    if (days < 14) return wxString::Format(_("Edited %d days ago"), days);
    return _("Edited ") + t.Format(_("%b %d, %Y"));
  }

  void fill(wxDC& dc, const wxRect& r, const wxColour& c) {
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(c));
    dc.DrawRectangle(r);
  }

  // One line of text in a font and color; returns the y below it
  int line(wxDC& dc, const String& text, int x, int y, int width, int size, bool bold, const wxColour& c) {
    dc.SetFont(theme::font(size, bold));
    dc.SetTextForeground(c);
    int h = dc.GetCharHeight();
    theme::draw_text(dc, text, wxRect(x, y, width, h));
    return y + h;
  }
}

// ----------------------------------------------------------------------------- : WelcomeWindow

WelcomeWindow::WelcomeWindow()
  : wxFrame(nullptr, wxID_ANY, _TITLE_("magic set editor"), wxDefaultPosition, wxSize(1180, 760), wxDEFAULT_FRAME_STYLE | wxCLIP_CHILDREN)
  , icon(theme::logo_icon())
{
  // the logo is pixel art, so it is only enlarged by whole steps
  Bitmap small_logo(load_resource_image(_("about")));
  if (small_logo.Ok()) logo = Bitmap(small_logo.ConvertToImage().Rescale(small_logo.GetWidth() * 3, small_logo.GetHeight() * 3, wxIMAGE_QUALITY_NEAREST));
  SetIcon(load_resource_icon(_("app")));
  SetBackgroundStyle(wxBG_STYLE_PAINT);
  SetClientSize(FromDIP(wxSize(1180, 760)));
  SetMinClientSize(FromDIP(wxSize(760, 520)));
  CentreOnScreen();
  wxAcceleratorEntry keys[3];
  keys[0].Set(wxACCEL_CTRL, (int)'O', ID_FILE_OPEN);
  keys[1].Set(wxACCEL_CTRL, (int)'N', ID_FILE_NEW);
  keys[2].Set(wxACCEL_NORMAL, WXK_F11, ID_WINDOW_FULLSCREEN);
  SetAcceleratorTable(wxAcceleratorTable(3, keys));
  rescan();
  // Setsmith: open full screen like the editor, before the first show so it never flashes (owner's choice, 2026-11-22)
  if (settings.set_window_fullscreen) setFullscreen(true);
}

// ----------------------------------------------------------------------------- : Data

void WelcomeWindow::rescan() {
  // Keep what is already known about a set that has not changed (its picture above all).
  map<String, SetSummary> old;
  for (SetSummary& s : sets) old[s.path] = std::move(s);
  sets.clear();
  for (const String& path : find_library_sets()) {
    auto it = old.find(path);
    wxDateTime modified = wxFileName(path).GetModificationTime();
    if (it != old.end() && it->second.modified.IsValid() && modified.IsValid() && it->second.modified == modified) {
      sets.push_back(std::move(it->second));
      continue;
    }
    SetSummary s;
    if (read_set_summary(path, s)) {
      for (auto p = pictures.begin(); p != pictures.end(); ) {
        if (p->first.first == path) p = pictures.erase(p); else ++p;
      }
      sets.push_back(std::move(s));
    }
  }
  std::stable_sort(sets.begin(), sets.end(), [](const SetSummary& a, const SetSummary& b) {
    if (!a.modified.IsValid() || !b.modified.IsValid()) return a.modified.IsValid();
    return a.modified.IsLaterThan(b.modified);
  });
  games.clear();
  for (const SetSummary& s : sets) {
    if (!s.game.empty() && std::find(games.begin(), games.end(), s.game) == games.end()) games.push_back(s.game);
  }
  if (!game_filter.empty() && std::find(games.begin(), games.end(), game_filter) == games.end()) game_filter.clear();
  // the taskbar holds the last few sets that are still there
  tasks.clear();
  for (const String& r : settings.recent_sets) {
    wxFileName f(r);
    f.Normalize(wxPATH_NORM_ABSOLUTE | wxPATH_NORM_DOTS);
    for (const SetSummary& s : sets) {
      if (s.path.CmpNoCase(f.GetFullPath()) == 0 && std::find(tasks.begin(), tasks.end(), s.path) == tasks.end()) tasks.push_back(s.path);
    }
    if (tasks.size() >= 5) break;
  }
  refilter();
}

void WelcomeWindow::refilter() {
  shown.clear();
  for (size_t i = 0; i < sets.size(); ++i) {
    if (game_filter.empty() || sets[i].game == game_filter) shown.push_back(i);
  }
  Refresh(false);
}

const SetSummary* WelcomeWindow::lastOpened() const {
  if (tasks.empty()) return nullptr;
  for (const SetSummary& s : sets) if (s.path == tasks.front()) return &s;
  return nullptr;
}

int WelcomeWindow::hitAt(const wxPoint& pos) const {
  for (auto it = hits.rbegin(); it != hits.rend(); ++it) {
    if (it->rect.Contains(pos)) return it->id;
  }
  return INT_MIN;
}

// ----------------------------------------------------------------------------- : Drawing

void WelcomeWindow::onPaint(wxPaintEvent&) {
  wxAutoBufferedPaintDC dc(this);
  draw(dc);
}

void WelcomeWindow::draw(wxDC& dc) {
  hits.clear();
  wxSize ws = GetClientSize();
  theme::draw_desktop(dc, wxRect(0, 0, ws.x, ws.y));
  int pad = dip(28), bar = dip(TASKBAR);
  const SetSummary* last = lastOpened();
  bool side = last && ws.x >= dip(1180); // room for the Last opened window
  int side_width = side ? dip(LAST_WIDTH) + pad : 0;
  int height = ws.y - bar - 2 * pad;
  drawSets(dc, wxRect(pad, pad, ws.x - 2 * pad - side_width, height));

  if (side) {
    int x = ws.x - pad - dip(LAST_WIDTH);
    bool brand = logo.Ok() && height >= dip(780);
    wxRect in = theme::draw_window(dc, wxRect(x, pad, dip(LAST_WIDTH), brand ? dip(640) : std::min(height, dip(640))), _("Last opened"), theme::font(12, true), dip(32));
    in.Deflate(dip(16));
    int go = dip(62), text = dip(76);
    wxRect picture(in.x, in.y, in.width, in.height - go - text - dip(10));
    drawPicture(dc, *last, picture);
    int y = line(dc, last->title, in.x, picture.GetBottom() + dip(12), in.width, 18, true, theme::text());
    line(dc, about_set(*last) + _(". ") + when(last->modified), in.x, y + dip(2), in.width, 11, false, theme::text());
    drawButton(dc, HIT_CONTINUE, wxRect(in.x, in.GetBottom() + 1 - go, in.width, go), _("Continue"), String(), true);
    if (brand) {
      int top = pad + dip(640), space = ws.y - bar - top;
      dc.DrawBitmap(logo, x + (dip(LAST_WIDTH) - logo.GetWidth()) / 2, top + (space - logo.GetHeight()) / 2, true);
    }
  }
  drawTaskbar(dc, wxRect(0, ws.y - bar, ws.x, bar));
}

// The main window: buttons, a tab per game, the sets, and a status bar
void WelcomeWindow::drawSets(wxDC& dc, const wxRect& r) {
  bool full = IsFullScreen();
  int bw = dip(32), bh = dip(28);
  wxRect in = theme::draw_window(dc, r, GetTitle(), theme::font(14, true), dip(TITLE), false, icon.GetWidth(), dip(110));
  if (icon.IsOk()) dc.DrawIcon(icon, in.x + dip(4), in.y - dip(TITLE) + (dip(TITLE) - icon.GetHeight()) / 2);
  int right = in.GetRight() + 1 - dip(6), by = in.y - dip(TITLE) + (dip(TITLE) - bh) / 2;
  auto window_button = [&](int id, const String& name) {
    right -= bw;
    wxRect b(right, by, bw, bh);
    int is = dip(16), push = pressed == id && hover == id ? dip(1) : 0;
    theme::draw_bevel(dc, b, push > 0);
    dc.DrawBitmap(wxBitmap(draw_icon(name, is)), b.x + (bw - is) / 2 + push, b.y + (bh - is) / 2 + push);
    hits.push_back({id, b});
    right -= dip(3);
  };
  // as a normal window, Windows already shows minimize and close
  if (full) window_button(HIT_CLOSE, _("close"));
  window_button(HIT_FULLSCREEN, full ? _("fullscreen_exit") : _("fullscreen"));
  if (full) window_button(HIT_MINIMIZE, _("minimize"));

  // Buttons
  int x = in.x + dip(10), y = in.y + dip(12), h = dip(50);
  x += drawButton(dc, HIT_NEW,     wxRect(x, y, 0, h), _("New set"), _("new")) + dip(8);
  x += drawButton(dc, HIT_OPEN,    wxRect(x, y, 0, h), _("Open..."), _("open")) + dip(8);
  x += drawButton(dc, HIT_FOLDERS, wxRect(x, y, 0, h), _("Folders"), _("folder")) + dip(8);
  if (lastOpened() && GetClientSize().x < dip(1180)) drawButton(dc, HIT_CONTINUE, wxRect(x, y, 0, h), _("Continue"), String(), true);
  y += h + dip(12);

  // The sheet the tabs belong to
  int tab = dip(42), status = dip(30), b = dip(2);
  wxRect sheet(in.x + dip(6), y + tab - b, in.width - dip(12), in.GetBottom() + 1 - status - dip(6) - (y + tab - b));
  theme::draw_bevel(dc, sheet, false);
  x = sheet.x + dip(8);
  for (int i = -1; i < (int)games.size(); ++i) {
    if (i >= 0 && games.size() < 2) break;
    size_t n = i < 0 ? sets.size() : std::count_if(sets.begin(), sets.end(), [&](const SetSummary& s) { return s.game == games[i]; });
    String label = (i < 0 ? String(_("All")) : game_label(games[i])) + String::Format(_("  %d"), (int)n);
    int id = HIT_FILTER - (i + 1);
    wxRect t(x, y, theme::tab_width(dc, label), tab);
    theme::draw_tab(dc, t, label, i < 0 ? game_filter.empty() : game_filter == games[i], hover == id);
    hits.push_back({id, t});
    x += t.width + dip(3);
  }

  // The sets, in a white field
  wxRect field = wxRect(sheet).Deflate(dip(12));
  theme::draw_bevel(dc, field, true, theme::field(), wxColour(0xe6, 0xe6, 0xe6), wxColour(0x50, 0x50, 0x50));
  wxRect view = wxRect(field).Deflate(b);
  int margin = dip(14), bar = dip(20);
  int space = view.width - 2 * margin - bar;
  int cols = std::max(1, space / dip(270));
  int tw = space / cols, th = dip(344);
  int rows = ((int)shown.size() + cols - 1) / cols;
  int total = rows * th + 2 * margin;
  max_scroll = std::max(0, total - view.height);
  scroll = std::min(scroll, max_scroll);
  {
    wxDCClipper clip(dc, view);
    for (size_t i = 0; i < shown.size(); ++i) {
      wxRect t(view.x + margin + (int)(i % cols) * tw, view.y + margin + (int)(i / cols) * th - scroll, tw, th);
      if (!t.Intersects(view)) continue;
      drawTile(dc, sets[shown[i]], t, hover == (int)i);
      hits.push_back({(int)i, t.Intersect(view)});
    }
    if (sets.empty()) {
      line(dc, _("No sets yet. Make one with New set, or use Folders to watch a folder that has some."), view.x + 2 * margin, view.y + 2 * margin, view.width - 4 * margin, 12, false, theme::text());
    }
  }
  if (max_scroll > 0) {
    wxRect track(view.GetRight() + 1 - bar, view.y, bar, view.height);
    fill(dc, track, wxColour(0xe6, 0xe6, 0xe6));
    int size = std::max(dip(40), view.height * view.height / total);
    drag_range = std::max(1, view.height - size);
    wxRect thumb(track.x, track.y + (int)((double)drag_range * scroll / max_scroll), bar, size);
    theme::draw_bevel(dc, thumb, false);
    hits.push_back({HIT_THUMB, thumb});
  }
  theme::draw_status(dc, wxRect(in.x + dip(3), in.GetBottom() + 1 - status, in.width - dip(6), status), dip(200),
    String::Format(shown.size() == 1 ? _("%d set") : _("%d sets"), (int)shown.size()), hover >= 0 && hover < (int)shown.size() ? sets[shown[hover]].path : default_watched_folder());
}

// A set: its picture, title, game and card count, and date. Teal under the mouse.
void WelcomeWindow::drawTile(wxDC& dc, const SetSummary& s, const wxRect& r, bool hot) {
  int pad = dip(10);
  if (hot) fill(dc, wxRect(r).Deflate(dip(2)), theme::accent());
  wxRect picture(r.x + pad, r.y + pad, r.width - 2 * pad, dip(252));
  drawPicture(dc, s, picture);
  int y = picture.GetBottom() + dip(7);
  y = line(dc, s.title, picture.x, y, picture.width, 13, true, hot ? theme::accent_text() : theme::text());
  y = line(dc, about_set(s), picture.x, y, picture.width, 10, false, hot ? theme::accent_text() : theme::text_dim());
  line(dc, when(s.modified), picture.x, y, picture.width, 10, false, hot ? theme::accent_text() : theme::text_dim());
}

// A set's picture cropped to fill r, in a black frame. Until it is loaded (or without one) the set's color and code.
void WelcomeWindow::drawPicture(wxDC& dc, const SetSummary& s, const wxRect& frame) {
  fill(dc, frame, theme::text());
  wxRect r = wxRect(frame).Deflate(dip(3));
  if (r.width <= 0 || r.height <= 0) return;
  if (!s.image.IsOk()) {
    fill(dc, r, set_colour(s));
    dc.SetFont(theme::font(42, true));
    dc.SetTextForeground(*wxWHITE);
    theme::draw_text(dc, s.code.empty() ? s.title.Left(3).Upper() : s.code, r, true);
    return;
  }
  wxBitmap& bmp = pictures[make_pair(s.path, r.width)];
  if (!bmp.IsOk() || bmp.GetSize() != r.GetSize()) {
    const wxImage& src = s.image;
    double scale = std::max((double)r.width / src.GetWidth(), (double)r.height / src.GetHeight());
    int cw = std::max(1, std::min(src.GetWidth(),  (int)(r.width / scale + 0.999)));
    int ch = std::max(1, std::min(src.GetHeight(), (int)(r.height / scale + 0.999)));
    bmp = wxBitmap(src.GetSubImage(wxRect((src.GetWidth() - cw) / 2, (src.GetHeight() - ch) / 4, cw, ch)).Scale(r.width, r.height, wxIMAGE_QUALITY_HIGH));
  }
  dc.DrawBitmap(bmp, r.x, r.y);
}

void WelcomeWindow::drawTaskbar(wxDC& dc, const wxRect& r) {
  fill(dc, r, theme::panel());
  fill(dc, wxRect(r.x, r.y, r.width, dip(2)), *wxWHITE);
  int y = r.y + dip(8), h = r.height - dip(14), x = dip(8);
  dc.SetFont(theme::font(13, true));
  wxRect start(x, y, icon.GetWidth() + dc.GetTextExtent(_("Setsmith")).x + dip(24), h);
  theme::draw_bevel(dc, start, pressed == HIT_ABOUT && hover == HIT_ABOUT);
  if (icon.IsOk()) dc.DrawIcon(icon, x + dip(6), y + (h - icon.GetHeight()) / 2);
  dc.SetTextForeground(theme::text());
  theme::draw_text(dc, _("Setsmith"), wxRect(x + icon.GetWidth() + dip(12), y, start.width, h));
  hits.push_back({HIT_ABOUT, start});
  x += start.width + dip(8);
  int w = dip(210);
  for (size_t i = 0; i < tasks.size() && x + w < r.width; ++i) {
    int id = HIT_TASK - (int)i;
    String title;
    for (const SetSummary& s : sets) if (s.path == tasks[i]) title = s.title;
    wxRect b(x, y, w, h);
    theme::draw_bevel(dc, b, pressed == id && hover == id, hover == id ? wxColour(0xe4, 0xe4, 0xe4) : theme::panel(), *wxWHITE, theme::border());
    dc.SetFont(theme::font(11));
    dc.SetTextForeground(theme::text());
    theme::draw_text(dc, title, wxRect(b.x + dip(10), b.y, b.width - dip(20), b.height));
    hits.push_back({id, b});
    x += w + dip(6);
  }
}

int WelcomeWindow::drawButton(wxDC& dc, int id, wxRect r, const String& label, const String& icon_name, bool gold) {
  dc.SetFont(theme::font(gold && r.width > 0 ? 18 : 12, true));
  int is = icon_name.empty() ? 0 : dip(32);
  if (r.width == 0) r.width = dc.GetTextExtent(label).x + is + dip(is ? 34 : 44);
  bool down = pressed == id && hover == id;
  int push = down ? dip(1) : 0;
  if (gold) {
    fill(dc, wxRect(r).Inflate(dip(2)), theme::text());
    theme::draw_bevel(dc, r, down, hover == id ? wxColour(0xff, 0xe0, 0x60) : theme::gold(), wxColour(0xff, 0xf3, 0xb0), theme::gold_dark());
  } else {
    theme::draw_bevel(dc, r, down, hover == id ? wxColour(0xe4, 0xe4, 0xe4) : theme::panel(), *wxWHITE, theme::border());
  }
  dc.SetTextForeground(theme::text());
  if (is) {
    dc.DrawBitmap(wxBitmap(draw_icon(icon_name, is)), r.x + dip(10) + push, r.y + (r.height - is) / 2 + push, true);
    theme::draw_text(dc, label, wxRect(r.x + is + dip(18) + push, r.y + push, r.width - is - dip(18), r.height));
  } else {
    theme::draw_text(dc, label, wxRect(r.x + push, r.y + push, r.width, r.height), true);
  }
  hits.push_back({id, r});
  return r.width;
}

// ----------------------------------------------------------------------------- : Events

void WelcomeWindow::setScroll(int to) {
  to = std::max(0, std::min(max_scroll, to));
  if (to == scroll) return;
  scroll = to;
  Refresh(false);
}

void WelcomeWindow::onMouseMove(wxMouseEvent& ev) {
  if (pressed == HIT_THUMB) {
    setScroll(drag_scroll + (int)((double)(ev.GetY() - drag_from) * max_scroll / drag_range));
    return;
  }
  int id = hitAt(ev.GetPosition());
  if (id == hover) return;
  hover = id;
  SetCursor(id == INT_MIN || id == HIT_THUMB ? wxNullCursor : wxCursor(wxCURSOR_HAND));
  Refresh(false);
}

void WelcomeWindow::onMouseLeave(wxMouseEvent&) {
  hover = INT_MIN;
  SetCursor(wxNullCursor);
  Refresh(false);
}

void WelcomeWindow::onWheel(wxMouseEvent& ev) {
  setScroll(scroll - ev.GetWheelRotation() * dip(120) / std::max(1, ev.GetWheelDelta()));
}

void WelcomeWindow::onSize(wxSizeEvent& ev) {
  Refresh(false);
  ev.Skip();
}

void WelcomeWindow::onCaptureLost(wxMouseCaptureLostEvent&) {
  pressed = INT_MIN;
  Refresh(false);
}

void WelcomeWindow::onLeftDown(wxMouseEvent& ev) {
  pressed = hover = hitAt(ev.GetPosition());
  drag_from = ev.GetY();
  drag_scroll = scroll;
  if (pressed == INT_MIN) return;
  CaptureMouse();
  Refresh(false);
}

void WelcomeWindow::onLeftUp(wxMouseEvent& ev) {
  if (HasCapture()) ReleaseMouse();
  int id = hitAt(ev.GetPosition());
  bool click = id != INT_MIN && id == pressed; // a click starts and ends on the same thing
  pressed = INT_MIN;
  Refresh(false);
  if (!click) return;
  if (id == HIT_OPEN)            onOpenSet();
  else if (id == HIT_NEW)        onNewSet();
  else if (id == HIT_ABOUT)      { AboutWindow wnd(this); wnd.ShowModal(); }
  else if (id == HIT_FULLSCREEN) setFullscreen(!IsFullScreen());
  else if (id == HIT_MINIMIZE)   Iconize();
  else if (id == HIT_CLOSE)      Close();
  else if (id == HIT_FOLDERS)    { wxRect r; for (const Hit& h : hits) if (h.id == HIT_FOLDERS) r = h.rect; showFoldersMenu(r); }
  else if (id == HIT_CONTINUE)   { if (!tasks.empty()) openSet(String(tasks.front())); }
  else if (id <= HIT_FILTER) {
    int i = HIT_FILTER - id - 1;
    game_filter = i < 0 ? String() : games[i];
    scroll = 0;
    refilter();
  }
  else if (id <= HIT_TASK)        { if (HIT_TASK - id < (int)tasks.size()) openSet(String(tasks[HIT_TASK - id])); }
  else if (id >= 0 && id < (int)shown.size()) openSet(String(sets[shown[id]].path));
}

void WelcomeWindow::onRightUp(wxMouseEvent& ev) {
  int id = hitAt(ev.GetPosition());
  if (id >= 0 && id < (int)shown.size()) showTileMenu(shown[id]);
}

void WelcomeWindow::onKey(wxCommandEvent& ev) {
  if (ev.GetId() == ID_FILE_OPEN) onOpenSet();
  else if (ev.GetId() == ID_WINDOW_FULLSCREEN) setFullscreen(!IsFullScreen());
  else onNewSet();
}

// Full screen on or off; remembered for the next start and for the editor
void WelcomeWindow::setFullscreen(bool on) {
  theme::show_fullscreen(this, on);
  settings.set_window_fullscreen = on;
  Refresh(false);
}

void WelcomeWindow::onActivate(wxActivateEvent& ev) {
  // Pick up sets that were added, changed or removed while the window was in the background.
  if (ev.GetActive()) rescan();
  ev.Skip();
}

void WelcomeWindow::onIdle(wxIdleEvent& ev) {
  // Setsmith: show errors such as "Error loading set" (there is no Console tab to collect them)
  show_queued_messages(this);
  // Decode one tile picture per idle pass, in display order, so the window stays responsive.
  for (size_t i : shown) {
    if (sets[i].image_loaded) continue;
    load_tile_image(sets[i]);
    if (sets[i].image.IsOk()) Refresh(false);
    ev.RequestMore();
    return;
  }
}

// ----------------------------------------------------------------------------- : Actions

void WelcomeWindow::openSet(const String& path) {
  wxBusyCursor wait;
  try {
    close(import_set(path));
  } catch (Error& e) {
    handle_error(_("Error loading set: ") + e.what());
    // a recent set that cannot be opened is dropped, so the error does not come back
    settings.recent_sets.erase(std::remove(settings.recent_sets.begin(), settings.recent_sets.end(), path), settings.recent_sets.end());
    rescan();
  }
}

void WelcomeWindow::onOpenSet() {
  wxFileDialog dlg(this, _TITLE_("open set"), settings.default_set_dir, wxEmptyString, import_formats(), wxFD_OPEN);
  if (dlg.ShowModal() != wxID_OK) return;
  settings.default_set_dir = dlg.GetDirectory();
  openSet(dlg.GetPath());
}

void WelcomeWindow::onNewSet() {
  close(new_set_window(this));
}

// Folders: add a watched folder, or stop watching one. Documents\Setsmith Cards is always watched.
void WelcomeWindow::showFoldersMenu(const wxRect& below) {
  enum { ADD = 1, REMOVE = 100 };
  wxMenu menu;
  menu.Append(ADD, _("Watch a folder..."));
  menu.AppendSeparator();
  menu.Append(wxID_ANY, _("Always watched: ") + default_watched_folder())->Enable(false);
  for (size_t i = 0; i < settings.watched_folders.size(); ++i) {
    menu.Append(REMOVE + (int)i, _("Stop watching ") + settings.watched_folders[i]);
  }
  int choice = GetPopupMenuSelectionFromUser(menu, wxPoint(below.x, below.GetBottom() + FromDIP(4)));
  if (choice == ADD) {
    wxDirDialog dlg(this, _("Choose a folder with sets to show on the home screen"), settings.default_set_dir);
    if (dlg.ShowModal() != wxID_OK) return;
    String folder = dlg.GetPath();
    bool known = false;
    for (const String& f : settings.watched_folders) if (f.CmpNoCase(folder) == 0) known = true;
    if (!known) settings.watched_folders.push_back(folder);
    rescan();
  } else if (choice >= REMOVE && choice - REMOVE < (int)settings.watched_folders.size()) {
    settings.watched_folders.erase(settings.watched_folders.begin() + (choice - REMOVE));
    rescan();
  }
}

// Right-click on a tile: open, pick the tile picture, show the file, forget a recent set.
void WelcomeWindow::showTileMenu(size_t set_index) {
  enum { OPEN = 1, PICTURE, SHOW, FORGET };
  const SetSummary s = sets[set_index];
  bool recent = false;
  for (const String& r : settings.recent_sets) if (r.CmpNoCase(s.path) == 0) recent = true;
  wxMenu menu;
  menu.Append(OPEN, _("Open"));
  menu.Append(PICTURE, _("Choose picture..."))->Enable(!s.card_names.empty());
  menu.Append(SHOW, _("Show in folder"));
  if (recent) { menu.AppendSeparator(); menu.Append(FORGET, _("Remove from recent sets")); }
  int choice = GetPopupMenuSelectionFromUser(menu);
  if (choice == OPEN) openSet(s.path);
  else if (choice == PICTURE) {
    wxArrayString names;
    for (const String& n : s.card_names) names.Add(n.empty() ? String(_("(unnamed card)")) : n);
    wxSingleChoiceDialog dlg(this, _("Whose art should be the picture?"), _("Picture for ") + s.title, names);
    theme::apply(&dlg);
    for (size_t i = 0; i < s.card_names.size(); ++i) {
      if (s.card_names[i] == s.tile_card) dlg.SetSelection((int)i);
    }
    if (dlg.ShowModal() != wxID_OK) return;
    wxBusyCursor wait;
    try {
      save_tile_card(s.path, s.card_names[dlg.GetSelection()]);
    } catch (Error& e) {
      handle_error(_("Could not save the picture: ") + e.what());
    }
    rescan();
  } else if (choice == SHOW) {
    wxExecute(_("explorer /select,\"") + s.path + _("\""));
  } else if (choice == FORGET) {
    auto& rs = settings.recent_sets;
    rs.erase(std::remove_if(rs.begin(), rs.end(), [&](const String& r) { return r.CmpNoCase(s.path) == 0; }), rs.end());
    rescan();
  }
}

void WelcomeWindow::close(const SetP& set) {
  if (!set) return;
  // the editor opens on the same monitor as the dashboard
  SetWindow* editor = new SetWindow(nullptr, set);
  editor->Move(GetPosition());
  editor->Show();
  Close();
}

BEGIN_EVENT_TABLE(WelcomeWindow, wxFrame)
  EVT_PAINT        (WelcomeWindow::onPaint)
  EVT_MOTION       (WelcomeWindow::onMouseMove)
  EVT_LEAVE_WINDOW (WelcomeWindow::onMouseLeave)
  EVT_LEFT_DOWN    (WelcomeWindow::onLeftDown)
  EVT_LEFT_DCLICK  (WelcomeWindow::onLeftDown)
  EVT_LEFT_UP      (WelcomeWindow::onLeftUp)
  EVT_MOUSE_CAPTURE_LOST(WelcomeWindow::onCaptureLost)
  EVT_RIGHT_UP     (WelcomeWindow::onRightUp)
  EVT_MOUSEWHEEL   (WelcomeWindow::onWheel)
  EVT_SIZE         (WelcomeWindow::onSize)
  EVT_ACTIVATE     (WelcomeWindow::onActivate)
  EVT_IDLE         (WelcomeWindow::onIdle)
  EVT_MENU         (ID_FILE_OPEN, WelcomeWindow::onKey)
  EVT_MENU         (ID_FILE_NEW,  WelcomeWindow::onKey)
  EVT_MENU         (ID_WINDOW_FULLSCREEN, WelcomeWindow::onKey)
END_EVENT_TABLE  ()
