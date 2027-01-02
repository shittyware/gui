#include "gui/widgets.h"

#include <algorithm>
#include <cctype>
#include <cmath>

int Zones::hit(int x, int y) const {
  for (auto it = list_.rbegin(); it != list_.rend(); ++it)
    if (it->r.contains(x, y)) return it->id;
  return 0;
}

const Zone* Zones::find(int id) const {
  for (auto it = list_.rbegin(); it != list_.rend(); ++it)
    if (it->id == id) return &*it;
  return nullptr;
}

void Zones::clip(size_t from, const Rect& view) {
  for (size_t i = from; i < list_.size();) {
    Rect& r = list_[i].r;
    int t = std::max(r.y, view.y), b = std::min(r.bottom(), view.bottom());
    if (b <= t) {
      list_.erase(list_.begin() + i);
      continue;
    }
    r = Rect{r.x, t, r.w, b - t};
    ++i;
  }
}

int Zones::next_stop(int current, bool back, size_t from, size_t to, const std::function<bool(int)>& ok) const {
  std::vector<int> ids;
  for (size_t i = from; i < std::min(to, stops_.size()); ++i) {
    int id = stops_[i].id;
    if ((!ok || ok(id)) && std::find(ids.begin(), ids.end(), id) == ids.end()) ids.push_back(id);
  }
  if (ids.empty()) return 0;
  int n = (int)ids.size(), i = -1;
  for (int k = 0; k < n; ++k)
    if (ids[k] == current) i = k;
  if (i < 0) return back ? ids[n - 1] : ids[0];
  return ids[(i + (back ? n - 1 : 1)) % n];
}

const Zone* Zones::stop(int id) const {
  for (const Zone& z : stops_)
    if (z.id == id) return &z;
  return nullptr;
}

float scroll_to_show(const Rect& r, const Rect& view, float margin) {
  if (r.y < view.y + margin) return r.y - (view.y + margin);
  if (r.bottom() > view.bottom() - margin) return r.bottom() - (view.bottom() - margin);
  return 0;
}

void Gui::button_zone(const Rect& r, int zone) {
  zones.add_stop(r, zone);
  if (zone && zone == focus) cv.stroke_round_rect(Rect{r.x - 2, r.y - 1, r.w + 4, r.h + 2}, 4, th.accent);
}

float Gui::text(const TextStyle& s, float x, float top, std::string_view t, Color c, float op) {
  return draw_text(cv, s, x, std::round(baseline_for(s, top)), t, ink(c, op));
}

float Gui::tracked(const TextStyle& s, float x, float top, std::string_view t, float spacing, Color c) {
  // Letter by letter (full UTF-8: "TENÉS"), ASCII ones in uppercase.
  float tx = x;
  for (size_t i = 0; i < t.size();) {
    size_t start = i;
    utf8_next(t.data(), t.size(), i);
    std::string ch(t.substr(start, i - start));
    if (ch.size() == 1) ch[0] = (char)std::toupper((unsigned char)ch[0]);
    tx += text(s, tx, top, ch, c) + spacing;
  }
  return tx - x;
}

void Gui::icon_centered(uint32_t cp, const TextStyle& s, const Rect& box, Color c, float op) {
  // Icons are symmetric inside their em: centering the drawing is the same as centering the box.
  const Glyph& g = s.font->glyph(cp, s.size, 0);
  if (g.bmp.empty()) return;
  int gx = box.x + (box.w - g.w + 1) / 2, gy = box.y + (box.h - g.h + 1) / 2;
  cv.blend_mask(gx, gy, g.bmp.data(), g.w, g.h, g.w, c, op);
}

void Gui::icon(uint32_t cp, const TextStyle& s, float x, float y, Color c, float op) {
  int e = (int)std::round(s.size);
  icon_centered(cp, s, Rect{(int)std::round(x), (int)std::round(y), e, e}, c, op);
}

