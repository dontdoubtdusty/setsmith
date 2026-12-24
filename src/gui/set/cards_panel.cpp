//+----------------------------------------------------------------------------+
//| Description:  Magic Set Editor - Program to make Magic (tm) cards          |
//| Copyright:    (C) Twan van Laarhoven and the other MSE developers          |
//| License:      GNU General Public License 2 or later (see file COPYING)     |
//+----------------------------------------------------------------------------+

// ----------------------------------------------------------------------------- : Includes

#include <util/prec.hpp>
#include <gui/set/cards_panel.hpp>
#include <gui/control/image_card_list.hpp>
#include <gui/control/card_editor.hpp>
#include <gui/control/text_ctrl.hpp>
#include <gui/control/filter_ctrl.hpp>
#include <gui/control/window_box.hpp>
#include <gui/util.hpp>
#include <data/set.hpp>
#include <data/game.hpp>
#include <data/card.hpp>
#include <data/add_cards_script.hpp>
#include <data/action/set.hpp>
#include <data/settings.hpp>
#include <util/find_replace.hpp>
#include <util/tagged_string.hpp>
#include <util/window_id.hpp>
#include <wx/splitter.h>
#include <wx/dcbuffer.h>
#include <gui/theme.hpp>

// ----------------------------------------------------------------------------- : CardsPanel

// Setsmith: the splitter's bar is invisible, it is just the gap between two windows on the desktop
class DesktopSplitter : public wxSplitterWindow {
public:
  DesktopSplitter(wxWindow* parent) : wxSplitterWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL | wxSP_NOBORDER) {}
protected:
  void DrawSash(wxDC& dc) override {
    wxSize cs = GetClientSize();
    theme::draw_desktop(dc, wxRect(0, GetSashPosition(), cs.x, GetSashSize()));
  }
};

