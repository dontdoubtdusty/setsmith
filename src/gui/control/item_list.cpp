//+----------------------------------------------------------------------------+
//| Description:  Magic Set Editor - Program to make Magic (tm) cards          |
//| Copyright:    (C) Twan van Laarhoven and the other MSE developers          |
//| License:      GNU General Public License 2 or later (see file COPYING)     |
//+----------------------------------------------------------------------------+

// ----------------------------------------------------------------------------- : Includes

#include <util/prec.hpp>
#include <gui/control/item_list.hpp>
#include <gui/util.hpp>
#include <gui/theme.hpp>
#include <wx/imaglist.h>
#ifdef __WXMSW__
  #include <windows.h>
  #include <commctrl.h>
  #include <wx/msw/dc.h>
#endif

// ----------------------------------------------------------------------------- : ItemList

ItemList::ItemList(Window* parent, int id, long additional_style, bool multi_sel)
  : wxListView(parent, id, wxDefaultPosition, wxDefaultSize, additional_style | wxLC_REPORT | wxLC_VIRTUAL | (multi_sel ? 0 : wxLC_SINGLE_SEL))
  , selected_item_pos(-1)
  , sort_by_column(-1), sort_ascending(true)
{
  // create image list
  // Setsmith: it holds only pictures of rows now (the header draws its own sort arrow); its height sets the row height
  wxImageList* il = new wxImageList(IMAGE_WIDTH, IMAGE_HEIGHT);
  AssignImageList(il, wxIMAGE_LIST_SMALL);
  // Theming things wx fails to do for us
  #if defined(__WXMSW__) && defined(LVS_EX_DOUBLEBUFFER)
    // Use double buffering
    ListView_SetExtendedListViewStyle(GetHwnd(), ListView_GetExtendedListViewStyle(GetHwnd()) | LVS_EX_DOUBLEBUFFER);
  #endif
}

#ifdef __WXMSW__
// Setsmith: rows and header are drawn here, like a list on an old PC: striped rows, teal selection, beveled header.

static COLORREF win_colour(const wxColour& c) { return (COLORREF)(c.Red() | (c.Green() << 8) | (c.Blue() << 16)); }
static void fill(HDC dc, const RECT& r, const wxColour& c) {
  // the DC brush needs no creating or deleting
  SetDCBrushColor(dc, win_colour(c));
  FillRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH));
}
static UINT text_flags(int fmt) {
  int align = fmt & LVCFMT_JUSTIFYMASK;
  return DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS | (align == LVCFMT_RIGHT ? DT_RIGHT : align == LVCFMT_CENTER ? DT_CENTER : DT_LEFT);
}

bool ItemList::MSWOnNotify(int idCtrl, WXLPARAM lParam, WXLPARAM* result) {
  NMHDR* hdr = (NMHDR*)lParam;
  if (hdr->code == NM_CUSTOMDRAW && (hdr->hwndFrom == GetHwnd() || hdr->hwndFrom == ListView_GetHeader(GetHwnd()))) {
    bool header = hdr->hwndFrom != GetHwnd();
    NMCUSTOMDRAW* cd = (NMCUSTOMDRAW*)lParam;
    *result = CDRF_DODEFAULT;
    if (cd->dwDrawStage == CDDS_PREPAINT) {
      *result = CDRF_NOTIFYITEMDRAW | (header ? CDRF_NOTIFYPOSTPAINT : 0);
    } else if (cd->dwDrawStage == CDDS_POSTPAINT && header) {
      // the empty part after the last column
      RECT rest;
      ::GetClientRect(hdr->hwndFrom, &rest);
      for (int i = 0; i < GetColumnCount(); ++i) {
        RECT cell;
        if (Header_GetItemRect(hdr->hwndFrom, i, &cell)) rest.left = std::max(rest.left, cell.right);
      }
      if (rest.left < rest.right) drawHeaderCell(cd->hdc, rest, -1, false);
    } else if (cd->dwDrawStage == CDDS_ITEMPREPAINT) {
      if (header) drawHeaderCell(cd->hdc, cd->rc, (int)cd->dwItemSpec, cd->uItemState & CDIS_SELECTED);
      else        drawRow(cd->hdc, (long)cd->dwItemSpec);
      *result = CDRF_SKIPDEFAULT;
    }
    return true;
  }
  return wxListView::MSWOnNotify(idCtrl, lParam, result);
}

