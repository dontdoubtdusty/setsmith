//+----------------------------------------------------------------------------+
//| Description:  Magic Set Editor - Program to make Magic (tm) cards          |
//| Copyright:    (C) Twan van Laarhoven and the other MSE developers          |
//| License:      GNU General Public License 2 or later (see file COPYING)     |
//+----------------------------------------------------------------------------+

// ----------------------------------------------------------------------------- : Includes

#include <util/prec.hpp>
#include <data/settings.hpp>
#include <data/game.hpp>
#include <data/stylesheet.hpp>
#include <data/field.hpp>
#include <data/export_template.hpp>
#include <data/word_list.hpp>
#include <util/reflect.hpp>
#include <util/platform.hpp>
#include <util/error.hpp>
#include <util/file_utils.hpp>
#include <util/io/reader.hpp>
#include <util/io/writer.hpp>
#include <util/delayed_index_maps.hpp>
#include <wx/filename.h>
#include <wx/wfstream.h>
#include <wx/mstream.h>
#include <wx/file.h>
#include <wx/log.h>
#include <wx/stdpaths.h>

// ----------------------------------------------------------------------------- : Extra types




IMPLEMENT_REFLECTION_ENUM(FilenameConflicts) {
  VALUE_N("keep old",      CONFLICT_KEEP_OLD);
  VALUE_N("overwrite",    CONFLICT_OVERWRITE);
  VALUE_N("number",      CONFLICT_NUMBER);
  VALUE_N("number overwrite",  CONFLICT_NUMBER_OVERWRITE);
}

const int COLUMN_NOT_INITIALIZED = -100000;

ColumnSettings::ColumnSettings()
  : width(100), position(COLUMN_NOT_INITIALIZED), visible(false)
{}

// dummy for ColumnSettings reflection
ScriptValueP to_script(const ColumnSettings&) { return script_nil; }

IMPLEMENT_REFLECTION_NO_SCRIPT(ColumnSettings) {
  REFLECT(width);
  REFLECT(position);
  REFLECT(visible);
}

GameSettings::GameSettings()
  : sort_cards_ascending(true)
  , images_export_filename(_("{card.name}.png"))
  , images_export_conflicts(CONFLICT_NUMBER_OVERWRITE)
  , use_auto_replace(true)
  , pack_seed_random(true)
  , pack_seed(123456)
  , initialized(false)
{}

void GameSettings::initDefaults(const Game& game) {
  // Defer initialization until the game is fully loaded.
  // This prevents data that needs to be initialized from
  // being accessed from the new set window, but removes
  // the need to load the entire file, which takes too long.
  if (initialized || !game.isFullyLoaded()) return;
  initialized = true;
  // init auto_replaces, copy from game file
  FOR_EACH_CONST(ar, game.auto_replaces) {
    // do we have this one?
    bool already_have = false;
    FOR_EACH(ar2, auto_replaces) {
      if (ar->match == ar2->match) {
        ar2->custom = false;
        already_have = true;
        break;
      }
    }
    if (!already_have) {
      // TODO: when we start saving games, clone here
      ar->custom = false;
      auto_replaces.push_back(ar);
    }
  }
}

IMPLEMENT_REFLECTION_NO_SCRIPT(GameSettings) {
  REFLECT(default_stylesheet);
  REFLECT(default_export);
  REFLECT(cardlist_columns);
  REFLECT(sort_cards_by);
  REFLECT(sort_cards_ascending);
  REFLECT(images_export_filename);
  REFLECT(images_export_conflicts);
  REFLECT(use_auto_replace);
  REFLECT(auto_replaces);
  REFLECT(pack_amounts);
  REFLECT(pack_seed_random);
  REFLECT(pack_seed);
}


StyleSheetSettings::StyleSheetSettings()
  : card_zoom              (1.0,  true)
  , export_zoom            (1.0,  true)
  , card_angle             (0,    true)
  , card_anti_alias        (true, true)
  , card_borders           (true, true)
  , card_draw_editing      (true, true)
  , card_normal_export     (true, true)
  , card_spellcheck_enabled(true, true)
{}