CardsPanel::CardsPanel(Window* parent, int id)
  : SetWindowPanel(parent, id)
{
  // init controls
  card_box    = new WindowBox(this, String(), false, true);
  editor      = new CardEditor(card_box, ID_EDITOR, wxNO_BORDER);
  card_box->setChild(editor);
  splitter    = new DesktopSplitter(this);
  list_box    = new WindowBox(splitter, String());
  card_list   = new FilteredImageCardList(list_box, ID_CARD_LIST, wxNO_BORDER);
  list_box->setChild(card_list);
  notes_box   = new WindowBox(splitter, _("Card notes"), true, false, ID_COLLAPSE_NOTES);
  notes       = new TextCtrl(notes_box, ID_NOTES, true, wxNO_BORDER);
  notes_box->setChild(notes);
  filter    = nullptr;
  editor->next_in_tab_order = card_list;
  // init splitter; a collapsed notes window still shows its title bar
  splitter->SetMinimumPaneSize(notes_box->frameSize().y);
  splitter->SetSashGravity(1.0);
  splitter->SplitHorizontally(list_box, notes_box, -FromDIP(180));
  SetBackgroundStyle(wxBG_STYLE_PAINT);
  Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    theme::draw_desktop(dc, wxRect(wxPoint(0, 0), GetClientSize()));
  });
  // Layout() places the windows; the sizer only holds the smallest useful size
  wxSizer* s = new wxBoxSizer(wxVERTICAL);
  s->Add(FromDIP(760), FromDIP(420));
  SetSizer(s);
  
  // init menus
  menuCard = new wxMenu();
    add_menu_item_tr(menuCard, ID_CARD_PREV, nullptr, "previous card");
    add_menu_item_tr(menuCard, ID_CARD_NEXT, nullptr, "next card");
    add_menu_item_tr(menuCard, ID_CARD_SEARCH, nullptr, "search cards");
    menuCard->AppendSeparator();
    add_menu_item_tr(menuCard, ID_CARD_ADD, "card_add", "add_card");
    insertManyCardsMenu = add_menu_item_tr(menuCard, ID_CARD_ADD_MULT, "card_add_multiple", "add cards");
    // NOTE: space after "Del" prevents wx from making del an accellerator
    // otherwise we delete a card when delete is pressed inside the editor
    // Adding a space never hurts, please keep it just to be safe.
    add_menu_item(menuCard, ID_CARD_REMOVE, "card_del", _MENU_("remove card")+_(" "), _HELP_("remove card"));
    menuCard->AppendSeparator();
    auto menuRotate = new wxMenu();
      add_menu_item_tr(menuRotate, ID_CARD_ROTATE_0, "card_rotate_0", "rotate_0", wxITEM_CHECK);
      add_menu_item_tr(menuRotate, ID_CARD_ROTATE_270, "card_rotate_270", "rotate_270", wxITEM_CHECK);
      add_menu_item_tr(menuRotate, ID_CARD_ROTATE_180, "card_rotate_180", "rotate_180", wxITEM_CHECK);
      add_menu_item_tr(menuRotate, ID_CARD_ROTATE_90, "card_rotate_90", "rotate_90", wxITEM_CHECK);
    add_menu_item_tr(menuCard, wxID_ANY, "card_rotate", "orientation", wxITEM_NORMAL, menuRotate);
    menuCard->AppendSeparator();
    // This probably belongs in the window menu, but there we can't remove the separator once it is added
    add_menu_item_tr(menuCard, ID_SELECT_COLUMNS, nullptr, "card_list_columns");
  
  menuFormat = new wxMenu();
    add_menu_item_tr(menuFormat, ID_FORMAT_BOLD, "bold", "bold", wxITEM_CHECK);
    add_menu_item_tr(menuFormat, ID_FORMAT_ITALIC, "italic", "italic", wxITEM_CHECK);
    add_menu_item_tr(menuFormat, ID_FORMAT_UNDERLINE, "underline", "underline", wxITEM_CHECK);
    add_menu_item_tr(menuFormat, ID_FORMAT_SYMBOL, "symbol", "symbols", wxITEM_CHECK);
    add_menu_item_tr(menuFormat, ID_FORMAT_REMINDER, "reminder", "reminder_text", wxITEM_CHECK);
    menuFormat->AppendSeparator();
    insertSymbolMenu = new wxMenuItem(menuFormat, ID_INSERT_SYMBOL, _MENU_("insert symbol"));
    menuFormat->Append(insertSymbolMenu);
  
  toolAddCard = nullptr;
}

// Setsmith: the card as large as the window allows, the list and the notes beside it
bool CardsPanel::Layout() {
  wxSize cs = GetClientSize();
  int pad = FromDIP(14), shadow = FromDIP(8);
  if (cs.x < 4 * pad || cs.y < 4 * pad) return false;
  int height = cs.y - 2 * pad + shadow;
  wxSize frame = card_box->frameSize();
  editor->setFit(wxSize(cs.x * 45 / 100 - frame.x, height - frame.y));
  wxSize card = editor->GetBestSize();
  int width = card.x + frame.x;
  card_box->SetSize(pad, pad, width, min(height, card.y + frame.y));
  card_box->Layout();
  int left = pad + width + pad - shadow;
  splitter->SetSize(left, pad, cs.x - left - pad + shadow, height);
  return true;
}

void CardsPanel::updateTitles() {
  if (!set) return;
  CardP card = card_list->getCard();
  card_box->setTitle(card ? card->identification() : String());
  list_box->setTitle(String::Format(_("Cards (%d)"), (int)set->cards.size()));
}

void CardsPanel::onAction(const Action&, bool undone) {
  updateTitles();
}

/*void removeInsertSymbolMenu() {
    menuFormat->Append(ID_INSERT_SYMBOL,  _(""),         _MENU_("insert symbol"));
}*/// TODO
CardsPanel::~CardsPanel() {
//  settings.card_notes_height = splitter->GetSashPosition();
  // we don't own the submenu
  wxMenu* menu = insertSymbolMenu->GetSubMenu();
  if (menu && menu->GetParent() == menuFormat) {
    menu->SetParent(nullptr);
  }
  insertSymbolMenu->SetSubMenu(nullptr); 
  // delete menus
  delete menuCard;
  delete menuFormat;
}

