#pragma once
// The widgets: each one draws itself in the frame and leaves its clickable zone. The program keeps its
// own state (which option is chosen, which field has focus) and tells each widget how to draw;
// with the zone left under the mouse it knows what was clicked. None of this knows about the program:
// colors come in a Theme, fonts in a TextStyle and icons as character codes.
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "gui/canvas.h"
#include "gui/skin.h"
#include "gui/text.h"
#include "gui/textedit.h"
#include "gui/theme.h"

// A clickable zone of the last frame. `id` is chosen by the program (0 = none).
struct Zone {
  Rect r;
  int id;
};

class Zones {
 public:
  void clear() {
    list_.clear();
    stops_.clear();
  }
  void add(const Rect& r, int id) { list_.push_back({r, id}); }
  // A text field or a button: a zone, and also a stop for Tab. The stops are kept whole, also the ones
  // clip() drops (one scrolled out of view is still reached with Tab).
  void add_stop(const Rect& r, int id) {
    add(r, id);
    stops_.push_back({r, id});
  }
  size_t stop_count() const { return stops_.size(); }
  // The zone at (x, y): the last one added is on top. 0 if there is none.
  int hit(int x, int y) const;
  const Zone* find(int id) const;
  const std::vector<Zone>& all() const { return list_; }
  size_t size() const { return list_.size(); }
  // Scrolling content: zones from `from` on are clipped to the view (top and bottom) and the ones
  // left outside are removed, so nothing invisible can be clicked.
  void clip(size_t from, const Rect& view);

  // Tab / Shift+Tab: the stop after (or before) `current` in the order they were drawn, going round at
  // the ends; from none (or one not in the list), the first (or the last). Only stops [from, to) of the
  // ones drawn (one part of the window), and only the ones `ok` takes, if given. 0 if there is none.
  int next_stop(int current, bool back, size_t from = 0, size_t to = (size_t)-1,
                const std::function<bool(int)>& ok = nullptr) const;
  // Where a stop was drawn, whole (not clipped). nullptr if it was not drawn.
  const Zone* stop(int id) const;

 private:
  std::vector<Zone> list_;
  std::vector<Zone> stops_;
};

// How much to move a scroll offset (positive: further down) so that `r` shows inside `view`, with
// `margin` to spare. 0 if it already shows.
float scroll_to_show(const Rect& r, const Rect& view, float margin);

// When a tooltip shows: after the mouse rests `delay_ms` on the same zone, until it leaves it; a click hides
// it until the mouse goes to another zone (as Windows does). The program feeds it the zone under the mouse
// (on every move and on a timer) and repaints when update() says what shows changed.
class TipTimer {
 public:
  explicit TipTimer(uint32_t delay_ms = 600) : delay_(delay_ms) {}
  bool update(int zone, uint32_t now_ms);
  // A click: the tip goes. true if one was showing.
  bool hide();
  // The zone whose tip shows; 0: none.
  int shown() const { return shown_ ? zone_ : 0; }

 private:
  uint32_t delay_, since_ = 0;
  int zone_ = 0;
  bool shown_ = false, blocked_ = false;
};

// What drawing a frame needs: where, with which colors, where to record the zones, which one is under the
// mouse and which one the mouse is pressing, and how widgets look (null = default_skin()).
struct Gui {
  Canvas& cv;
  const Theme& th;
  Zones& zones;
  int hover = 0;
  const Skin* skin = nullptr;
  int pressed = 0;
  int focus = 0;  // the stop that has the keyboard (Tab): a button draws a ring around it

  // A button's zone, also a Tab stop; with the keyboard on it, the ring around it.
  void button_zone(const Rect& r, int zone);

  const Skin& sk() const { return skin ? *skin : default_skin(); }

  Ink ink(Color c, float op = 1.0f) const { return Ink{c, op, th.text_lut}; }

  // Text in a line box starting at `top`. Returns the width.
  float text(const TextStyle& s, float x, float top, std::string_view t, Color c, float op = 1.0f);
  // ASCII text in uppercase with extra spacing between letters. Returns the width.
  float tracked(const TextStyle& s, float x, float top, std::string_view t, float spacing, Color c);

  void hline(int x, int y, int w, Color c) { cv.fill_rect(Rect{x, y, w, 1}, c); }
  void vline(int x, int y, int h, Color c) { cv.fill_rect(Rect{x, y, 1, h}, c); }

