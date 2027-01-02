#pragma once
// How the widgets look, apart from what they do. A widget of Gui (widgets.h) works out its state (under the
// mouse, pushed, on, disabled), leaves its zone and asks the Skin to paint it. Programs that want another look
// (SHITTY's Windows 95, say) derive from Skin and override what they need; the base class paints a flat look
// with the Theme's colors.
//
// Every method gets the Gui of the frame: its canvas, its theme and its text drawing.
#include <string_view>

#include "gui/canvas.h"
#include "gui/text.h"

struct Gui;

// A widget's state, as bits.
enum WidgetFlags : int {
  W_HOT = 1,       // under the mouse
  W_DOWN = 2,      // pushed: the mouse is pressing it, or a toggle that is on
  W_OFF = 4,       // disabled
  W_FOCUS = 8,     // has the keys
  W_SELECTED = 16, // a list row that is chosen (strong)
  W_CURRENT = 32,  // a list row that is the one in use (mild, a mark beside it)
  W_OPEN = 64,     // a combo box with its list showing
};

class Skin {
 public:
  virtual ~Skin() = default;

  // Room around a button's label: width = text + 2 * button_pad().
  virtual int button_pad() const;
  virtual int checkbox_size() const;

  // A push button with its label centered.
  virtual void button(Gui& g, const Rect& r, std::string_view label, const TextStyle& st, int flags) const;
  // Surfaces: raised (a badge, a window, a thumb) and sunken (a field, a list), filled with `fill`.
  virtual void raised(Gui& g, const Rect& r) const;
  virtual void sunken(Gui& g, const Rect& r, Color fill) const;
  // A text field's box (the text is drawn by Gui).
  virtual void field_frame(Gui& g, const Rect& r, int flags) const;
  // A light bar across a box (a title, a footer), with a line under or over it.
  virtual void strip(Gui& g, const Rect& r, bool line_below) const;
  // A horizontal separator across w pixels.
  virtual void separator(Gui& g, int x, int y, int w) const;
  // A group's frame: its top line goes through r.y and is broken from gap_x0 to gap_x1 (where the title is).
  virtual void group_frame(Gui& g, const Rect& r, int gap_x0, int gap_x1) const;
  // A dialog: its frame and its title bar (with the title). Returns the title bar's rectangle.
  virtual Rect window(Gui& g, const Rect& r, std::string_view title, const TextStyle& st) const;
  // The close button at the right of that title bar (W_HOT, W_DOWN).
  virtual void window_close(Gui& g, const Rect& r, const TextStyle& st, int flags) const;
  // A tab, and the page under the tabs. The active tab is joined to the page (page_y: the page's top).
  virtual void tab_page(Gui& g, const Rect& page) const;
  virtual void tab(Gui& g, const Rect& r, std::string_view label, const TextStyle& st, bool active, int page_y) const;
  virtual void checkbox(Gui& g, int x, int y, bool on, int flags) const;
  // A combo box: its text and the arrow that opens it.
  virtual void combo(Gui& g, const Rect& r, std::string_view text, const TextStyle& st, Color text_color,
                     int flags) const;
  // A list that opens over the rest (a combo's). Returns the inside, where the rows go.
  virtual Rect popup(Gui& g, const Rect& r) const;
  // A list row's background (W_HOT, W_SELECTED, W_CURRENT). Returns the color for its text.
  virtual Color row(Gui& g, const Rect& r, int flags) const;
  // The dotted guide of a tree, x fixed, from y down h pixels.
  virtual void tree_guide(Gui& g, int x, int y, int h) const;
  virtual void scrollbar(Gui& g, const Rect& track, const Rect& thumb) const;
  // A tooltip's box with its text (one line), the box already placed and sized by Gui::tooltip.
  virtual void tooltip(Gui& g, const Rect& box, std::string_view text, const TextStyle& st) const;
  // Room around a tooltip's text, on each side.
  virtual int tooltip_pad() const;
};

// The flat look, for a Gui that names no skin.
const Skin& default_skin();