void StyleSheetSettings::useDefault(const StyleSheetSettings& ss) {
  if (card_zoom              .isDefault()) card_zoom              .assignDefault(ss.card_zoom);
  if (export_zoom            .isDefault()) export_zoom            .assignDefault(ss.export_zoom);
  if (card_angle             .isDefault()) card_angle             .assignDefault(ss.card_angle);
  if (card_anti_alias        .isDefault()) card_anti_alias        .assignDefault(ss.card_anti_alias);
  if (card_borders           .isDefault()) card_borders           .assignDefault(ss.card_borders);
  if (card_draw_editing      .isDefault()) card_draw_editing      .assignDefault(ss.card_draw_editing);
  if (card_normal_export     .isDefault()) card_normal_export     .assignDefault(ss.card_normal_export);
  if (card_spellcheck_enabled.isDefault()) card_spellcheck_enabled.assignDefault(ss.card_spellcheck_enabled);
}

IMPLEMENT_REFLECTION_NO_SCRIPT(StyleSheetSettings) {
  REFLECT(card_zoom);
  REFLECT(export_zoom);
  REFLECT(card_angle);
  REFLECT(card_anti_alias);
  REFLECT(card_borders);
  REFLECT(card_draw_editing);
  REFLECT(card_normal_export);
  REFLECT(card_spellcheck_enabled);
}

// ----------------------------------------------------------------------------- : Printing

IMPLEMENT_REFLECTION_ENUM(PageLayoutType) {
  VALUE_N("no space",    LAYOUT_NO_SPACE);
  VALUE_N("equal space", LAYOUT_EQUAL_SPACE);
}

// ----------------------------------------------------------------------------- : Settings

Settings settings;

Settings::Settings()
  : locale               (_("en"))
  , set_window_maximized (false)
  , set_window_fullscreen(true)
  , set_window_width     (790)
  , set_window_height    (300)
  , card_notes_height    (40)
  , open_sets_in_new_window(true)
  , symbol_grid_size     (30)
  , symbol_grid          (true)
  , symbol_grid_snap     (false)
  , print_layout         (LAYOUT_NO_SPACE)
  , internal_scale       (1.0)
  , internal_image_extension(true)
{}

void Settings::addRecentFile(const String& filename) {
  if (!remember_recent_sets) return;
  // get absolute path
  wxFileName fn(filename);
  fn.Normalize();
  String filenameAbs = fn.GetFullPath();
  // remove duplicates
  recent_sets.erase(
    remove(recent_sets.begin(), recent_sets.end(), filenameAbs),
    recent_sets.end()
  );
  // add to front of list
  recent_sets.insert(recent_sets.begin(), filenameAbs);
  // enforce size limit
  if (recent_sets.size() > max_recent_sets) recent_sets.resize(max_recent_sets);
}

GameSettings& Settings::gameSettingsFor(const Game& game) {
  GameSettingsP& gs = game_settings[game.name()];
  if (!gs) gs = make_intrusive<GameSettings>();
  gs->initDefaults(game);
  return *gs;
}
ColumnSettings& Settings::columnSettingsFor(const Game& game, const Field& field) {
  // Get game info
  GameSettings& gs = gameSettingsFor(game);
  // Get column info
  ColumnSettings& cs = gs.cardlist_columns[field.name];
  if (cs.position == COLUMN_NOT_INITIALIZED) {
    // column info not set, initialize based on the game
    cs.visible  = field.card_list_visible;
    cs.position = field.card_list_column;
    cs.width    = field.card_list_width;
  }
  return cs;
}
StyleSheetSettings& Settings::stylesheetSettingsFor(const StyleSheet& stylesheet) {
  // Use the canonical form here since the stylesheet name will be used as a stored key.
  // This does introduce the possibility of collision if two stylesheets return the same value canonically, but I think that's just a necessary risk.
  StyleSheetSettingsP& ss = stylesheet_settings[canonical_name_form(stylesheet.name())];
  if (!ss) ss = make_intrusive<StyleSheetSettings>();
  ss->useDefault(default_stylesheet_settings); // update default settings
  return *ss;
}

IndexMap<FieldP,ValueP>& Settings::exportOptionsFor(const ExportTemplate& export_template) {
  return export_options.get(export_template.name(), export_template.option_fields);
}