  // An icon (a character of an icon font) centered in a box.
  void icon_centered(uint32_t cp, const TextStyle& s, const Rect& box, Color c, float op = 1.0f);
  // An icon in a 1em x 1em box with its top-left corner at (x, y).
  void icon(uint32_t cp, const TextStyle& s, float x, float y, Color c, float op = 1.0f);

  // Options "a / b / c": the chosen one in accent and underlined. If `align_right`, `x` is the right edge.
  // Each option leaves zone zone_base + i. Returns the total width. The ones in `off` (bit i = option i)
  // are grayed out with no zone: they cannot be chosen.
  float modes(const TextStyle& s, float x, float baseline, const std::vector<std::string>& items, int active,
              bool align_right, int zone_base, uint32_t off = 0);

  // Text field at (x, top) with width w, with its zone.
  void field(TextEdit& f, int zone, float x, float top, float w, bool focused, bool caret_on);

  // Right-aligned text button at (right, top): "✓ text ⟳". `lead` (in accent) and `trail`
  // (in gray) are optional icons (0 = no icon). With `zone` 0 it is just a label: not clickable.
  // With `color`, the text always uses that color (for example, the error one). Returns the width.
  float action(const TextStyle& label, const TextStyle& icons, float right, float top, std::string_view t,
               uint32_t lead, uint32_t trail, int zone, const Color* color = nullptr);

  // Progress bar (p from 0 to 1).
  void progress(float x, float y, float w, float h, float p);

  // --- Widgets painted by the skin ---

  // A push button. zone 0 = disabled. `on`: a toggle that is on (drawn pushed in).
  void button(const Rect& r, std::string_view label, const TextStyle& st, int zone, bool on = false);
  int button_width(std::string_view label, const TextStyle& st) const;
  // A push button with a picture (16x16, say) in its middle in place of a label; disabled (zone 0), the
  // picture is faded. Pair it with a tooltip that says what it does.
  void image_button(const Rect& r, const Image& img, int zone, bool on = false);
  // A tooltip: `text` in a small box just under the mouse at (x, y), moved to stay inside `bounds` (the
  // window). Draw it last, over everything. When, is TipTimer's business.
  void tooltip(int x, int y, std::string_view text, const TextStyle& st, const Rect& bounds);
  // A text field in its box; *fx, *fy get where its text starts (for the mouse).
  void field_box(TextEdit& f, int zone, const Rect& box, bool focused, bool caret_on, float* fx, float* fy);
  // A check box at (x, y), sk().checkbox_size() square. The caller adds the zone (usually with its label).
  void checkbox(int x, int y, bool on);
  // A combo box showing `text`; its zone opens the list (which the program draws with popup() and row()).
  void combo(const Rect& r, std::string_view text, const TextStyle& st, Color text_color, int zone, bool open);
  // A dialog with a title and a close button (close_zone). Returns its title bar.
  Rect window(const Rect& r, std::string_view title, const TextStyle& st, int close_zone);
  // Tabs above a page: the page fills `r` below the tabs. Tab i leaves zone zone_base + i. Returns the page.
  Rect tabs(const Rect& r, const std::vector<std::string>& labels, int active, const TextStyle& st,
            const TextStyle& st_active, int zone_base);
  Rect popup(const Rect& r) { return sk().popup(*this, r); }
  // A list row's background for its state (zone: under the mouse = hot). Returns the color for its text.
  Color row(const Rect& r, int zone, bool selected, bool current = false);
  // A scroll bar in `track` for a list `total` high shown `view` high, scrolled `scroll`.
  void scrollbar(const Rect& track, float total, float view, float scroll);
  void raised(const Rect& r) { sk().raised(*this, r); }
  void sunken(const Rect& r, Color fill) { sk().sunken(*this, r, fill); }
  void strip(const Rect& r, bool line_below) { sk().strip(*this, r, line_below); }
  void separator(int x, int y, int w) { sk().separator(*this, x, y, w); }
  void group_frame(const Rect& r, int gap_x0, int gap_x1) { sk().group_frame(*this, r, gap_x0, gap_x1); }
  void tree_guide(int x, int y, int h) { sk().tree_guide(*this, x, y, h); }
};
