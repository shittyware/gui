#pragma once
// Editable text field (one or more lines), drawn by us.
// Uses the same engine as conversations (rich_text), so caret, selection and line
// breaking behave the same everywhere.
#include <string>
#include <vector>

#include "gui/keys.h"
#include "gui/rich_text.h"

enum class EditAction {
  None,
  Changed,      // the text changed
  Moved,        // only the caret or the selection moved
  Submit,       // Enter (in the prompt: send the request)
  Cancel,       // Esc
  Copy,         // the caller puts selected_text() on the clipboard
  Cut,          // same, and the text is already deleted
  PasteRequest, // the caller requests the clipboard and then calls paste()
  HistoryPrev,  // up arrow on the first line (prompt history)
  HistoryNext,  // down arrow on the last line
};

class TextEdit {
 public:
  TextStyle style;
  InkRole role = InkRole::Text;
  bool wrap = true;        // false: one line with horizontal scroll; Enter submits
  bool multiline = true;   // Shift+Enter inserts a line break
  int max_lines = 6;       // with wrap: grows up to this and then scrolls
  std::string placeholder;
  std::string ghost;       // in gray after the text, while focused (a suggestion: whoever uses it accepts it)

  // Shows a dot per character (a password, a key). Copy and cut give nothing. Call relayout_now() after
  // changing it.
  bool masked = false;
  void relayout_now() { relayout(); }

  void set_text(const std::string& utf8);  // clears the undo history
  const std::string& text() const { return text_; }
  bool empty() const { return text_.empty(); }

  // Available width: call it before drawing or sending mouse events.
  void set_width(float w);
  float width() const { return width_; }
  // Visible height (between 1 and max_lines lines).
  float height() const;

  void draw(Canvas& cv, float x, float y, const Theme& th, bool focused, bool caret_on) const;

  // Input. Mouse coordinates are relative to the (x, y) it was drawn at.
  EditAction key(int key, int mods);
  EditAction input_char(uint32_t cp);
  EditAction paste(const std::string& utf8);
  void mouse_down(float lx, float ly, int clicks, bool shift);
  void mouse_drag(float lx, float ly);
  void select_all();
  // Selects characters (code points) [from, to): the caret ends at `to`.
  void select_range(int from, int to);

  bool has_selection() const { return caret_ != anchor_; }
  std::string selected_text() const;
  int caret() const { return caret_; }
  bool caret_at_end() const { return caret_ == lay_.chars(); }
  // Caret line / line count (for the prompt history).
  int caret_line() const;
  int line_count() const { return (int)lay_.lines.size(); }

 private:
  void relayout();
  void replace(int a, int b, const std::string& s, int kind);
  void move_to(int pos, bool extend);
  void ensure_visible();
  void push_undo(int kind);
  int line_move(int dir);  // position one line up/down, keeping the "preferred" x

  std::string text_;
  RichText rich_;
  RichLayout lay_;
  float width_ = 100;
  int caret_ = 0, anchor_ = 0;
  float pref_x_ = -1;           // x to keep when moving up/down
  float scroll_x_ = 0, scroll_y_ = 0;
  int drag_mode_ = 0;           // 1 = letters, 2 = words, 3 = lines
  int drag_a_ = 0, drag_b_ = 0; // word/line where the drag started

  struct Snapshot {
    std::string text;
    int caret, anchor;
  };
  std::vector<Snapshot> undo_, redo_;
  int last_kind_ = 0;  // for grouping: 1 = typing letters, 2 = deleting, 0 = other
};