float Gui::modes(const TextStyle& s, float x, float baseline, const std::vector<std::string>& items, int active,
                 bool align_right, int zone_base, uint32_t off) {
  constexpr float kGap = 16;
  float slash = text_width(s, "/");
  std::vector<float> w;
  float total = 0;
  for (size_t i = 0; i < items.size(); ++i) {
    w.push_back(text_width(s, items[i]));
    total += w.back() + (i + 1 < items.size() ? kGap + slash + kGap : 0);
  }
  float cx = align_right ? x - total : x;
  Ink line{th.line, 1.0f, th.text_lut};
  for (size_t i = 0; i < items.size(); ++i) {
    bool dim = i < 32 && (off >> i & 1);
    bool on = (int)i == active && !dim;
    bool hot = hover == zone_base + (int)i && !dim;
    Color c = on ? th.accent : hot ? th.text : th.text2;
    draw_text(cv, s, cx, baseline, items[i], Ink{c, dim ? 0.4f : 1.0f, th.text_lut});
    // 1 px underline, 4 px below the baseline.
    if (on) cv.fill_rect(Rect{(int)std::round(cx), (int)baseline + 4, (int)std::round(w[i]), 1}, th.accent);
    // The zone: the line height plus a bit, so it is easy to click.
    if (!dim) button_zone(Rect{(int)std::floor(cx) - 2, (int)baseline - 13, (int)std::ceil(w[i]) + 4, 20}, zone_base + (int)i);
    cx += w[i];
    if (i + 1 < items.size()) {
      cx += kGap;
      draw_text(cv, s, cx, baseline, "/", line);
      cx += slash + kGap;
    }
  }
  return total;
}

void Gui::field(TextEdit& f, int zone, float x, float top, float w, bool focused, bool caret_on) {
  f.set_width(w);
  f.draw(cv, x, top, th, focused, caret_on);
  zones.add_stop(Rect{(int)x, (int)top, (int)std::ceil(w), (int)std::ceil(f.height())}, zone);
}

float Gui::action(const TextStyle& label, const TextStyle& icons, float right, float top, std::string_view t,
                  uint32_t lead, uint32_t trail, int zone, const Color* color) {
  bool hot = zone != 0 && hover == zone;
  float e = std::round(icons.size), gap = 6;
  float iy = top + std::round((label.line_height - e) / 2);  // the icon, centered on the line
  float cx = right;
  if (trail) {
    cx -= e;
    icon(trail, icons, cx, iy, th.text2);
    cx -= gap;
  }
  cx -= text_width(label, t);
  text(label, cx, top, t, color ? *color : hot ? th.accent : th.text);
  if (lead) {
    cx -= gap + e;
    icon(lead, icons, cx, iy, th.accent);
  }
  if (zone) button_zone(Rect{(int)cx - 2, (int)top - 2, (int)(right - cx) + 4, 20}, zone);
  return right - cx;
}

void Gui::progress(float x, float y, float w, float h, float p) {
  // Rounded at the ends (rounded-full); the done part, in accent.
  float r = h / 2;
  cv.fill_round_rect(Rect{(int)x, (int)y, (int)w, (int)h}, r, th.hover);
  p = std::min(1.0f, std::max(0.0f, p));
  if (p > 0) cv.fill_round_rect(Rect{(int)x, (int)y, std::max((int)h, (int)std::round(w * p)), (int)h}, r, th.accent);
}

// --- Widgets painted by the skin ---

void Gui::button(const Rect& r, std::string_view label, const TextStyle& st, int zone, bool on) {
  int flags = 0;
  if (!zone) flags |= W_OFF;
  if (zone && hover == zone) flags |= W_HOT;
  if (on || (zone && pressed == zone && hover == zone)) flags |= W_DOWN;
  sk().button(*this, r, label, st, flags);
  if (zone) zones.add(r, zone);
}

int Gui::button_width(std::string_view label, const TextStyle& st) const {
  return (int)text_width(st, label) + 2 * sk().button_pad();
}

void Gui::image_button(const Rect& r, const Image& img, int zone, bool on) {
  static const TextStyle none{};
  int flags = 0;
  if (!zone) flags |= W_OFF;
  if (zone && hover == zone) flags |= W_HOT;
  bool down = on || (zone && pressed == zone && hover == zone);
  if (down) flags |= W_DOWN;
  sk().button(*this, r, "", none, flags);
  if (!img.empty()) {
    int d = down ? 1 : 0;  // pushed in: the picture goes with it
    cv.draw_image(img, r.x + (r.w - img.w) / 2 + d, r.y + (r.h - img.h) / 2 + d, 0, zone ? 1.0f : 0.4f);
  }
  if (zone) zones.add(r, zone);
}

