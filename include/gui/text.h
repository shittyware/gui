#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "gui/canvas.h"
#include "gui/font.h"

// Text style: font + size + line height, like design tokens (body-lg, mono-sm, etc.).
struct TextStyle {
  Font* font = nullptr;
  float size = 14;
  float line_height = 21;
};

// Common drawing options.
struct Ink {
  Color color = 0;
  float opacity = 1.0f;
  const uint8_t* lut = nullptr;  // text gamma (set by the theme)
};

float text_width(const TextStyle& st, std::string_view s);

// Draws one line of text with its baseline at `baseline`. Returns the width drawn.
float draw_text(Canvas& cv, const TextStyle& st, float x, float baseline, std::string_view s, const Ink& ink);

// Baseline for text of style `st` centered in a line box starting at `line_top`
// that is `line_height` tall (like CSS: half the leading above and below).
float baseline_for(const TextStyle& st, float line_top, float line_height);
inline float baseline_for(const TextStyle& st, float line_top) {
  return baseline_for(st, line_top, st.line_height);
}

// Truncates with "…" to fit in `max_w`.
std::string ellipsize(const TextStyle& st, std::string_view s, float max_w);
// Same but cuts in the middle: "C:Music…-song.mp3" (for paths, where the ends matter).
std::string ellipsize_middle(const TextStyle& st, std::string_view s, float max_w);

// Advance of the character "0" (the CSS `ch` unit).
float ch_width(const TextStyle& st);

// --- Paragraphs with runs of different styles -------------------------------
// Minimal version: breaks lines at words, collapses spaces like HTML.
// The full engine (selection, links, editing) is rich_text.h.
struct Span {
  TextStyle style;
  Ink ink;
  std::string text;
  float margin_right = 0;  // fixed space after the run (like a CSS margin-right)
};

struct ParagraphLayout {
  struct Piece {
    int span;
    std::string text;
    float x;  // relative to the start of the line
  };
  struct Line {
    std::vector<Piece> pieces;
    float width = 0;
  };
  std::vector<Line> lines;
  float line_height = 0;
  float height() const { return lines.size() * line_height; }
};

// Line height and baseline come from `base` (the paragraph style, like CSS).
ParagraphLayout layout_paragraph(const std::vector<Span>& spans, const TextStyle& base, float max_w);
void draw_paragraph(Canvas& cv, const std::vector<Span>& spans, const TextStyle& base, const ParagraphLayout& lay,
                    float x, float y);