void ItemList::drawHeaderCell(WXHDC hdc, const tagRECT& cell, int col, bool pressed) {
  HDC dc = (HDC)hdc;
  RECT r = cell;
  fill(dc, r, theme::panel());
  RECT line = r; line.top = line.bottom - 2;
  fill(dc, line, theme::border());
  line = r; line.bottom = line.top + 2;
  fill(dc, line, pressed ? theme::border() : *wxWHITE);
  if (col < 0) return;
  line = r; line.right = line.left + 2;
  fill(dc, line, pressed ? theme::border() : *wxWHITE);
  line = r; line.left = line.right - 2;
  fill(dc, line, theme::border());
  // label, with room for the sort arrow
  wchar_t label[256] = {};
  LVCOLUMNW c = {};
  c.mask = LVCF_TEXT | LVCF_FMT;
  c.pszText = label;
  c.cchTextMax = 255;
  ListView_GetColumn(GetHwnd(), col, &c);
  int pad = FromDIP(8);
  RECT t = {r.left + pad, r.top, r.right - pad, r.bottom};
  if (col == sort_by_column) {
    int size = FromDIP(5), x = t.right - size, y = (r.top + r.bottom) / 2;
    for (int i = 0; i < size; ++i) {
      int row = sort_ascending ? y - size / 2 + i : y + size / 2 - i;
      RECT step = {x - i, row, x + i + 1, row + 1};
      fill(dc, step, theme::text());
    }
    t.right -= 3 * size;
  }
  HGDIOBJ old = SelectObject(dc, (HFONT)GetFont().GetHFONT());
  SetBkMode(dc, TRANSPARENT);
  SetTextColor(dc, win_colour(theme::text()));
  DrawTextW(dc, label, -1, &t, text_flags(c.fmt));
  SelectObject(dc, old);
}

void ItemList::drawRow(WXHDC hdc, long pos) {
  if (pos < 0 || (size_t)pos >= sorted_list.size()) return;
  HDC dc = (HDC)hdc;
  bool selected = ListView_GetItemState(GetHwnd(), pos, LVIS_SELECTED) & LVIS_SELECTED;
  RECT row;
  ListView_GetItemRect(GetHwnd(), pos, &row, LVIR_BOUNDS);
  RECT whole = row, client;
  ::GetClientRect(GetHwnd(), &client);
  whole.right = std::max(whole.right, client.right);
  fill(dc, whole, selected ? theme::accent() : pos % 2 ? wxColour(0xea, 0xf4, 0xf3) : theme::field());
  HGDIOBJ old_font = SelectObject(dc, (HFONT)GetFont().GetHFONT());
  SetBkMode(dc, TRANSPARENT);
  int pad = FromDIP(8), x = row.left, count = GetColumnCount();
  for (int col = 0; col < count; ++col) {
    int width = ListView_GetColumnWidth(GetHwnd(), col);
    RECT cell = {x + pad, row.top, x + width - pad, row.bottom};
    x += width;
    if (cell.right <= client.left || cell.left >= client.right) continue;
    if (col == 0) {
      // color block, then the row's picture
      wxColour swatch;
      if (rowColour(pos, swatch)) {
        int size = FromDIP(14), y = (cell.top + cell.bottom - size) / 2;
        RECT box = {cell.left, y, cell.left + size, y + size};
        fill(dc, box, theme::text());
        InflateRect(&box, -1, -1);
        fill(dc, box, swatch);
        cell.left += size + pad;
      }
      if (hasImages()) {
        int image = OnGetItemImage(pos);
        if (image >= 0) {
          wxDCTemp image_dc(hdc);
          GetImageList(wxIMAGE_LIST_SMALL)->Draw(image, image_dc, cell.left, (cell.top + cell.bottom - IMAGE_HEIGHT) / 2, wxIMAGELIST_DRAW_NORMAL);
        }
        cell.left += IMAGE_WIDTH + pad;
      }
    }
    if (cell.right <= cell.left) continue;
    LVCOLUMNW c = {};
    c.mask = LVCF_FMT;
    ListView_GetColumn(GetHwnd(), col, &c);
    String text = OnGetItemText(pos, col);
    if (isManaColumn(col) && drawMana(dc, cell, text)) continue;
    wxListItemAttr* attr = OnGetItemAttr(pos);
    SetTextColor(dc, win_colour(selected ? theme::accent_text() : attr && attr->HasTextColour() ? attr->GetTextColour() : theme::text()));
    DrawTextW(dc, text.wc_str(), -1, &cell, text_flags(c.fmt));
  }
  SelectObject(dc, old_font);
}