void CardsPanel::onChangeSet() {
  editor->setSet(set);
  notes->setSet(set);
  card_list->setSet(set);
  
  // change insertManyCardsMenu
  delete insertManyCardsMenu->GetSubMenu();
  insertManyCardsMenu->SetSubMenu(makeAddCardsSubmenu(false));
  // re-add the menu
  menuCard->Remove(ID_CARD_ADD_MULT);
  ((wxMenu*)menuCard)->Insert(4,insertManyCardsMenu); // HACK: the position is hardcoded
  // also for the toolbar dropdown menu
  if (toolAddCard) {
    // Originally this was using the menu directly, but there are compatibility issues apparently.
    // At this point it might be possible to just store a reference to the toolbar directly instead.
    toolAddCard->GetToolBar()->SetDropdownMenu(ID_CARD_ADD, makeAddCardsSubmenu(true));
  }
}

wxMenu* CardsPanel::makeAddCardsSubmenu(bool add_single_card_option) {
  wxMenu* cards_scripts_menu = nullptr;
  // default item?
  if (add_single_card_option) {
    cards_scripts_menu = new wxMenu();
    add_menu_item_tr(cards_scripts_menu, ID_CARD_ADD, "card_add", "add_card");
    cards_scripts_menu->AppendSeparator();
  }
  // create menu for add_cards_scripts
  if (set && set->game && !set->game->add_cards_scripts.empty()) {
    int id = ID_ADD_CARDS_MENU_MIN;
    if (!cards_scripts_menu) cards_scripts_menu = new wxMenu();
    FOR_EACH(cs, set->game->add_cards_scripts) {
      cards_scripts_menu->Append(id++, cs->name, cs->description);
    }
  }
  return cards_scripts_menu;
}

// ----------------------------------------------------------------------------- : UI

void CardsPanel::initUI(wxToolBar* tb, wxMenuBar* mb) {
  // Toolbar
  add_tool_tr(tb, ID_FORMAT_BOLD, "bold", "bold", false, wxITEM_CHECK);
  add_tool_tr(tb, ID_FORMAT_ITALIC, "italic", "italic", false, wxITEM_CHECK);
  add_tool_tr(tb, ID_FORMAT_UNDERLINE, "underline", "underline", false, wxITEM_CHECK);
  add_tool_tr(tb, ID_FORMAT_SYMBOL, "symbol", "symbols", false, wxITEM_CHECK);
  add_tool_tr(tb, ID_FORMAT_REMINDER, "reminder", "reminder_text", false, wxITEM_CHECK);
  tb->AddSeparator();
  toolAddCard = add_tool_tr(tb, ID_CARD_ADD, "card_add", "add_card", false, wxITEM_DROPDOWN);
  tb->SetDropdownMenu(ID_CARD_ADD, makeAddCardsSubmenu(true));
  add_tool_tr(tb, ID_CARD_REMOVE, "card_del", "remove_card");
  tb->AddSeparator();
  add_tool_tr(tb, ID_CARD_ROTATE, "card_rotate", "rotate_card", false, wxITEM_DROPDOWN);
  auto menuRotate = new wxMenu();
    add_menu_item_tr(menuRotate, ID_CARD_ROTATE_0, "card_rotate_0", "rotate_0", wxITEM_CHECK);
    add_menu_item_tr(menuRotate, ID_CARD_ROTATE_270, "card_rotate_270", "rotate_270", wxITEM_CHECK);
    add_menu_item_tr(menuRotate, ID_CARD_ROTATE_180, "card_rotate_180", "rotate_180", wxITEM_CHECK);
    add_menu_item_tr(menuRotate, ID_CARD_ROTATE_90, "card_rotate_90", "rotate_90", wxITEM_CHECK);
  tb->SetDropdownMenu(ID_CARD_ROTATE, menuRotate);
  // Filter/search textbox
  tb->AddSeparator();
  assert(!filter);
  filter = new FilterCtrl(tb, ID_CARD_FILTER, _LABEL_("search cards"), _HELP_("search_cards_control"));
  filter->setFilter(filter_value);
  tb->AddControl(filter);
  tb->Realize();
  // Menus
  mb->Insert(2, menuCard,   _MENU_("cards"));
  mb->Insert(3, menuFormat, _MENU_("format"));
}

