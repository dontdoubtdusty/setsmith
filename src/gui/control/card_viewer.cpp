//+----------------------------------------------------------------------------+
//| Description:  Magic Set Editor - Program to make Magic (tm) cards          |
//| Copyright:    (C) Twan van Laarhoven and the other MSE developers          |
//| License:      GNU General Public License 2 or later (see file COPYING)     |
//+----------------------------------------------------------------------------+

// ----------------------------------------------------------------------------- : Includes

#include <util/prec.hpp>
#include <gui/control/card_viewer.hpp>
#include <data/stylesheet.hpp>
#include <data/settings.hpp>
#include <render/value/viewer.hpp>
#include <wx/dcbuffer.h>

// ----------------------------------------------------------------------------- : Events

DEFINE_EVENT_TYPE(EVENT_SIZE_CHANGE);

// ----------------------------------------------------------------------------- : CardViewer

CardViewer::CardViewer(Window* parent, int id, long style)
  : wxControl(parent, id, wxDefaultPosition, wxDefaultSize, style)
  , up_to_date(false)
{
  SetBackgroundStyle(wxBG_STYLE_PAINT);
}

wxSize CardViewer::DoGetBestSize() const {
  wxSize ws = GetSize(), cs = GetClientSize();
  if (set) {
    if (!stylesheet) stylesheet = set->stylesheet;
    StyleSheetSettings& ss = settings.stylesheetSettingsFor(*stylesheet);
    wxSize size(int(stylesheet->card_width * (150.0 / stylesheet->card_dpi) * zoom()), int(stylesheet->card_height * (150.0 / stylesheet->card_dpi) * zoom()));
    if (is_sideways(deg_to_rad(ss.card_angle()))) swap(size.x, size.y);
    return size + ws - cs;
  }
  return cs;
}

double CardViewer::zoom() const {
  StyleSheetSettings& ss = settings.stylesheetSettingsFor(*stylesheet);
  if (fit.x <= 0 || fit.y <= 0 || ss.card_zoom() != 1.0) return ss.card_zoom();
  double w = stylesheet->card_width * 150.0 / stylesheet->card_dpi, h = stylesheet->card_height * 150.0 / stylesheet->card_dpi;
  if (is_sideways(deg_to_rad(ss.card_angle()))) swap(w, h);
  // whole percents, so resizing the window by a pixel doesn't lay out the card again
  double z = floor(min(fit.x / w, fit.y / h) * 100) / 100;
  // Never above 1: every letter typed redraws the whole card, and at 1.5 that took 140 ms instead of 65 (2026-12-23)
  return max(0.5, min(1.0, z));
}

void CardViewer::setFit(const wxSize& area) {
  if (!set) { fit = area; return; }
  if (!stylesheet) stylesheet = set->stylesheet;
  double old = zoom();
  fit = area;
  if (zoom() == old) return;
  InvalidateBestSize();
  if (card) setCard(card, true); // text is laid out for one zoom
}

void CardViewer::redraw(const ValueViewer& v) {
  // Don't refresh if we OR ANOTHER CardViewer is drawing
  // drawing another viewer causes styles to be updated for its active card, which may be different,
  // causing the two viewers to continously refresh.
  if (drawing_card()) return;
  up_to_date = false;
  RefreshRect(getRotation().trRectToBB(v.boundingBoxBorder()), false);
}

void CardViewer::onChange() {
  redraw();
}

void CardViewer::redraw() {
  if (drawing_card()) return;
  up_to_date = false;
  Refresh(false);
}

void CardViewer::onChangeSize() {
  InvalidateBestSize();
  wxSize ws = GetSize(), cs = GetClientSize();
  wxSize desired_cs = (wxSize)getRotation().getExternalSize() + ws - cs;
  if (desired_cs != cs) {
    wxCommandEvent ev(EVENT_SIZE_CHANGE, GetId());
    ProcessEvent(ev);
  }
}