void Gui::tooltip(int x, int y, std::string_view text, const TextStyle& st, const Rect& bounds) {
  if (text.empty()) return;
  int pad = sk().tooltip_pad();
  int w = (int)std::ceil(text_width(st, text)) + 2 * pad, h = (int)std::ceil(st.line_height) + 6;
  int bx = x, by = y + 20;  // under the arrow of the mouse
  if (bx + w > bounds.right()) bx = bounds.right() - w;
  if (bx < bounds.x) bx = bounds.x;
  if (by + h > bounds.bottom()) by = y - h - 4;  // no room below: above the mouse
  if (by < bounds.y) by = bounds.y;
  sk().tooltip(*this, Rect{bx, by, w, h}, text, st);
}

bool TipTimer::update(int zone, uint32_t now_ms) {
  if (zone != zone_) {
    bool was = shown_;
    zone_ = zone;
    since_ = now_ms;
    shown_ = blocked_ = false;
    return was;
  }
  if (!shown_ && !blocked_ && zone_ && now_ms - since_ >= delay_) {
    shown_ = true;
    return true;
  }
  return false;
}

bool TipTimer::hide() {
  bool was = shown_;
  shown_ = false;
  blocked_ = true;
  return was;
}

void Gui::field_box(TextEdit& f, int zone, const Rect& box, bool focused, bool caret_on, float* fx, float* fy) {
  sk().field_frame(*this, box, focused ? W_FOCUS : 0);
  *fx = (float)box.x + 6;
  *fy = std::round(box.y + (box.h - f.height()) / 2);
  if (f.max_lines > 1) *fy = (float)box.y + 4;
  field(f, zone, *fx, *fy, (float)box.w - 12, focused, caret_on);
}

void Gui::checkbox(int x, int y, bool on) { sk().checkbox(*this, x, y, on, 0); }

void Gui::combo(const Rect& r, std::string_view text, const TextStyle& st, Color text_color, int zone, bool open) {
  int flags = (open ? W_OPEN | W_DOWN : 0) | (hover == zone ? W_HOT : 0);
  sk().combo(*this, r, text, st, text_color, flags);
  if (zone) zones.add(r, zone);
}

Rect Gui::window(const Rect& r, std::string_view title, const TextStyle& st, int close_zone) {
  Rect tb = sk().window(*this, r, title, st);
  int cb = tb.h - 4;
  Rect b{tb.right() - cb - 3, tb.y + 2, cb + 2, cb};
  int flags = 0;
  if (close_zone && hover == close_zone) flags |= W_HOT;
  if (close_zone && pressed == close_zone && hover == close_zone) flags |= W_DOWN;
  sk().window_close(*this, b, st, flags);
  if (close_zone) zones.add(b, close_zone);
  return tb;
}

Rect Gui::tabs(const Rect& r, const std::vector<std::string>& labels, int active, const TextStyle& st,
               const TextStyle& st_active, int zone_base) {
  int th = (int)st.line_height + 9;
  Rect page{r.x, r.y + th, r.w, r.h - th};
  sk().tab_page(*this, page);
  int tx = r.x;
  for (size_t k = 0; k < labels.size(); ++k) {
    bool on = (int)k == active;
    const TextStyle& s = on ? st_active : st;
    int tw = (int)text_width(s, labels[k]) + 24;
    Rect t{tx, on ? r.y - 2 : r.y, tw, on ? th + 4 : th + 1};
    sk().tab(*this, t, labels[k], s, on, page.y);
    zones.add(t, zone_base + (int)k);
    tx += tw + 2;
  }
  return page;
}

Color Gui::row(const Rect& r, int zone, bool selected, bool current) {
  int flags = (zone && hover == zone ? W_HOT : 0) | (selected ? W_SELECTED : 0) | (current ? W_CURRENT : 0);
  return sk().row(*this, r, flags);
}

void Gui::scrollbar(const Rect& track, float total, float view, float scroll) {
  float max_scroll = total - view;
  if (max_scroll <= 0) return;
  int th = std::max(20, (int)(track.h * view / total));
  int ty = track.y + (int)((track.h - th) * (scroll / max_scroll));
  sk().scrollbar(*this, track, Rect{track.x, ty, track.w, th});
}