void CardsPanel::destroyUI(wxToolBar* tb, wxMenuBar* mb) {
  // Toolbar
  tb->DeleteTool(ID_FORMAT_BOLD);
  tb->DeleteTool(ID_FORMAT_ITALIC);
  tb->DeleteTool(ID_FORMAT_UNDERLINE);
  tb->DeleteTool(ID_FORMAT_SYMBOL);
  tb->DeleteTool(ID_FORMAT_REMINDER);
  tb->DeleteTool(ID_CARD_ADD);
  tb->DeleteTool(ID_CARD_REMOVE);
  tb->DeleteTool(ID_CARD_ROTATE);
  // remember the value in the filter control, because the card list remains filtered
  // the control is destroyed by DeleteTool
  filter_value = filter->getFilterString();
  tb->DeleteTool(filter->GetId());
  filter = nullptr;
  // HACK: hardcoded size of rest of toolbar
  tb->DeleteToolByPos(12); // delete separator
  tb->DeleteToolByPos(12); // delete separator
  tb->DeleteToolByPos(12); // delete separator
  // Menus
  mb->Remove(3);
  mb->Remove(2);
  toolAddCard = nullptr;
}

void CardsPanel::onUpdateUI(wxUpdateUIEvent& ev) {
  switch (ev.GetId()) {
    case ID_CARD_PREV:       ev.Enable(card_list->canSelectPrevious());  break;
    case ID_CARD_NEXT:       ev.Enable(card_list->canSelectNext());    break;
    case ID_CARD_ROTATE_0: case ID_CARD_ROTATE_90: case ID_CARD_ROTATE_180: case ID_CARD_ROTATE_270: {
      StyleSheetSettings& ss = settings.stylesheetSettingsFor(set->stylesheetFor(card_list->getCard()));
      int a = ev.GetId() == ID_CARD_ROTATE_0   ? 0
            : ev.GetId() == ID_CARD_ROTATE_90  ? 90
            : ev.GetId() == ID_CARD_ROTATE_180 ? 180
            :                                    270;
      ev.Check(ss.card_angle() == a);
      break;
    }
    case ID_CARD_ADD_MULT: {
      ev.Enable(insertManyCardsMenu->GetSubMenu() != nullptr);
      break;
    }
    case ID_CARD_REMOVE:     ev.Enable(card_list->canDelete());      break;
    case ID_FORMAT_BOLD: case ID_FORMAT_ITALIC: case ID_FORMAT_UNDERLINE: case ID_FORMAT_SYMBOL: case ID_FORMAT_REMINDER: {
      if (focused_control(this) == ID_EDITOR) {
        ev.Enable(editor->canFormat(ev.GetId()));
        ev.Check (editor->hasFormat(ev.GetId()));
      } else {
        ev.Enable(false);
        ev.Check(false);
      }
      break;
    }
#if 0 //ifdef __WXGTK__ //crashes on GTK
    case ID_INSERT_SYMBOL: ev.Enable(false); break;
#else
    case ID_INSERT_SYMBOL: {
      wxMenu* menu = editor->getMenu(ID_INSERT_SYMBOL);
      ev.Enable(menu);
      break;
    }
#endif
  }
}

