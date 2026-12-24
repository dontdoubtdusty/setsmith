//+----------------------------------------------------------------------------+
//| Description:  Setsmith - a toolbar with beveled buttons                |
//| License:      GNU General Public License 2 or later (see file COPYING)     |
//+----------------------------------------------------------------------------+

// ----------------------------------------------------------------------------- : Includes

#include <util/prec.hpp>
#include <gui/control/themed_toolbar.hpp>
#include <gui/theme.hpp>
#ifdef __WXMSW__
  #include <wx/msw/dc.h>
  #include <windows.h>
  #include <commctrl.h>
#endif

// ----------------------------------------------------------------------------- : ThemedToolBar

ThemedToolBar::ThemedToolBar(wxWindow* parent, wxWindowID id, long style)
  : wxToolBar(parent, id, wxDefaultPosition, wxDefaultSize, style)
{
  SetBackgroundColour(theme::panel());
  SetForegroundColour(theme::text());
  SetToolBitmapSize(wxSize(theme::dip(32), theme::dip(32)));
  SetToolPacking(2);
  SetToolSeparation(12);
}

#ifdef __WXMSW__
bool ThemedToolBar::MSWOnNotify(int idCtrl, WXLPARAM lParam, WXLPARAM* result) {
  NMHDR* hdr = (NMHDR*)lParam;
  if (hdr->code != NM_CUSTOMDRAW || hdr->hwndFrom != (HWND)GetHWND()) {
    return wxToolBar::MSWOnNotify(idCtrl, lParam, result);
  }
  NMTBCUSTOMDRAW* cd = (NMTBCUSTOMDRAW*)lParam;
  switch (cd->nmcd.dwDrawStage) {
    case CDDS_PREPAINT:
      *result = CDRF_NOTIFYITEMDRAW;
      return true;
    case CDDS_ITEMPREPAINT: {
      UINT state = cd->nmcd.uItemState;
      bool disabled = state & CDIS_DISABLED;
      bool checked  = state & CDIS_CHECKED;
      bool hot      = (state & CDIS_HOT) && !disabled;
      bool pressed  = (state & CDIS_SELECTED) && !disabled;
      if (hot || pressed || checked) {
        wxDCTemp dc((WXHDC)cd->nmcd.hdc);
        RECT r = cd->nmcd.rc;
        theme::draw_bevel(dc, wxRect(r.left, r.top, r.right - r.left, r.bottom - r.top), pressed || checked);
      }
      cd->clrText = cd->clrTextHighlight = 0;
      *result = TBCDRF_NOBACKGROUND | TBCDRF_NOEDGES | TBCDRF_NOOFFSET | TBCDRF_NOMARK | TBCDRF_NOETCHEDEFFECT | CDRF_DODEFAULT;
      return true;
    }
    default:
      *result = CDRF_DODEFAULT;
      return true;
  }
}
#endif
