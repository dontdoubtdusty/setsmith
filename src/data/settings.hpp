//+----------------------------------------------------------------------------+
//| Description:  Magic Set Editor - Program to make Magic (tm) cards          |
//| Copyright:    (C) Twan van Laarhoven and the other MSE developers          |
//| License:      GNU General Public License 2 or later (see file COPYING)     |
//+----------------------------------------------------------------------------+

#pragma once

// ----------------------------------------------------------------------------- : Includes

#include <util/prec.hpp>
#include <util/reflect.hpp>
#include <util/defaultable.hpp>
#include <util/angle.hpp>

class Game;
class StyleSheet;
class ExportTemplate;
class Field;

DECLARE_POINTER_TYPE(GameSettings);
DECLARE_POINTER_TYPE(StyleSheetSettings);
DECLARE_POINTER_TYPE(Field);
DECLARE_POINTER_TYPE(Value);
DECLARE_POINTER_TYPE(AutoReplace);


// ----------------------------------------------------------------------------- : Extra data structures


/// How to handle filename conflicts
enum FilenameConflicts
{  CONFLICT_KEEP_OLD      // always keep old file
,  CONFLICT_OVERWRITE      // always overwrite
,  CONFLICT_NUMBER        // always add numbers ("file.1.something")
,  CONFLICT_NUMBER_OVERWRITE  // only add numbers for conflicts inside a set, overwrite old stuff
};

/// Settings of a single column in the card list
class ColumnSettings {
public:
  ColumnSettings();
  UInt width;
  int  position;
  bool visible;
  
  DECLARE_REFLECTION();
};

/// Settings for a Game
class GameSettings : public IntrusivePtrBase<GameSettings> {
public:
  GameSettings();
  
  /// Where the settings have defaults, initialize with the values from the game
  void initDefaults(const Game& g);
  
  String                      default_stylesheet;
  String                      default_export;
  map<String, ColumnSettings> cardlist_columns;
  String                      sort_cards_by;
  bool                        sort_cards_ascending;
  String                      images_export_filename;
  FilenameConflicts           images_export_conflicts;
  bool                        use_auto_replace;
  vector<AutoReplaceP>        auto_replaces;     ///< Things to autoreplace in textboxes
  map<String, int>            pack_amounts;
  bool                        pack_seed_random;
  int                         pack_seed;
  
  DECLARE_REFLECTION();
private:
  bool initialized;
};

/// Settings for a StyleSheet
class StyleSheetSettings : public IntrusivePtrBase<StyleSheetSettings> {
public:
  StyleSheetSettings();
  
  // Rendering/display settings
  Defaultable<double> card_zoom;
  Defaultable<double> export_zoom;
  Defaultable<Degrees> card_angle;
  Defaultable<bool>   card_anti_alias;
  Defaultable<bool>   card_borders;
  Defaultable<bool>   card_draw_editing;
  Defaultable<bool>   card_normal_export;
  Defaultable<bool>   card_spellcheck_enabled;
  
  /// Where the settings are the default, use the value from ss
  void useDefault(const StyleSheetSettings& ss);
  
  DECLARE_REFLECTION();
};

// ----------------------------------------------------------------------------- : Printing settings

enum PageLayoutType
{  LAYOUT_NO_SPACE
,  LAYOUT_EQUAL_SPACE
//,  LAYOUT_CUSTOM
};

// ----------------------------------------------------------------------------- : Settings

/// Class that holds MSE settings.
/** There is a single global instance of this class.
 *  Settings are loaded at startup, and stored at shutdown.
 */
class Settings {
public:
  /// Default constructor initializes default settings
  Settings();
  
  // --------------------------------------------------- : Locale
  
  String locale;
  
  // --------------------------------------------------- : Recently opened sets
  vector<String> recent_sets;
  static const UInt max_recent_sets = 9; // store this many recent sets
  
  /// Add a file to the list of recent files
  void addRecentFile(const String& filename);
  /// Setsmith: false while running a command-line job, so CLI renders never show up as recent sets
  /// and never save the settings (MSE::OnExit)
  bool remember_recent_sets = true;
  
  // --------------------------------------------------- : Files/directories
  String default_set_dir;    ///< Where to look for .mse-set files
  vector<String> watched_folders; ///< Setsmith: extra folders the dashboard scans for sets (DocumentsSetsmith Cards is always scanned)
  String default_image_dir;  ///< Where to look for images to import
  String default_symbol_dir; ///< Where to look for .mse-symbol files
  String default_export_dir; ///< Where to export to by default
  
  // --------------------------------------------------- : Set window
  bool set_window_maximized;
  bool set_window_fullscreen; ///< Setsmith: the editor and dashboard open full screen (default on)
  UInt set_window_width;
  UInt set_window_height;
  UInt card_notes_height;
  bool open_sets_in_new_window;
  
  // --------------------------------------------------- : Symbol editor
  UInt symbol_grid_size;
  bool symbol_grid;
  bool symbol_grid_snap;
  
  // --------------------------------------------------- : Default pacakge selections
  String default_game;
  
  // --------------------------------------------------- : Game/stylesheet specific
  
  /// Get the settings object for a specific game
  GameSettings&       gameSettingsFor      (const Game& game);
  /// Get the settings for a column for a specific field in a game
  ColumnSettings&     columnSettingsFor    (const Game& game, const Field& field);
  /// Get the settings object for a specific stylesheet
  StyleSheetSettings& stylesheetSettingsFor(const StyleSheet& stylesheet);
  
private:
  map<String,GameSettingsP>       game_settings;
  map<String,StyleSheetSettingsP> stylesheet_settings;
public:
  StyleSheetSettings              default_stylesheet_settings;  ///< The default settings for stylesheets
  
  // --------------------------------------------------- : Exports
private:
  DelayedIndexMaps<FieldP,ValueP> export_options;
public:
  
  /// Get the options for an export template
  IndexMap<FieldP,ValueP>& exportOptionsFor(const ExportTemplate& export_template);
  
  // --------------------------------------------------- : Printing
  
  PageLayoutType print_layout;
  
  
  // --------------------------------------------------- : Internal settings
  double internal_scale;
  bool internal_image_extension;

  
  // --------------------------------------------------- : The io
  
  /// Read the settings file from the standard location
  void read();
  /// Store the settings in the standard location
  void write();
  
private:
  /// Setsmith: the settings file exists but could not be opened, so it must not be overwritten
  bool could_not_read = false;
  /// Name of the settings file
  String settingsFile();
  /// Clear settings before reading them
  void clear();
  
  DECLARE_REFLECTION();
};

/// The global settings object
extern Settings settings;