void CardsPanel::onMenuOpen(wxMenuEvent& ev) {
  if (ev.GetMenu() != menuFormat) return;
  wxMenu* menu = editor->getMenu(ID_INSERT_SYMBOL);
  if (insertSymbolMenu->GetSubMenu() != menu || (menu && menu->GetParent() != menuFormat)) {
    // re-add the menu
    menuFormat->Remove(ID_INSERT_SYMBOL);
    insertSymbolMenu->SetSubMenu(menu);
    menuFormat->Append(insertSymbolMenu);
  }
}

void CardsPanel::onCommand(int id) {
  switch (id) {
    case ID_CARD_PREV:
      // Note: Forwarded events may cause this to occur even at the top.
      if (card_list->canSelectPrevious()) card_list->selectPrevious();
      break;
    case ID_CARD_NEXT:
      // Note: Forwarded events may cause this to occur even at the bottom.
      if (card_list->canSelectNext()) card_list->selectNext();
      break;
    case ID_CARD_SEARCH:
      filter->focusAndSelect();
      break;
    case ID_CARD_ADD:
      set->actions.addAction(make_unique<AddCardAction>(*set));
      break;
    case ID_CARD_REMOVE:
      card_list->doDelete();
      break;
    case ID_CARD_ROTATE:
    case ID_CARD_ROTATE_0: case ID_CARD_ROTATE_90: case ID_CARD_ROTATE_180: case ID_CARD_ROTATE_270: {
      StyleSheetSettings& ss = settings.stylesheetSettingsFor(set->stylesheetFor(card_list->getCard()));
      ss.card_angle.assign(
          id == ID_CARD_ROTATE     ? fmod((360 - 90 + ss.card_angle()), 360)
        : id == ID_CARD_ROTATE_0   ? 0
        : id == ID_CARD_ROTATE_90  ? 90
        : id == ID_CARD_ROTATE_180 ? 180
        :                            270
      );
      set->actions.tellListeners(DisplayChangeAction(),true);
      break;
    }
    case ID_SELECT_COLUMNS: {
      card_list->selectColumns();
    }
    case ID_FORMAT_BOLD: case ID_FORMAT_ITALIC: case ID_FORMAT_UNDERLINE: case ID_FORMAT_SYMBOL: case ID_FORMAT_REMINDER: {
      if (focused_control(this) == ID_EDITOR) {
        editor->doFormat(id);
      }
      break;
    }
    case ID_COLLAPSE_NOTES: {
      bool collapse = notes->GetSize().y > FromDIP(20);
      if (collapse) {
        splitter->SetSashPosition(-splitter->GetMinimumPaneSize());
        card_list->SetFocus();
      } else {
        splitter->SetSashPosition(-FromDIP(180));
        notes->SetFocus();
      }
      break;
    }
    case ID_CARD_FILTER: {
      // card filter has changed, update the card list
      card_list->setFilter(filter->getFilter<Card>());
      break;
    }
    default: {
      if (id >= ID_INSERT_SYMBOL_MENU_MIN && id <= ID_INSERT_SYMBOL_MENU_MAX) {
        // pass on to editor
        editor->onCommand(id);
      } else if (id >= ID_ADD_CARDS_MENU_MIN && id <= ID_ADD_CARDS_MENU_MAX) {
        // add multiple cards
        AddCardsScriptP script = set->game->add_cards_scripts.at(id - ID_ADD_CARDS_MENU_MIN);
        script->perform(*set);
      }
    }
  }
}

// ----------------------------------------------------------------------------- : Actions

bool CardsPanel::wantsToHandle(const Action&, bool undone) const {
  return false;
}

// ----------------------------------------------------------------------------- : Clipboard

// determine what control to use for clipboard actions
#define CUT_COPY_PASTE(op,return) \
  int id = focused_control(this); \
  if      (id == ID_EDITOR)    { return editor->op();    } \
  else if (id == ID_CARD_LIST) { return card_list->op(); } \
  else if (id == ID_NOTES)     { return notes->op();     } \
  else                         { return false;           }