// A mana cost as round symbols. Costs with anything but plain numbers and colors are left as text, and so are
// ones that don't fit, so nothing is ever hidden.
bool ItemList::drawMana(WXHDC hdc, const tagRECT& cell, const String& text) {
  static const map<wxChar, wxColour> colours = {
    {'W', wxColour(0xf8, 0xf3, 0xc9)}, {'U', wxColour(0x9e, 0xd4, 0xf2)}, {'B', wxColour(0xb9, 0xae, 0xaa)},
    {'R', wxColour(0xf4, 0xa1, 0x84)}, {'G', wxColour(0x94, 0xcd, 0xa4)}};
  vector<pair<String, wxColour>> parts;
  for (size_t i = 0; i < text.size(); ++i) {
    wxChar c = text[i];
    auto it = colours.find(c);
    if (it != colours.end()) {
      parts.push_back({String(c), it->second});
    } else if (c >= '0' && c <= '9') {
      if (i > 0 && text[i-1] >= '0' && text[i-1] <= '9') parts.back().first += c;
      else parts.push_back({String(c), wxColour(0xd2, 0xcc, 0xc8)});
    } else if (c == 'X' || c == 'C') {
      parts.push_back({String(c), wxColour(0xd2, 0xcc, 0xc8)});
    } else {
      return false;
    }
  }
  HDC dc = (HDC)hdc;
  int room = cell.right - cell.left + FromDIP(12); // symbols may use most of the padding
  int step = parts.empty() ? 0 : std::min(FromDIP(22), room / (int)parts.size()), size = step - 1;
  if (parts.empty() || size < FromDIP(15)) return false;
  int x = cell.right + FromDIP(6) - (int)parts.size() * step, y = (cell.top + cell.bottom - size) / 2;
  HGDIOBJ old_brush = SelectObject(dc, GetStockObject(DC_BRUSH)), old_pen = SelectObject(dc, GetStockObject(DC_PEN));
  SetDCPenColor(dc, win_colour(theme::text()));
  SetTextColor(dc, win_colour(theme::text()));
  for (auto& p : parts) {
    SetDCBrushColor(dc, win_colour(p.second));
    Ellipse(dc, x, y, x + size, y + size);
    RECT r = {x, y, x + size, y + size};
    DrawTextW(dc, p.first.wc_str(), -1, &r, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_NOPREFIX | DT_NOCLIP);
    x += step;
  }
  SelectObject(dc, old_brush);
  SelectObject(dc, old_pen);
  return true;
}
#endif

// ----------------------------------------------------------------------------- : ItemList : Selection

