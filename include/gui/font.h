#pragma once
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

// Rasterized glyph, in coordinates relative to the baseline origin.
struct Glyph {
  int x0 = 0, y0 = 0, w = 0, h = 0;
  std::vector<uint8_t> bmp;
};

// A TrueType font (one file, one weight) drawn with stb_truetype.
// Sizes are in "em" pixels, like CSS font-size.
class Font {
 public:
  Font();
  ~Font();
  // The .ttf bytes must stay alive while the font is in use. `index`: the face, in a .ttc.
  bool load(const unsigned char* ttf, int index = 0);

  // Font to fall back to when this one lacks a character.
  void set_fallback(Font* f) { fallback_ = f; }

  float ascent(float px) const;   // positive, upwards
  float descent(float px) const;  // positive, downwards
  bool has(uint32_t cp) const;

  // Horizontal advance and kerning adjustment between two characters.
  float advance(uint32_t cp, float px) const;
  float kern(uint32_t a, uint32_t b, float px) const;

  // Glyph for `cp` with subpixel offset `subx` (0..3, in quarter pixels).
  const Glyph& glyph(uint32_t cp, float px, int subx);

  // The font that actually draws `cp`: this one, a fallback, or, if none has it, a system font.
  Font* resolve(uint32_t cp);

 private:
  struct Impl;
  std::unique_ptr<Impl> d_;
  Font* fallback_ = nullptr;
};

// System fonts as a last resort (Korean, Japanese, Chinese, symbols): Windows looks them up in its
// fallback list, Linux in its font folders. They load only when a character shows up that no font of
// the program has. When off, drawing does not depend on the machine (for tests).
void font_system_fallback(bool on);
Font* font_system_find(uint32_t cp);

// Decodes a UTF-8 character starting at s[i] and advances i. Invalid bytes come back as U+FFFD.
uint32_t utf8_next(const char* s, size_t n, size_t& i);
