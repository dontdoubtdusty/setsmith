//+----------------------------------------------------------------------------+
//| Description:  Setsmith - a little window inside the window                 |
//| License:      GNU General Public License 2 or later (see file COPYING)     |
//+----------------------------------------------------------------------------+

#pragma once

#include <util/prec.hpp>
#include <wx/panel.h>

/// Setsmith: a panel that looks like an old PC window: a title bar, a beveled frame and a shadow on the desktop.
/** Holds one child, which fills it, or sits in the middle of a slate well.
 *  With a button id there is a box in the title bar that sends that command.
 */
class WindowBox : public wxPanel {
public:
  WindowBox(wxWindow* parent, const String& title, bool yellow = false, bool well = false, int button_id = 0);

  /// The control inside; it must have this box as its parent
  void setChild(wxWindow* child);
  void setTitle(const String& title);

  /// How much bigger than its child the box is
  wxSize frameSize() const;
  bool Layout() override;

private:
  String title;
  bool yellow, well, pressed = false;
  int button_id;
  wxWindow* child = nullptr;

  wxRect frameRect() const;   ///< the frame, without the shadow
  wxRect innerRect() const;   ///< the area under the title bar
  wxRect buttonRect() const;
  void onPaint(wxPaintEvent&);
  void onSize(wxSizeEvent&);
  void onMouse(wxMouseEvent&);
};
