// The rig's canvas drawing the same lines as library.cpp, printing the same report, so the two can be compared.
#include "Arduino.h"
#include <fstream>
#include <string>
int main(int argc, char** argv) {
  if (argc < 2) return 2;
  static const lgfx::IFont* used[] = { &fonts::Font0, &fonts::Font2, &fonts::Font4, &fonts::FreeSansBold9pt7b, &fonts::FreeSansBold12pt7b };
  static const int dat[] = { top_left, middle_center, middle_left, middle_right };
  LGFX_Sprite sp; sp.setColorDepth(16);
  uint16_t* buf = (uint16_t*)sp.createSprite(240, 240);
  std::ifstream in(argv[1]); std::string line;
  while (std::getline(in, line)) {
    int fi, d, x, y, off = 0; if (sscanf(line.c_str(), "%d %d %d %d %n", &fi, &d, &x, &y, &off) < 4) continue;
    const char* t = line.c_str() + off;
    sp.setFont(used[fi]); sp.setTextDatum(dat[d]); sp.setTextColor(0xFFFF);
    sp.fillScreen(0);
    int w = sp.textWidth(t); sp.drawString(t, x, y);
    unsigned long long h = 1469598103934665603ULL; int x0 = 999, y0 = 999, x1 = -1, y1 = -1;
    for (int yy = 0; yy < 240; yy++) for (int xx = 0; xx < 240; xx++) {
      bool on = buf[yy * 240 + xx] != 0; h = (h ^ (on ? 1 : 0)) * 1099511628211ULL;
      if (on) { x0 = std::min(x0, xx); x1 = std::max(x1, xx); y0 = std::min(y0, yy); y1 = std::max(y1, yy); }
    }
    printf("%d %d %llu %d %d %d %d\n", w, sp.fontHeight(), h, x0, y0, x1, y1);
  }
  return 0;
}
