//+----------------------------------------------------------------------------+
//| Description:  Setsmith - pixel icons drawn in code                         |
//| License:      GNU General Public License 2 or later (see file COPYING)     |
//+----------------------------------------------------------------------------+

#pragma once

// Setsmith: toolbar and menu icons are 16 x 16 pixel art in the colors of the app icon (2026-12-23).
// They are only ever enlarged by whole steps, so the pixels stay square.
// Names match the old PNGs in resource/tool; a name without a drawing falls back to the PNG.

#include <util/prec.hpp>

/// Draw the named icon in the middle of size x size pixels. Returns an invalid image for unknown names.
/** Disabled icons are a grey silhouette. */
wxImage draw_icon(const String& name, int size, bool enabled = true);
