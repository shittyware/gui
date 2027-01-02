// The flat look: 1-pixel lines and the Theme's colors. Programs override what they want (see skin.h).
#include "gui/skin.h"

#include <algorithm>
#include <cmath>

#include "gui/widgets.h"

namespace {

void frame(Canvas& cv, const Rect& r, Color c) {
  cv.fill_rect(Rect{r.x, r.y, r.w, 1}, c);
  cv.fill_rect(Rect{r.x, r.bottom() - 1, r.w, 1}, c);
  cv.fill_rect(Rect{r.x, r.y, 1, r.h}, c);
  cv.fill_rect(Rect{r.right() - 1, r.y, 1, r.h}, c);
}

}  // namespace

int Skin::button_pad() const { return 11; }
int Skin::checkbox_size() const { return 13; }

void Skin::button(Gui& g, const Rect& r, std::string_view label, const TextStyle& st, int flags) const {
  bool down = flags & W_DOWN, off = flags & W_OFF;
  g.cv.fill_rect(r, down ? g.th.accent : (flags & W_HOT) && !off ? g.th.hover : g.th.raised);
  frame(g.cv, r, g.th.line);
  float tw = text_width(st, label);
  float tx = std::round(r.x + (r.w - tw) / 2), ty = std::round(r.y + (r.h - st.line_height) / 2);
  g.text(st, tx, ty, label, off ? g.th.text2 : down ? g.th.on_accent : g.th.text, off ? 0.6f : 1.0f);
}

void Skin::raised(Gui& g, const Rect& r) const {
  g.cv.fill_rect(r, g.th.raised);
  frame(g.cv, r, g.th.line);
}

void Skin::sunken(Gui& g, const Rect& r, Color fill) const {
  g.cv.fill_rect(r, fill);
  frame(g.cv, r, g.th.line);
}

void Skin::field_frame(Gui& g, const Rect& r, int flags) const {
  g.cv.fill_rect(r, g.th.raised);
  frame(g.cv, r, flags & W_FOCUS ? g.th.accent : g.th.line);
}

void Skin::strip(Gui& g, const Rect& r, bool line_below) const {
  g.cv.fill_rect(r, g.th.sidebar);
  g.cv.fill_rect(Rect{r.x, line_below ? r.bottom() - 1 : r.y, r.w, 1}, g.th.line);
}

void Skin::separator(Gui& g, int x, int y, int w) const { g.cv.fill_rect(Rect{x, y, w, 1}, g.th.line); }

void Skin::group_frame(Gui& g, const Rect& r, int gap_x0, int gap_x1) const {
  Color c = g.th.line;
  if (gap_x0 > r.x) g.cv.fill_rect(Rect{r.x, r.y, gap_x0 - r.x, 1}, c);
  if (gap_x1 < r.right()) g.cv.fill_rect(Rect{gap_x1, r.y, r.right() - gap_x1, 1}, c);
  g.cv.fill_rect(Rect{r.x, r.bottom() - 1, r.w, 1}, c);
  g.cv.fill_rect(Rect{r.x, r.y, 1, r.h}, c);
  g.cv.fill_rect(Rect{r.right() - 1, r.y, 1, r.h}, c);
}

Rect Skin::window(Gui& g, const Rect& r, std::string_view title, const TextStyle& st) const {
  g.cv.fill_rect(r, g.th.bg);
  frame(g.cv, r, g.th.line);
  Rect tb{r.x + 1, r.y + 1, r.w - 2, (int)st.line_height + 9};
  g.cv.fill_rect(tb, g.th.sidebar);
  g.text(st, (float)tb.x + 8, std::round(tb.y + (tb.h - st.line_height) / 2), title, g.th.text);
  return tb;
}

void Skin::tab_page(Gui& g, const Rect& page) const {
  g.cv.fill_rect(page, g.th.bg);
  frame(g.cv, page, g.th.line);
}

