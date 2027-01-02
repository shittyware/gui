# gui

A small C++17 widget library that draws everything itself on a pixel canvas: TrueType text, editable text fields, buttons, option switches, tabs, lists, scroll bars and progress bars. It brings its own window too (Win32 and X11), so a program needs nothing else to put a window on screen.

![gui-demo, the field page](docs/demo.png)

- **Windows 95, 98, XP and newer:** `gui.dll`. It imports only functions that exist on Windows 98, from `kernel32`, `msvcrt`, `user32`, `gdi32`, `advapi32` and `shell32`. The newer Windows calls are looked up at run time. On NT it uses the Unicode (W) functions, fetched at run time; on 9x, the ANSI (A) ones. So the same DLL runs from Windows 95 to Windows 11.
- **Linux:** `libgui.so`. It uses the system's libstdc++, the same one the program uses. It does not link libX11: it loads it only when a window opens, so a console program that uses the library to draw to an image runs on a machine without a display.

## Contents

- [What it offers](#what-it-offers)
  - [Canvas](#canvas)
  - [Fonts and text](#fonts-and-text)
  - [Rich text](#rich-text)
  - [Images](#images)
  - [Text field](#text-field)
  - [Widgets](#widgets)
  - [Skins](#skins)
  - [Clickable zones](#clickable-zones)
  - [Keyboard: Tab, Space and Enter](#keyboard-tab-space-and-enter)
  - [Colors](#colors)
  - [The window](#the-window)
  - [Desktop popup and overlay (Windows)](#desktop-popup-and-overlay-windows)
- [How it is used](#how-it-is-used)
- [The demo (`gui-demo`)](#the-demo-gui-demo)
- [Building](#building)
- [Not there (yet)](#not-there-yet)
- [Licenses](#licenses)

## What it offers

| Header (`include/gui/`) | What it is |
|---|---|
| `canvas.h` | The pixel canvas. |
| `font.h` | TrueType fonts. |
| `text.h` | Text styles; measuring, drawing and cutting text. |
| `rich_text.h` | Text with formatting and links, line breaking and selection. |
| `image.h` | Images: decode and scale. |
| `textedit.h` | The editable text field. |
| `keys.h` | Keys and modifiers. |
| `theme.h` | Color roles. |
| `widgets.h` | The widgets, the clickable zones and Tab. |
| `skin.h` | How the classic widgets look: a flat default, replaceable by the program. |
| `window.h` | The window: events, timer, cursor, clipboard, links. |
| `popup.h`, `overlay.h` | A small frameless desktop window and an image on top of the desktop (Windows). |
| `win_text.h` | UTF-8 ↔ UTF-16 / ANSI helpers for Windows (9x and NT). |

### Canvas

`Canvas` holds the pixels (`Color` is `0xRRGGBB`) and draws on them:

- `fill_rect`, `fill_round_rect` (one radius, or one per corner), `stroke_round_rect`
- `fill_ring` (a disc or a ring), `draw_image` (with rounded corners and opacity), `draw_disc` (an image as a turning disc)
- `push_clip` / `pop_clip`
- glyph masks for text, with a coverage correction ("gamma") per theme

### Fonts and text

- `Font`: loads a `.ttf` from its bytes (stb_truetype), caches glyphs, and has a fallback font for missing characters. `font_system_fallback` also looks in the system's fonts.
- `TextStyle`: font, size and line height.
- `text_width`, `draw_text`, `baseline_for`, `ch_width`
- `ellipsize` ("C:\Music\Gri…") and `ellipsize_middle` ("C:\Mus…01 - Song.mp3")

### Rich text

`RichText` is text in runs (style, color role, link). `append_color` gives a run a color of its own instead of a role (code colored by language, for example). `layout_rich` breaks it into lines for a width (with an indent if wanted), and `draw_rich` draws it with a selection and a hovered link. The layout gives the character at a point, the caret position, word and paragraph ranges for double and triple clicks, and the selected text.

### Images

`image_decode` (PNG, JPEG and the rest of stb_image), `image_scale`, and `image_placeholder_cover` (a generated stand-in picture). PNGs are written with stb_image_write.

### Text field

`TextEdit` is an editable field of one or several lines:

- caret, selection with the mouse (click, double click for a word, triple click for a line, drag) and with Shift+arrows
- Ctrl+arrows by word, Home and End
- undo and redo (Ctrl+Z / Ctrl+Y), copy, cut and paste
- wrapping, `max_lines` with scrolling, or one line that scrolls sideways
- a placeholder, and a "ghost" suggestion after the text
- it reports what happened (`Changed`, `Submit` on Enter, `Cancel` on Esc, `PasteRequest`, history up/down...) and the program decides what to do

### Widgets

`Gui` draws on a canvas with a theme and records the zones (`widgets.h`):

- `text`, `tracked`: text in a line box; `tracked` in capitals with extra letter spacing
- `icon`, `icon_centered`: a character of an icon font (Material Symbols, for example)
- `hline`, `vline`: 1 px lines
- `modes`: options "a / b / c", the chosen one in the accent color and underlined; some can be turned off
- `field`: a `TextEdit` with its zone
- `action`: a text button "✓ text ⟳", with optional icons before and after
- `button_zone`: the zone of a button the program draws itself, so it also gets Tab and the focus ring
- `progress`: a progress bar

Painted by the skin (see below):

- `button`, `checkbox`, `combo` (a drop-down box; the program draws its list with `popup` and `row`)
- `image_button`: a push button with a picture in place of the label (faded when disabled)
- `tooltip`: a line of text in a small box under the mouse, kept inside the window; drawn last, over
  everything. `TipTimer` says when: after the mouse rests on the same zone for a moment (600 ms), until it
  leaves it; a click hides it until the mouse goes elsewhere. The program feeds it the zone under the mouse
  on every move and on a timer, and repaints when `update()` returns true
- `field_box`: a `TextEdit` inside a framed box
- `tabs`: a row of tabs over a page
- `window`: a frame with a title bar and a close button, for a dialog drawn inside the window
- `row`: a list or tree row (hover, selected, current); `tree_guide` for the dotted lines of a tree
- `scrollbar`: a track and a thumb; the program handles the dragging
- `raised`, `sunken`, `strip`, `separator`, `group_frame`: boxes, bars and lines

### Skins

`Skin` (`skin.h`) is a class with one virtual function per classic widget: button, field frame, tab, check box, combo, popup, row, scroll bar, tooltip, a dialog's title bar and its close button, and the boxes. `Gui::skin` picks one for the frame; without one, `default_skin()` draws them flat with the theme's colors. A program subclasses it for its own look (a Windows 95 look with bevels, for example) without touching the library.

### Clickable zones

Each widget leaves a zone with a number the program chooses. `Zones::hit(x, y)` gives the topmost one under the mouse, and `clip(from, view)` drops the zones that ended up outside a scrolled part, so what cannot be seen cannot be clicked.

### Keyboard: Tab, Space and Enter

`field`, `modes`, `action` and `button_zone` register each one as a Tab stop, in the order they were drawn, even if it ends up outside the view.

- `next_stop(current, back, from, to, filter)` gives the next or the previous one, going round at the ends. `from` and `to`, taken from `stop_count()`, limit it to one part of the window.
- `stop(id)` gives where it was drawn, whole.
- `scroll_to_show(rect, view, margin)` says how much to scroll so it shows.
- With `Gui::focus` on a button, an accent ring is drawn around it.

The program decides what changing stop does (saving a field, for example) and what Space or Enter on a button does (the same as a click).

### Colors

`Theme` holds color roles: background, sidebar, hover, lines, text, secondary text, accent, error, selection, raised boxes and a few more. The program sets the values; the widgets only use the roles.

### The window

`window_run(handler, spec)` opens the window and returns when it closes. The handler paints the canvas (`on_paint`) and gets the events: mouse (`button` 1 is the left one, 3 the right one), wheel, keys, characters, paste, timer, resize and focus. Also:

- invalidate the whole window or a rectangle, a timer, `window_wake` from another thread
- an idle event (`window_set_idle`) to do work in small steps, for programs without threads
- sockets that report through the window (`window_watch_socket`: `WSAAsyncSelect` on Windows, `select()` on X11) and a name lookup that does not block (`window_resolve`), so the network runs on the window's thread
- cursor (arrow, hand, I-beam), clipboard, `open_url`, a folder picker
- dark title bar and title colors, or a title bar drawn by the program (Windows 10 and 11)
- minimize, maximize, raise; the window's place can be saved and restored
- taskbar thumbnail buttons and a global mouse button (Windows)

### Desktop popup and overlay (Windows)

- `popup.h`: a small frameless window with rounded corners, behind all windows or always on top. It does not show in the taskbar or take the focus.
- `overlay.h`: an image with per-pixel transparency on top of the desktop; clicks go through it. `image_from_black_white` builds that image from two drawings on black and on white.

On Linux both return false.

## How it is used

The widgets are drawn every frame. The program keeps its own state (which option is chosen, which field has the focus) and, with the zone under the mouse, knows what was clicked.

```cpp
#include "gui/widgets.h"

enum { Z_GO = 1, Z_FOLDER = 2, Z_MODES = 10 };

Zones zones;   // lives as long as the window
TextEdit folder;

void draw(Canvas& cv, const Theme& th, int hover, int focus) {
  zones.clear();
  Gui g{cv, th, zones, hover, focus};
  g.text(body, 24, 24, "folder:", th.text2);
  g.field(folder, Z_FOLDER, 90, 24, 300, focus == Z_FOLDER, /*caret_on*/ true);
  g.action(mono, icons, 600, 24, "scan", 0, ICON_REFRESH, Z_GO);   // "scan ⟳"
  g.modes(mono, 24, 80, {"whole disk", "a folder"}, mode, false, Z_MODES);
  g.progress(24, 100, 560, 4, 0.54f);
}

// A click at (x, y):
switch (zones.hit(x, y)) {
  case Z_GO: start(); break;
  ...
}

// Tab and Shift+Tab:
focus = zones.next_stop(focus, shift);
```

## The demo (`gui-demo`)

Like a Storybook: every widget in all its states, and the ones that say "try it" really work. The last thing that happened shows at the bottom. It is in [`demo/main.cpp`](demo/main.cpp), with its own fonts in [`demo/fonts`](demo/fonts) (copied next to the program when it is built).

```
gui-demo                    the window
gui-demo --png FOLDER       each page to a PNG
gui-demo --check FOLDER     draws them again and says which changed (exits with 1)
```

Before touching a widget, `--png`; after, `--check`. Pictures on Windows and on Linux differ in a few pixels (rounding): compare each system with its own.

## Building

On its own, with the demo:

```
cmake -S . -B build -G Ninja
cmake --build build                      # gui.dll / libgui.so
cmake --build build --target gui-demo    # the demo, with gui-demo-fonts/ next to it
```

For Windows 98/XP with MinGW (i686), pass the MinGW toolchain file with `-DCMAKE_TOOLCHAIN_FILE=...`.

From another project, as a subfolder:

```cmake
add_subdirectory(gui)
target_link_libraries(my_program PRIVATE gui)
```

On Linux the X11 headers are needed to build (not to run).

## Not there (yet)

- **Widgets an IDE needs:** a menu bar and splitters between panels. A code editor is not part of the library: [SHITTY](https://github.com/shittyware) puts Scintilla on top of it.
- **Windows 3.1.** The plan is Win32s (32-bit programs on Windows 3.1), not a 16-bit rewrite: the same code, without threads.

## Licenses

- The library: MIT, see [LICENSE](LICENSE).
- stb_truetype, stb_image and stb_image_write (public domain or MIT), in `third_party/stb`.
- The demo's fonts, in `demo/fonts` with their licenses: Nunito and IBM Plex Mono (SIL Open Font License 1.1) and a subset of Material Symbols (Apache License 2.0).