/// Retrieve the directory to use for settings and other data files
String user_settings_dir() {
  // Setsmith: test runs point this somewhere else, so they never touch the real settings
  String dir;
  if (!wxGetEnv(_("SETSMITH_USER_DIR"), &dir) || dir.empty()) dir = wxStandardPaths::Get().GetUserDataDir();
  if (!wxDirExists(dir)) wxMkdir(dir);
  return dir + _("/");
}

String Settings::settingsFile() {
  return user_settings_dir() + _("setsmith.config"); // Setsmith: own file, not mse.config
}

IMPLEMENT_REFLECTION_NO_SCRIPT(Settings) {
  REFLECT(locale);
  REFLECT(recent_sets);
  REFLECT(default_set_dir);
  REFLECT(watched_folders);
  REFLECT(default_image_dir);
  REFLECT(default_symbol_dir);
  REFLECT(default_export_dir);
  REFLECT(set_window_maximized);
  REFLECT(set_window_fullscreen);
  REFLECT(set_window_width);
  REFLECT(set_window_height);
  REFLECT(card_notes_height);
  REFLECT(open_sets_in_new_window);
  REFLECT(symbol_grid_size);
  REFLECT(symbol_grid);
  REFLECT(symbol_grid_snap);
  REFLECT(default_game);
  REFLECT(print_layout);
  REFLECT(internal_scale);
  REFLECT(internal_image_extension);
  REFLECT(game_settings);
  REFLECT(stylesheet_settings);
  REFLECT(default_stylesheet_settings);
  REFLECT(export_options);
}

void Settings::clear() {
  recent_sets.clear();
  game_settings.clear();
  stylesheet_settings.clear();
  default_stylesheet_settings = StyleSheetSettings();
  export_options.clear();
}

// Setsmith: how long to wait for another program (often a second Setsmith) to let go of the settings file
const int SETTINGS_FILE_TRIES = 100;
const int SETTINGS_FILE_WAIT  = 20; // milliseconds between tries

void Settings::read() {
  // clear current settings, otherwise we duplicate vector elements
  clear();
  // (re)load settings
  String filename = settingsFile();
  could_not_read = false;
  if (wxFileExists(filename)) {
    // settings file not existing is not an error
    wxFile opened;
    {
      wxLogNull no_log;
      for (int i = 0; !opened.Open(filename) && i < SETTINGS_FILE_TRIES; ++i) wxMilliSleep(SETTINGS_FILE_WAIT);
    }
    if (!opened.IsOpened()) {
      // Setsmith: go on with default settings, but never save those over the file
      could_not_read = true;
      queue_message(MESSAGE_WARNING, _("The settings file could not be read, so this run uses the default settings and does not save them:\n") + filename);
      return;
    }
    wxFileInputStream file(opened);
    Reader reader(file, nullptr, filename);
    reader.handle_greedy(*this);
  }
}

// Setsmith: put a finished file in the place of another in one step, so nobody ever sees half a file.
// wxRenameFile will not do: on Windows it copies when the target exists.
static bool replace_file(const String& from, const String& to) {
  #ifdef __WXMSW__
    return MoveFileEx(from.wc_str(), to.wc_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
  #else
    return wxRename(from, to) == 0;
  #endif
}

// Setsmith: writes a temporary file and swaps it in when it is complete. If anything fails, the old file stays.
void Settings::write() {
  if (could_not_read) return;
  wxMemoryOutputStream data;
  {
    Writer writer(data, app_version);
    writer.handle(*this);
  }
  wxLogNull no_log;
  String filename = settingsFile();
  String temp     = filename + String::Format(_(".%lu.tmp"), wxGetProcessId()); // each Setsmith has its own
  size_t size = data.GetLength();
  wxFile file;
  bool ok = file.Create(temp, true)
         && file.Write(data.GetOutputStreamBuffer()->GetBufferStart(), size) == size
         && file.Flush();
  ok = file.Close() && ok;
  if (ok) {
    // the swap fails while another program has the file open
    ok = replace_file(temp, filename);
    for (int i = 0; !ok && i < SETTINGS_FILE_TRIES; ++i) {
      wxMilliSleep(SETTINGS_FILE_WAIT);
      ok = replace_file(temp, filename);
    }
  }
  if (!ok) {
    remove_file(temp);
    queue_message(MESSAGE_WARNING, _("The settings could not be saved, the old settings file was kept:\n") + filename);
  }
}