void Skin::tab(Gui& g, const Rect& r, std::string_view label, const TextStyle& st, bool active, int page_y) const {
  g.cv.fill_rect(r, active ? g.th.bg : g.th.sidebar);
  g.cv.fill_rect(Rect{r.x, r.y, r.w, 1}, g.th.line);
  g.cv.fill_rect(Rect{r.x, r.y, 1, r.h}, g.th.line);
  g.cv.fill_rect(Rect{r.right() - 1, r.y, 1, r.h}, g.th.line);
  if (active) g.cv.fill_rect(Rect{r.x + 1, page_y, r.w - 2, 1}, g.th.bg);
  g.text(st, (float)r.x + 12, std::round(r.y + (r.h - st.line_height) / 2), label, active ? g.th.accent : g.th.text);
}

void Skin::checkbox(Gui& g, int x, int y, bool on, int) const {
  int n = checkbox_size();
  Rect b{x, y, n, n};
  g.cv.fill_rect(b, on ? g.th.accent : g.th.raised);
  frame(g.cv, b, on ? g.th.accent : g.th.line);
  if (!on) return;
  for (int k = 0; k < 7; ++k) {
    int cx = x + 3 + k, cy = k < 3 ? y + 5 + k : y + 7 - (k - 2);
    g.cv.fill_rect(Rect{cx, cy, 1, 2}, g.th.on_accent);
  }
}

void Skin::combo(Gui& g, const Rect& r, std::string_view text, const TextStyle& st, Color text_color,
                 int flags) const {
  g.cv.fill_rect(r, g.th.raised);
  frame(g.cv, r, flags & W_OPEN ? g.th.accent : g.th.line);
  int ax = r.right() - 12, ay = r.y + r.h / 2 - 1;
  for (int k = 0; k < 4; ++k) g.cv.fill_rect(Rect{ax - 3 + k, ay - 1 + k, 7 - 2 * k, 1}, g.th.text2);
  g.text(st, (float)r.x + 6, std::round(r.y + (r.h - st.line_height) / 2),
         ellipsize(st, text, (float)(r.w - 30)), text_color);
}

void Skin::window_close(Gui& g, const Rect& r, const TextStyle& st, int flags) const { button(g, r, "x", st, flags); }

void Skin::tooltip(Gui& g, const Rect& box, std::string_view text, const TextStyle& st) const {
  g.cv.fill_rect(box, g.th.raised);
  frame(g.cv, box, g.th.line);
  int pad = tooltip_pad();
  g.text(st, (float)box.x + pad, std::round(box.y + (box.h - st.line_height) / 2), text, g.th.text);
}

int Skin::tooltip_pad() const { return 5; }

Rect Skin::popup(Gui& g, const Rect& r) const {
  g.cv.fill_rect(r, g.th.raised);
  frame(g.cv, r, g.th.line);
  return Rect{r.x + 1, r.y + 1, r.w - 2, r.h - 2};
}

Color Skin::row(Gui& g, const Rect& r, int flags) const {
  if (flags & W_SELECTED) {
    g.cv.fill_rect(r, g.th.accent_bg);
    return g.th.accent_fg;
  }
  if (flags & W_HOT) g.cv.fill_rect(r, g.th.hover);
  if (flags & W_CURRENT) g.cv.fill_rect(Rect{r.x, r.y, 3, r.h}, g.th.accent);
  return g.th.text;
}

void Skin::tree_guide(Gui& g, int x, int y, int h) const { g.cv.fill_rect(Rect{x, y, 1, h}, g.th.line); }

void Skin::scrollbar(Gui& g, const Rect& track, const Rect& thumb) const {
  g.cv.fill_rect(track, g.th.sidebar);
  g.cv.fill_rect(thumb, g.th.line);
}

namespace {
const Skin kFlat;  // not a function-local static: its guard would take a libstdc++ mutex (see win9x_shims.cpp)
}

const Skin& default_skin() { return kFlat; }