bool ItemList::canSelectPrevious() const {
  return selected_item_pos - 1 >= 0;
}
bool ItemList::canSelectNext() const {
  return selected_item_pos >= 0 && static_cast<size_t>(selected_item_pos + 1) < sorted_list.size();
}
bool ItemList::canSelectAll() const {
  return sorted_list.size() > 0 && !(GetWindowStyle() & wxLC_SINGLE_SEL);
}
void ItemList::selectPrevious() {
  assert(selected_item_pos >= 1);
  focusNone();
  selectItemPos(selected_item_pos - 1, true, true);
}
void ItemList::selectNext() {
  assert(selected_item_pos + 1 < (long)sorted_list.size());
  focusNone();
  selectItemPos(selected_item_pos + 1, true, true);
}
void ItemList::selectFirst() {
  if (sorted_list.empty()) return;
  selectItemPos(0, true);
}
void ItemList::doSelectAll() {
  long count = GetItemCount();
  for (long pos = 0; pos < count; ++pos) {
    Select(pos,true);
  }
}

bool ItemList::doCut() {
  // cut = copy + delete
  if (!canCut()) return false;
  if (!doCopy()) return false;
  doDelete();
  return true;
}

// ----------------------------------------------------------------------------- : ItemList : Selection (private)

void ItemList::selectItem(const VoidP& item, bool focus, bool event) {
  if (item != selected_item && focus) {
    focusNone();
  }
  selected_item = item;
  if (event) sendEvent();
  findSelectedItemPos();
  if (focus) focusSelectedItem();
}

void ItemList::selectItemPos(long pos, bool focus, bool force_focus) {
  VoidP item;
  if ((size_t)pos < sorted_list.size()) {
    item = getItem(pos);
  } else if (!sorted_list.empty()) {
    item = sorted_list.back();
  } else {
    // clear selection
  }
  if (item != selected_item) {
    selectItem(item, false, true);
  }
  //!selected_item_pos = pos;
  if (focus) focusSelectedItem(force_focus);
}

void ItemList::findSelectedItemPos() {
  // find the position of the selected item
  long count = GetItemCount();
  selected_item_pos = -1;
  for (long pos = 0 ; pos < count ; ++pos) {
    if (getItem(pos) == selected_item) {
      selected_item_pos = pos;
      break;
    }
  }
}
void ItemList::focusSelectedItem(bool force_focus) {
  if (GetItemCount() > 0) {
    if (selected_item_pos == -1 || (size_t)selected_item_pos > sorted_list.size()) {
      // deselect currently selected item, if any
      long sel = GetFirstSelected();
      Select(sel, false);
    } else if (selected_item_pos != GetFocusedItem() || force_focus) {
      Select(selected_item_pos);
      Focus (selected_item_pos);
    }
  }
}
void ItemList::focusNone() {
  long count = GetItemCount();
  for (long pos = 0 ; pos < count ; ++pos) {
    Select(pos, false);
  }
}
void ItemList::focusItem(const VoidP& item, bool focus) {
  long count = GetItemCount();
  for (long pos = 0 ; pos < count ; ++pos) {
    if (getItem(pos) == item) {
      Select(pos, focus);
      break;
    }
  }
}
long ItemList::focusCount() const {
  long count = GetItemCount();
  long focused = 0;
  for (long pos = 0 ; pos < count ; ++pos) {
    if (const_cast<ItemList*>(this)->IsSelected(pos)) focused++;
  }
  return focused;
}

// ----------------------------------------------------------------------------- : ItemList : Building the list

// Comparison object for comparing items
struct ItemList::ItemComparer {
  ItemComparer(ItemList& list) : list(list) {}
  ItemList&   list; // 'this' pointer
  // Compare two items using the current criterium and order
  bool operator () (const VoidP& a, const VoidP& b) {
    if (list.sort_ascending) {
      return list.compareItems(a.get(), b.get());
    } else {
      return list.compareItems(b.get(), a.get());
    }
  }
};