bool CardsPanel::canCut()   const { CUT_COPY_PASTE(canCut,   return) }
bool CardsPanel::canCopy()  const { CUT_COPY_PASTE(canCopy,  return) }
void CardsPanel::doCut()          { CUT_COPY_PASTE(doCut,    return (void)) }
void CardsPanel::doCopy()         { CUT_COPY_PASTE(doCopy,   return (void)) }

// always alow pasting cards, even if something else is selected
bool CardsPanel::canPaste() const {
  if (card_list->canPaste()) return true;
  int id = focused_control(this);
  if      (id == ID_EDITOR) return editor->canPaste();
  else if (id == ID_NOTES)  return notes->canPaste();
  else                      return false;
}
void CardsPanel::doPaste() {
  if (card_list->canPaste()) {
    card_list->doPaste();
  } else {
    int id = focused_control(this);
    if      (id == ID_EDITOR) editor->doPaste();
    else if (id == ID_NOTES)  notes->doPaste();
  }
}

// ----------------------------------------------------------------------------- : Text selection

bool CardsPanel::canSelectAll() const {
  CUT_COPY_PASTE(canSelectAll, return)
}

void CardsPanel::doSelectAll() {
  CUT_COPY_PASTE(doSelectAll, return (void))
}

// ----------------------------------------------------------------------------- : Searching

class CardsPanel::SearchFindInfo : public FindInfo {
public:
  SearchFindInfo(CardsPanel& panel, wxFindReplaceData& what) : FindInfo(what), panel(panel) {}
  bool handle(const CardP& card, const TextValueP& value, size_t pos, bool was_selection) override {
    // Select the card
    panel.card_list->setCard(card);
    return true;
  }
private:
  CardsPanel& panel;
};

class CardsPanel::ReplaceFindInfo : public FindInfo {
public:
  ReplaceFindInfo(CardsPanel& panel, wxFindReplaceData& what) : FindInfo(what), panel(panel) {}
  bool handle(const CardP& card, const TextValueP& value, size_t pos, bool was_selection) override {
    // Select the card
    panel.card_list->setCard(card);
    // Replace
    if (was_selection) {
      panel.editor->insert(escape(what.GetReplaceString()), _("Replace"));
      return false;
    } else {
      return true;
    }
  }
  bool searchSelection() const override { return true; }
private:
  CardsPanel& panel;
};

bool CardsPanel::doFind(wxFindReplaceData& what) {
  SearchFindInfo find(*this, what);
  return search(find, false);
}
bool CardsPanel::doReplace(wxFindReplaceData& what) {
  ReplaceFindInfo find(*this, what);
  return search(find, false);
}
bool CardsPanel::doReplaceAll(wxFindReplaceData& what) {
  return false; // TODO
}

bool CardsPanel::search(FindInfo& find, bool from_start) {
  bool include = from_start;
  CardP current = card_list->getCard();
  for (size_t i = 0 ; i < set->cards.size() ; ++i) {
    CardP card = card_list->getCard( (long) (find.forward() ? i : set->cards.size() - i - 1) );
    if (card == current) include = true;
    if (include) {
      editor->setCard(card);
      if (editor->search(find, from_start || card != current)) {
        return true; // done
      }
    }
  }
  editor->setCard(current);
  return false;
}

// ----------------------------------------------------------------------------- : Selection

CardP CardsPanel::selectedCard() const {
  return card_list->getCard();
}
void CardsPanel::selectCard(const CardP& card) {
  if (!set) return; // we want onChangeSet first
  card_list->setCard(card);
  editor->setCard(card);
  notes->setValue(card ? &card->notes : nullptr);
  updateTitles();
  Layout();
}

void CardsPanel::selectFirstCard() {
  if (!set) return; // we want onChangeSet first
  card_list->selectFirst();
}

void CardsPanel::getCardLists(vector<CardListBase*>& out) {
  out.push_back(card_list);
}
