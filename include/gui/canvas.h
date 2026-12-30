#pragma once
#include <cstdint>
#include <vector>

// Color 0xRRGGBB (no alpha). Transparency is passed separately as an opacity 0..1.
using Color = uint32_t;

struct Rect {
  int x = 0, y = 0, w = 0, h = 0;
  int right() const { return x + w; }
  int bottom() const { return y + h; }
  bool contains(int px, int py) const { return px >= x && py >= y && px < x + w && py < y + h; }
  Rect intersect(const Rect& o) const;
};

// RGBA image in memory (8 bits per channel, straight alpha).
struct Image {
  int w = 0, h = 0;
  std::vector<uint8_t> rgba;
  bool empty() const { return w == 0 || h == 0; }
};

// Pixel buffer the whole window is drawn into.
// Pixel format: 0x00RRGGBB, which is what GDI (32-bit DIB) and X11 (24/32-bit ZPixmap) expect.
class Canvas {
 public:
  void resize(int w, int h);
  int width() const { return w_; }
  int height() const { return h_; }
  const uint32_t* pixels() const { return px_.data(); }
  uint32_t* pixels() { return px_.data(); }

  // Clipping: everything drawn stays inside the rectangle at the top of the stack.
  void push_clip(const Rect& r);
  void pop_clip();
  const Rect& clip() const { return clip_.back(); }

  void clear(Color c);
  void fill_rect(const Rect& r, Color c, float opacity = 1.0f);
  // Blends a coverage mask (0..255) with a color. Used by text and icons.
  // `lut` (optional, 256 entries) corrects coverage before blending: it is the text "gamma".
  void blend_mask(int x, int y, const uint8_t* mask, int mw, int mh, int stride, Color c, float opacity,
                  const uint8_t* lut = nullptr);
  // Draws an image already scaled to its final size, with optional rounded corners.
  void draw_image(const Image& img, int x, int y, int radius = 0, float opacity = 1.0f);
  // The image clipped to a circle (its diameter is the image width), centered at (cx, cy) and rotated
  // `angle` radians clockwise. Bilinear sampling, antialiased edge.
  void draw_disc(const Image& img, float cx, float cy, float angle, float opacity = 1.0f);
  // Ring between radii r_in and r_out (r_in = 0: filled circle), antialiased.
  void fill_ring(float cx, float cy, float r_in, float r_out, Color c, float opacity = 1.0f);
  // Rectangle with rounded corners, antialiased. Radii: top left, top right, bottom right and
  // bottom left.
  void fill_round_rect(const Rect& r, float tl, float tr, float br, float bl, Color c, float opacity = 1.0f);
  void fill_round_rect(const Rect& r, float radius, Color c, float opacity = 1.0f) {
    fill_round_rect(r, radius, radius, radius, radius, c, opacity);
  }
  // Just the border (`width` px, inside), with the same corners.
  void stroke_round_rect(const Rect& r, float tl, float tr, float br, float bl, Color c, float width = 1.0f,
                         float opacity = 1.0f);
  void stroke_round_rect(const Rect& r, float radius, Color c, float width = 1.0f, float opacity = 1.0f) {
    stroke_round_rect(r, radius, radius, radius, radius, c, width, opacity);
  }

 private:
  int w_ = 0, h_ = 0;
  std::vector<uint32_t> px_;
  std::vector<Rect> clip_;
};

inline uint8_t color_r(Color c) { return (c >> 16) & 0xFF; }
inline uint8_t color_g(Color c) { return (c >> 8) & 0xFF; }
inline uint8_t color_b(Color c) { return c & 0xFF; }
