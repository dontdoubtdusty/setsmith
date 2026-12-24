//+----------------------------------------------------------------------------+
//| Description:  Setsmith - pixel icons drawn in code                         |
//| License:      GNU General Public License 2 or later (see file COPYING)     |
//+----------------------------------------------------------------------------+

// ----------------------------------------------------------------------------- : Includes

#include <util/prec.hpp>
#include <gui/icons.hpp>

// ----------------------------------------------------------------------------- : Drawings

namespace {
  // The colors of the app icon (tools/icon-pixels.txt), plus a few for tools
  const int K = 0x000000, W = 0xffffff, S = 0xb8bcc8, T = 0x0f8f8c, C = 0xc04038,
            Y = 0xffe060, O = 0xf0a010, B = 0xb06008, U = 0x1c4fa0, G = 0x3a9b35, D = 0x5a6070, F = 0xcfcfcf;

  // One filled rectangle on the 16 x 16 grid; later ones are painted over earlier ones
  struct Block { int colour, x, y, w, h; };

  // Each icon, by name
  const map<String, vector<Block>>& drawings() {
    static const map<String, vector<Block>> m = {
      {_("new"),    {{K,3,1,8,14},{K,10,3,3,12},{W,4,2,6,12},{W,9,5,3,9},{S,10,3,2,2}}},
      {_("open"),   {{K,1,3,6,11},{K,6,4,8,3},{Y,2,4,4,9},{Y,6,5,7,2},{K,3,7,13,7},{O,4,8,11,5}}},
      {_("folder"), {{K,1,3,6,3},{K,1,4,14,10},{Y,2,4,4,2},{Y,2,6,12,7},{O,2,11,12,2}}},
      {_("save"),   {{K,1,1,14,14},{T,2,2,12,12},{W,4,2,8,5},{S,5,9,7,5},{K,6,10,2,4}}},
      {_("export"), {{K,1,8,14,7},{W,2,9,12,5},{K,7,1,2,10},{K,5,3,6,2},{C,7,2,2,8},{C,6,4,4,1},{T,3,12,10,1}}},
      {_("export_image"),  {{K,1,2,14,12},{W,2,3,12,10},{T,3,4,10,8},{Y,9,5,3,3},{G,3,9,10,3},{G,5,8,3,1}}},
      {_("export_images"), {{K,4,1,12,10},{W,5,2,10,8},{K,1,4,12,11},{W,2,5,10,9},{T,3,6,8,7},{Y,8,7,2,2},{G,3,10,8,3}}},
      {_("cut"),    {{D,4,1,2,5},{D,10,1,2,5},{D,6,5,4,3},{C,3,9,4,5},{C,9,9,4,5},{F,4,10,2,3},{F,10,10,2,3}}},
      {_("copy"),   {{K,1,1,9,11},{W,2,2,7,9},{K,6,4,9,11},{W,7,5,7,9},{T,8,7,5,1},{T,8,9,5,1},{T,8,11,3,1}}},
      {_("paste"),  {{K,1,2,11,13},{B,2,3,9,11},{S,4,1,5,3},{K,6,6,9,9},{W,7,7,7,7},{T,8,9,5,1},{T,8,11,5,1}}},
      {_("undo"),   {{U,2,6,2,2},{U,3,5,2,4},{U,5,3,2,8},{U,7,6,5,2},{U,11,7,2,5},{U,7,11,5,2}}},
      {_("redo"),   {{U,12,6,2,2},{U,11,5,2,4},{U,9,3,2,8},{U,4,6,5,2},{U,3,7,2,5},{U,4,11,5,2}}},
      {_("find"),   {{K,3,2,6,8},{K,2,3,8,6},{W,4,3,4,6},{W,3,4,6,4},{T,4,4,2,2},{K,9,9,2,2},{B,10,10,3,3},{B,12,12,3,3}}},
      {_("print"),  {{K,4,1,8,6},{W,5,2,6,5},{K,1,6,14,7},{S,2,7,12,5},{C,11,8,2,1},{K,3,10,10,5},{W,4,11,8,3}}},
      {_("print_preview"), {{K,2,1,9,13},{W,3,2,7,11},{T,4,4,5,1},{T,4,6,5,1},{K,7,7,6,6},{Y,8,8,4,4},{K,12,12,3,3}}},
      {_("bold"),   {{K,3,2,3,12},{K,6,2,4,2},{K,6,7,4,2},{K,6,12,4,2},{K,10,3,3,4},{K,10,9,3,4}}},
      {_("italic"), {{K,7,2,6,2},{K,9,4,2,3},{K,8,7,2,3},{K,7,10,2,2},{K,4,12,6,2}}},
      {_("underline"), {{K,3,1,3,9},{K,10,1,3,9},{K,4,9,8,2},{K,5,10,6,2},{K,3,14,10,1}}},
      {_("symbol"), {{K,4,1,8,14},{K,1,4,14,8},{K,2,2,12,12},{Y,4,2,8,12},{Y,2,4,12,8},{O,5,9,8,4},{K,7,5,2,6}}},
      {_("reminder"), {{K,4,2,2,2},{K,3,4,2,8},{K,4,12,2,2},{K,10,2,2,2},{K,11,4,2,8},{K,10,12,2,2},{C,7,7,2,2}}},
      {_("card_add"), {{K,1,1,9,13},{W,2,2,7,11},{O,4,5,3,4},{K,8,8,8,8},{G,11,9,2,6},{G,9,11,6,2}}},
      {_("card_add_multiple"), {{K,4,1,9,11},{T,5,2,7,9},{K,1,3,9,12},{W,2,4,7,10},{O,4,7,3,4},{K,8,8,8,8},{G,11,9,2,6},{G,9,11,6,2}}},
      {_("card_del"), {{K,1,1,9,13},{W,2,2,7,11},{O,4,5,3,4},{K,8,9,8,5},{C,9,10,6,3}}},
      {_("card_rotate"),     {{K,1,5,8,10},{W,2,6,6,8},{T,7,1,6,2},{T,12,2,2,6},{T,10,7,6,2},{T,12,9,2,2}}},
      {_("card_rotate_0"),   {{K,3,1,10,14},{W,4,2,8,12},{C,5,3,6,2},{S,5,10,6,3}}},
      {_("card_rotate_180"), {{K,3,1,10,14},{W,4,2,8,12},{S,5,3,6,3},{C,5,11,6,2}}},
      {_("card_rotate_90"),  {{K,1,3,14,10},{W,2,4,12,8},{S,3,5,3,6},{C,11,5,2,6}}},
      {_("card_rotate_270"), {{K,1,3,14,10},{W,2,4,12,8},{C,3,5,2,6},{S,10,5,3,6}}},
      {_("window_cards"),    {{K,5,1,9,12},{T,6,2,7,10},{K,2,3,9,12},{W,3,4,7,10},{O,5,7,3,4}}},
      {_("window_style"),    {{B,10,1,4,4},{B,8,3,4,4},{S,6,6,4,4},{K,2,9,6,5},{C,3,10,4,3}}},
      {_("window_set_info"), {{U,4,1,8,14},{U,1,4,14,8},{U,2,2,12,12},{W,7,4,2,2},{W,7,7,2,5}}},
      {_("minimize"),        {{K,3,11,7,2}}},
      {_("fullscreen"),      {{K,2,2,12,11},{F,3,5,10,7}}},
      {_("fullscreen_exit"), {{K,5,2,9,8},{F,6,4,7,5},{K,2,6,9,8},{F,3,8,7,5}}},
      {_("close"), {{K,3,3,2,2},{K,5,5,2,2},{K,7,7,2,2},{K,9,9,2,2},{K,11,11,2,2},{K,11,3,2,2},{K,9,5,2,2},{K,5,9,2,2},{K,3,11,2,2}}},
    };
    return m;
  }
}

