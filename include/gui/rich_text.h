#pragma once
// Mixed formatting inside one paragraph (bold, mono, colors, links), with line breaking,
// hit testing, caret and selection. Used by conversations and editable fields.
//
// Everything is indexed by character (code point), not by byte: character i of the text is
// layout position i. `RichLayout::byte` maps back to UTF-8 bytes when needed.
#include <string>
#include <string_view>
#include <vector>

#include "gui/canvas.h"
#include "gui/text.h"
#include "gui/theme.h"

// Color by theme role, so the same text works in light and dark.
enum class InkRole : uint8_t { Text, Text2, Accent, Error, Line };
Color ink_color(const Theme& th, InkRole r);

struct RichRun {
  int end = 0;  // character index where it ends (exclusive); it starts where the previous one ends
  TextStyle style;
  InkRole role = InkRole::Text;
  int link = -1;  // index into RichText::links, or -1
  bool colored = false;  // drawn in `color` instead of the role's (code colored by language, for example)
  Color color = 0;
};

struct RichText {
  std::string text;               // UTF-8
  std::vector<RichRun> runs;      // contiguous, they cover the whole text
  std::vector<std::string> links; // target of each link ("https://...", "app:...")
  int chars = 0;                  // number of characters

  void clear() { text.clear(); runs.clear(); links.clear(); chars = 0; }
  // Appends text with a style. If it matches the previous run, that run is extended.
  void append(std::string_view s, const TextStyle& st, InkRole role = InkRole::Text, int link = -1);
  // Appends text in a color of its own (0xRRGGBB), the same in light and dark themes.
  void append_color(std::string_view s, const TextStyle& st, Color color);
  int add_link(std::string url) { links.push_back(std::move(url)); return (int)links.size() - 1; }
  const RichRun& run_at(int ch) const;  // run of character `ch`
};

struct RichLayout {
  struct Line {
    int first = 0, last = 0;  // characters [first, last); includes trailing spaces and the '\n'
    float top = 0, height = 0, baseline = 0;
    float width = 0;          // not counting trailing spaces
  };
  std::vector<float> x;       // per character: position relative to the left edge
  std::vector<float> adv;     // per character: advance (0 for '\n')
  std::vector<int> line_of;   // per character: line
  std::vector<uint32_t> byte; // per character, plus one at the end: byte offset
  std::vector<uint32_t> cps;  // per character: the code point
  std::vector<Line> lines;
  float width = 0, height = 0;
  float max_w = 0;
  float indent = 0;

  int chars() const { return (int)x.size(); }
  // Character closest to (px, py) to put the caret: 0..chars().
  int hit(float px, float py) const;
  // Character under (px, py), or -1 if there is no text there (for links).
  int char_at(float px, float py) const;
  // Caret position before character `i` (i == chars() is the end).
  void caret(int i, float& cx, int& line) const;
  // Selection rectangles for [a, b), relative to the layout origin.
  std::vector<Rect> selection_rects(int a, int b, float origin_x, float origin_y) const;
  // UTF-8 substring of characters [a, b).
  std::string slice(const std::string& text, int a, int b) const;
};

// Line breaking like `white-space: pre-wrap`: spaces and '\n' are kept;
// it breaks after a space, and a word wider than the width is split.
// `base` gives the minimum line height and the baseline of each line (like the paragraph style in CSS).
// `indent`: the first line starts further right (whatever goes before it is drawn separately).
RichLayout layout_rich(const RichText& t, const TextStyle& base, float max_w, float indent = 0);

struct RichDraw {
  const Theme* theme = nullptr;
  int sel_a = 0, sel_b = 0;  // selection [a, b) in characters
  int hover_link = -1;       // link under the mouse: underlined
  float opacity = 1.0f;
};
void draw_rich(Canvas& cv, const RichText& t, const RichLayout& lay, float x, float y, const RichDraw& d);

// Words (double click and Ctrl+arrows).
bool is_word_char(uint32_t cp);
void word_range(const RichLayout& lay, int i, int& a, int& b);  // word (or run of spaces) at i
int prev_word(const RichLayout& lay, int i);                    // Ctrl+left
int next_word(const RichLayout& lay, int i);                    // Ctrl+right
// Paragraph / logical line (between '\n') containing i, for triple click.
void para_range(const RichLayout& lay, int i, int& a, int& b);