#ifdef _DEBUG
  DECLARE_DYNAMIC_ARG(bool, inOnPaint);
  IMPLEMENT_DYNAMIC_ARG(bool, inOnPaint, false);
#endif

void CardViewer::onPaint(wxPaintEvent&) {
  #ifdef _DEBUG
    // we don't want recursion
    if (inOnPaint()) {
      wxTrap();
    }
    WITH_DYNAMIC_ARG(inOnPaint, true);
  #endif
  wxSize cs = GetClientSize();
  if (cs.GetWidth() == 0 || cs.GetHeight() == 0) {
    return; // empty bitmaps are not allowed because some idiots think that 0 is not a number
  }
  if (!buffer.Ok() || buffer.GetWidth() != cs.GetWidth() || buffer.GetHeight() != cs.GetHeight()) {
    buffer = Bitmap(cs.GetWidth(), cs.GetHeight());
    up_to_date = false;
  }
  wxBufferedPaintDC dc(this, buffer);
  // scrolling
//  int dx = GetScrollPos(wxHORIZONTAL), dy = GetScrollPos(wxVERTICAL);
//  dc.SetDeviceOrigin(-dx, -dy);
  wxRegion clip = GetUpdateRegion();
//  clip.Offset(dx, dy);
  dc.SetDeviceClippingRegion(clip);
  // draw
  if (!up_to_date) {
    up_to_date = true;
    try {
      draw(dc);
    } CATCH_ALL_ERRORS(false); // don't show message boxes in onPaint!
  }
}

void CardViewer::drawViewer(RotatedDC& dc, ValueViewer& v) {
  if (shouldDraw(v)) v.draw(dc);
}

bool CardViewer::shouldDraw(const ValueViewer& v) const {
//  int dx = GetScrollPos(wxHORIZONTAL), dy = GetScrollPos(wxVERTICAL);
//  wxRegion clip = GetUpdateRegion();
//  clip.Offset(dx, dy);
  return GetUpdateRegion().Contains(getRotation().trRectToBB(v.boundingBoxBorder().toRect()).toRect()) != wxOutRegion;
}

// helper class for overdrawDC()
class CardViewer::OverdrawDC_aux : private wxClientDC {
protected:
  wxBufferedDC bufferedDC;
  
  OverdrawDC_aux(CardViewer* window)
    : wxClientDC(window)
  {
    bufferedDC.Init((wxClientDC*)this, window->buffer);
  }
};
class CardViewer::OverdrawDC : private OverdrawDC_aux, public RotatedDC {
public:
  OverdrawDC(CardViewer* window)
    : OverdrawDC_aux(window)
    , RotatedDC(bufferedDC, window->getRotation(), QUALITY_LOW)
  {}
};

shared_ptr<RotatedDC> CardViewer::overdrawDC() {
  #ifdef _DEBUG
    // don't call from onPaint
    if (inOnPaint()) {
      wxTrap();
    }
  #endif
  return shared_ptr<RotatedDC>(new OverdrawDC(this));
}

Rotation CardViewer::getRotation() const {
  // Same as DataViewer::getRotation, only taking into account scrolling
  if (!stylesheet) stylesheet = set->stylesheet;
  StyleSheetSettings& ss = settings.stylesheetSettingsFor(*stylesheet);
  int dx = CanScroll(wxHORIZONTAL) ? GetScrollPos(wxHORIZONTAL) : 0;
  int dy = CanScroll(wxVERTICAL) ? GetScrollPos(wxVERTICAL) : 0;
  return Rotation(deg_to_rad(ss.card_angle()), stylesheet->getCardRect().move(-dx,-dy,0,0), (150.0 / stylesheet->card_dpi) * zoom(), 1.0, ROTATION_ATTACH_TOP_LEFT);
}

// ----------------------------------------------------------------------------- : Event table

BEGIN_EVENT_TABLE(CardViewer, wxControl)
  EVT_PAINT(CardViewer::onPaint)
END_EVENT_TABLE  ()