// ----------------------------------------------------------------------------- : draw_icon

wxImage draw_icon(const String& name, int size, bool enabled) {
  auto it = drawings().find(name);
  if (it == drawings().end()) return wxImage();
  // paint the blocks at 16 x 16
  wxImage img(16, 16);
  img.InitAlpha();
  memset(img.GetAlpha(), 0, 16 * 16);
  for (const Block& b : it->second) {
    int r = b.colour >> 16, g = (b.colour >> 8) & 0xff, bl = b.colour & 0xff;
    bool light = r + g + bl > 540;
    for (int y = b.y; y < b.y + b.h && y < 16; ++y) {
      for (int x = b.x; x < b.x + b.w && x < 16; ++x) {
        if (enabled) img.SetRGB(x, y, r, g, bl);
        else         img.SetRGB(x, y, 0x90, 0x90, 0x90);
        img.SetAlpha(x, y, !enabled && light ? 0 : 255);
      }
    }
  }
  // enlarge by a whole number and centre
  int k = std::max(1, size / 16);
  if (k > 1) img.Rescale(16 * k, 16 * k, wxIMAGE_QUALITY_NEAREST);
  if (img.GetWidth() != size) {
    int off = (size - img.GetWidth()) / 2;
    wxImage out(size, size);
    out.InitAlpha();
    memset(out.GetAlpha(), 0, size * size);
    out.Paste(img, off, off);
    for (int y = 0; y < img.GetHeight(); ++y) {
      for (int x = 0; x < img.GetWidth(); ++x) {
        if (x + off >= 0 && y + off >= 0 && x + off < size && y + off < size) out.SetAlpha(x + off, y + off, img.GetAlpha(x, y));
      }
    }
    return out;
  }
  return img;
}
