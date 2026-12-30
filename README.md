# gui

A small C++17 widget library that draws everything itself on a pixel canvas: TrueType text, editable text fields, buttons, option switches and progress bars. It brings its own window too (Win32 and X11), so a program needs nothing else to put a window on screen.

![gui-demo, the field page](docs/demo.png)

- **Windows 98, XP and newer:** `gui.dll`. It imports only from `kernel32`, `msvcrt`, `user32`, `gdi32` and `shell32`, and the newer Windows calls are looked up at run time, so the same DLL runs from Windows 98 to Windows 11.
- **Linux:** `libgui.so`. It uses the system's libstdc++, the same one the program uses. It does not link libX11: it loads it only when a window opens, so a console program that uses the library to draw to an image runs on a machine without a display.

## Contents

- [What it offers](#what-it-offers)
  - [Canvas](#canvas)
  - [Fonts and text](#fonts-and-text)
  - [Rich text](#rich-text)
  - [Images](#images)
  - [Text field](#text-field)
  - [Widgets](#widgets)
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

`RichText` is text in runs (style, color role, link). `layout_rich` breaks it into lines for a width (with an indent if wanted), and `draw_rich` draws it with a selection and a hovered link. The layout gives the character at a point, the caret position, word and paragraph ranges for double and triple clicks, and the selected text.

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

`window_run(handler, spec)` opens the window and returns when it closes. The handler paints the canvas (`on_paint`) and gets the events: mouse, wheel, keys, characters, paste, timer, resize and focus. Also:

- invalidate the whole window or a rectangle, a timer, `window_wake` from another thread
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

- **Widgets an IDE needs:** a menu bar, scroll bars, splitters between panels, a list with selection and a code editor.
- **Windows 3.1 (16 bits).** The idea is to use this library for an AI IDE that runs on real Windows 3.1. The minimum would be Windows for Workgroups 3.11 in 386 enhanced mode, for Microsoft's TCP/IP. That needs a rewrite:
  - Compiler: Open Watcom 2.0, "large" memory model, which does not understand C++17. The code would have to be a plain C++ that builds the same with Open Watcom, MinGW and gcc: no heavy STL, no exceptions or RTTI, its own string and arrays.
  - Drawing: in 16 bits a full-screen canvas and embedded TrueType fonts do not fit. It needs a "painter" layer (rectangle, line, text, measure text, copy image) with a GDI version for Windows 3.1 and the current canvas for XP and Linux.
  - Memory: in 16 bits no block goes over 64 KB, so the code editor keeps the text in pieces.
  - Network: Winsock 1.1. HTTPS inside a 16-bit program is expensive; it will probably need a proxy on the local network or a local LLM over HTTP.

## Licenses

- The library: MIT, see [LICENSE](LICENSE).
- stb_truetype, stb_image and stb_image_write (public domain or MIT), in `third_party/stb`.
- The demo's fonts, in `demo/fonts` with their licenses: Nunito and IBM Plex Mono (SIL Open Font License 1.1) and a subset of Material Symbols (Apache License 2.0).