void ItemList::refreshList(bool refresh_current_only) {
  // Get all items
  vector<VoidP> old_sorted_list;
  swap(sorted_list, old_sorted_list);
  getItems(sorted_list);
  // Sort the list
  if (sort_by_column >= 0) {
    stable_sort(sorted_list.begin(), sorted_list.end(), ItemComparer(*this));
  }
  // Has the entire list changed?
  if (refresh_current_only && sorted_list == old_sorted_list) {
    if (selected_item_pos >= 0) RefreshItem(selected_item_pos);
    return;
  }
  // refresh
  // Note: Freeze/Thaw makes flicker worse
  long item_count = (long)sorted_list.size();
  SetItemCount(item_count);
  if (item_count == 0) {
    Refresh();
  } else {
    // (re)select current item
    findSelectedItemPos();
    focusNone();
    focusSelectedItem(true);
    // refresh items
  
    RefreshItems(0, item_count - 1);
  }
}

void ItemList::sortBy(long column, bool ascending) {
  // Change image in column header
  long count = GetColumnCount();
  for (long i = 0 ; i < count ; ++i) {
    if (i == column) {
      SetColumnImage(i, ascending ? 0 : 1); // arrow up/down
    } else if (i == sort_by_column) {
      SetColumnImage(i, -1);
    }
  }
  // sort list
  sort_by_column = column;
  sort_ascending = ascending;
  refreshList();
}

void ItemList::SetColumnImage(int col, int image) {
  #if defined(__WXMSW__) && defined(HDF_SORTUP)
    if ( wxApp::GetComCtl32Version() >= 470 ) {
      // use built in sort indicator
      HWND header = ListView_GetHeader(GetHwnd());
      HDITEM header_item = {0};
      header_item.mask = HDI_FORMAT;
      Header_GetItem(header, col, &header_item);
      header_item.fmt  &= ~(HDF_SORTUP | HDF_SORTDOWN);
      if (image == 0) header_item.fmt |= HDF_SORTUP;
      if (image == 1) header_item.fmt |= HDF_SORTDOWN;
      Header_SetItem(header, col, &header_item);
      return;
    }
  #endif
  // The wx version of this function is broken,
  // setting the wxLIST_MASK_IMAGE also sets the FORMAT flag, so we lose alignment info
  wxListItem item;
  item.SetMask(wxLIST_MASK_IMAGE | wxLIST_MASK_FORMAT);
  GetColumn(col, item);
  item.SetImage(image);
  SetColumn(col, item);
}

// ----------------------------------------------------------------------------- : ItemList : Window events

wxSize ItemList::DoGetBestClientSize() const {
  // wxWidgets decided to be 'smart', and calculate the best size of a list view based on the column header width.
  // But this also sets the minimum window size, so the window can't be made any smaller than that, even on small screens.
  // See issue #9
  // So, return some small size instead.
  return wxSize(10,10);
}

void ItemList::onColumnClick(wxListEvent& ev) {
  long new_sort_by_column = ev.GetColumn();
  if (sort_by_column == new_sort_by_column) {
    if (sort_ascending) {
      sort_ascending = false;    // 2nd click on same column -> sort descending
    } else if (mustSort()) {
      sort_ascending = true;    // 3rd click on same column -> sort ascending again
    } else {
      new_sort_by_column = -1;  // 3rd click on same column -> don't sort
    }
  } else {
    sort_ascending = true;
  }
  sortBy(new_sort_by_column, sort_ascending);
}

void ItemList::onItemFocus(wxListEvent& ev) {
  selectItemPos(ev.GetIndex(), false);
}

// ----------------------------------------------------------------------------- : ItemList : Event table

BEGIN_EVENT_TABLE(ItemList, wxListView)
  EVT_LIST_COL_CLICK    (wxID_ANY,  ItemList::onColumnClick)
  EVT_LIST_ITEM_FOCUSED  (wxID_ANY,  ItemList::onItemFocus)
END_EVENT_TABLE  ()
