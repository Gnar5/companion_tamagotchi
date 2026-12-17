// Reference: the real LovyanGFX library, compiled for the desktop, drawing into a sprite.
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <fstream>
using lgfx::IFont; using lgfx::FontMetrics; using lgfx::LGFX_Sprite; using namespace lgfx::textdatum; using lgfx::textdatum_t;
struct F { const char* name; const IFont* f; };
static F fontsUsed[] = { {"Font0", &lgfx::fonts::Font0}, {"Font2", &lgfx::fonts::Font2}, {"Font4", &lgfx::fonts::Font4},
                         {"FreeSansBold9pt7b", &lgfx::fonts::FreeSansBold9pt7b}, {"FreeSansBold12pt7b", &lgfx::fonts::FreeSansBold12pt7b} };
int main(int argc, char** argv) {
  LGFX_Sprite sp; sp.setColorDepth(16); sp.createSprite(240, 240);
  if (argc > 1 && !strcmp(argv[1], "glyphs")) {
    // per font: height; per char 32..126: width x_advance x_offset, then lit pixels relative to the pen
    for (auto& fo : fontsUsed) {
      sp.setFont(fo.f); sp.setTextDatum(top_left); sp.setTextColor(0xFFFF);
      FontMetrics m; fo.f->getDefaultMetric(&m);
      printf("FONT %s %d\n", fo.name, (int)sp.fontHeight());
      for (int c = 32; c <= 127; c++) {
        // 127 stands for "a letter the font does not have": what the library draws for e-acute
        FontMetrics g = m; if (c < 127) fo.f->updateFontMetric(&g, c); else { if (!fo.f->updateFontMetric(&g, 0xE9)) fo.f->updateFontMetric(&g, 0); }
        sp.fillScreen(0);
        char s[3] = { (char)c, 0, 0 }; if (c == 127) { s[0] = (char)0xC3; s[1] = (char)0xA9; }
        const int X0 = 100, Y0 = 100;
        sp.drawString(s, X0, Y0);
        int shift = g.x_offset < 0 ? -g.x_offset : 0;
        int x0 = 999, y0 = 999, x1 = -1, y1 = -1;
        for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) if (sp.readPixel(x, y)) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
        if (x1 < 0) { printf("G %d %d %d %d 0 0 0 0\n", c, g.width, g.x_advance, g.x_offset); continue; }
        printf("G %d %d %d %d %d %d %d %d", c, g.width, g.x_advance, g.x_offset, x0 - X0 - shift, y0 - Y0, x1 - x0 + 1, y1 - y0 + 1);
        for (int y = y0; y <= y1; y++) { printf(" "); for (int x = x0; x <= x1; x++) putchar(sp.readPixel(x, y) ? '1' : '0'); }
        printf("\n");
      }
    }
    return 0;
  }
  // corpus mode: lines of "fontIndex datum x y text" -> "width  then a hash of the frame and its lit box"
  std::ifstream in(argv[2]); std::string line;
  static const textdatum_t dat[] = { top_left, middle_center, middle_left, middle_right };
  while (std::getline(in, line)) {
    int fi, d, x, y, off = 0; if (sscanf(line.c_str(), "%d %d %d %d %n", &fi, &d, &x, &y, &off) < 4) continue;
    const char* t = line.c_str() + off;
    sp.setFont(fontsUsed[fi].f); sp.setTextDatum(dat[d]); sp.setTextColor(0xFFFF);
    sp.fillScreen(0);
    int w = sp.textWidth(t); sp.drawString(t, x, y);
    unsigned long long h = 1469598103934665603ULL; int x0 = 999, y0 = 999, x1 = -1, y1 = -1;
    for (int yy = 0; yy < 240; yy++) for (int xx = 0; xx < 240; xx++) { bool on = sp.readPixel(xx, yy) != 0; h = (h ^ (on ? 1 : 0)) * 1099511628211ULL; if (on) { x0 = std::min(x0, xx); x1 = std::max(x1, xx); y0 = std::min(y0, yy); y1 = std::max(y1, yy); } }
    printf("%d %d %llu %d %d %d %d\n", w, (int)sp.fontHeight(), h, x0, y0, x1, y1);
  }
  return 0;
}
