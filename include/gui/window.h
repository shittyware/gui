#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "gui/canvas.h"
#include "gui/keys.h"

// Window with the system's native frame (title, minimize, maximize, close); the program draws inside.
// On Windows 10 and later it can also go without the title bar (WindowSpec::own_title).
// One implementation per system: window_win32.cpp (95 and later) and window_x11.cpp (Linux, BSD). On
// Linux libX11 is loaded only when the window opens: a program that opens none works without a desktop.

struct WinEvent {
  enum Type {
    MouseMove, MouseDown, MouseUp, MouseLeave, Wheel,
    KeyDown,     // special key or shortcut (key + mods)
    Char,        // typed character, already composed (accents, ñ): cp
    Paste,       // clipboard text requested with clipboard_request() arrived: text
    Timer,       // tick of the window_set_timer timer
    Idle,        // window_set_idle is on and there are no pending events: do a bit of work
    FocusLost,
    Resize,
    Wake,        // another thread called window_wake()
    ThumbButton, // click on a taskbar thumbnail button: its id in `button`
    HotButtonDown, // the window_set_hot_button button, pressed (even if the window is not in front)
    HotButtonUp,   // and released
    Io,          // a socket given to window_watch_socket may be ready: check them all, without waiting
    Resolved,    // a window_resolve lookup finished: its id in `button`, the IPv4 address in `text` ("" if it failed)
  } type = MouseMove;
  int x = 0, y = 0;   // mouse position, in window pixels
  int button = 0;     // 1 = left, 3 = right
  int mods = 0;
  int key = KEY_NONE;
  uint32_t cp = 0;
  float wheel = 0;    // notches: positive = up
  float wheel_x = 0;  // sideways notches (a tilting wheel, a touchpad): positive = right
  int w = 0, h = 0;   // new size (Resize)
  std::string text;   // Paste
};

// With the program's own title bar (WindowSpec::own_title), what each point is: the inside, the strip that
// drags the window (double click: maximize), or the maximize button (Windows 11 shows its layouts there).
enum WindowHit { HIT_CLIENT, HIT_TITLE, HIT_MAXIMIZE };

enum MouseCursor { CURSOR_ARROW, CURSOR_IBEAM, CURSOR_HAND, CURSOR_SIZE_WE };  // SIZE_WE: a splitter

class WindowHandler {
 public:
  virtual ~WindowHandler() = default;
  virtual void on_event(const WinEvent& e) = 0;
  // Draws the whole frame for the given size and returns the buffer to show.
  virtual const Canvas& on_paint(int w, int h) = 0;
  virtual WindowHit on_hit(int x, int y) { (void)x, (void)y; return HIT_CLIENT; }
};

// Where the window is: the outer rectangle (with the frame) when not maximized, and whether it is.
// On Windows, in GetWindowPlacement coordinates. w = 0: unknown.
struct WindowPlace {
  int x = 0, y = 0, w = 0, h = 0;
  bool maximized = false;
};

struct WindowSpec {
  int w = 800, h = 600;        // the inner area (the system frame is extra)
  int min_w = 0, min_h = 0;    // minimum size of the inner area
  std::string title;           // UTF-8
  std::string app_id = "gui";  // window class: WM_CLASS on X11, the Win32 class
  // Without the system title bar: the program draws up to the top, with its own buttons, and says in on_hit
  // where to drag from. Windows 10 and later only (window_own_title() says whether it took effect).
  bool own_title = false;
  WindowPlace place;           // where it was last time (w = 0: centered, w x h). Windows only
  bool minimized = false;      // open minimized (in the taskbar), without stealing focus
  // The window's icon, RGBA (empty: none). On Linux; Windows takes the exe's icon resource 1.
  Image icon;
};

// Opens the window and processes events until it closes. Returns the exit code; on Linux, 1
// if there is no display or no libX11 (`error` says which).
int window_run(WindowHandler* handler, const WindowSpec& spec, std::string* error = nullptr);

// Where the window is; after closing, where it was when it closed. On Linux, w = 0.
WindowPlace window_place();
void window_invalidate();       // ask for a redraw
// Paints what was invalidated now, if anything was. Windows hands out WM_PAINT (and WM_TIMER) only when no
// other message waits: a steady stream of messages (a socket's, on 9x) can hold them back for a long time.
void window_paint_now();
// Just a piece: if nothing else asked for a redraw, window_paint_rect() reports it in on_paint.
void window_invalidate_rect(int x, int y, int w, int h);
// During on_paint: what needs redrawing. w = 0: everything.
void window_paint_rect(int* x, int* y, int* w, int* h);
void window_close();
bool window_own_title();        // it has no system title bar
void window_minimize();
void window_toggle_maximize();
bool window_maximized();
// Brings the window to the front (and restores it if minimized).
void window_raise();
// The system dialog to pick a folder, opened at `start` (UTF-8). true if one was picked
// (`out`). On Linux there is none: returns false.
bool window_pick_folder(const std::string& title, const std::string& start, std::string* out);
// Asks the system for a dark title bar (Windows 10 1809+, GNOME/GTK). Does nothing on XP.
void window_set_dark(bool dark);
// Title bar colors (0xRRGGBB): background, text and border. Windows 11 only; does nothing on Windows 10,
// XP and Linux.
void window_set_title_colors(uint32_t bg, uint32_t text, uint32_t border);
void window_set_cursor(MouseCursor c);
// Buttons on the window's taskbar thumbnail (like Winamp's): Windows 7 and later; does nothing on
// XP, Vista and Linux. Each icon is RGBA, window_thumb_icon_size() on a side. The first call fixes
// how many buttons there are; later calls can change their icons, not the count.
struct ThumbButton {
  int id = 0;
  Image icon;
  std::string tip;  // UTF-8
};
void window_set_thumb_buttons(const std::vector<ThumbButton>& buttons);
// A mouse button that reports even when the window is not in front (for "hold to talk"):
// 0 = none, 8 = back and 9 = forward (the side ones), 2 = the wheel. While assigned, the button does
// nothing in other programs. HotButtonDown / HotButtonUp arrive. NT and X11 only.
void window_set_hot_button(int button);
int window_thumb_icon_size();
// Periodic timer (one timer per window). 0 turns it off.
void window_set_timer(int ms);
// While on, the window does not sleep between events: whenever its queue is empty it sends an Idle event, so a
// long job runs at full speed (a timer is too coarse for that: on Windows 9x it does not go below ~55 ms).
// Input and painting still come first. Turn it off when the work is done, or the program uses a whole CPU.
void window_set_idle(bool on);
// Network without threads: the window also waits for the program's sockets. A watched (non-blocking) socket
// sends an Io event when it may be readable, closed or connected, and also writable if `write`; the program
// then checks its sockets without waiting. Windows: WSAAsyncSelect (Winsock 1.1, so 9x too); X11: the socket
// joins the select() that waits for X events. The program starts Winsock itself (WSAStartup).
void window_watch_socket(uintptr_t sock, bool write);
void window_unwatch_socket(uintptr_t sock);
// Looks up a host name (IPv4) without freezing the window; a Resolved event arrives with the returned id.
// Windows: WSAAsyncGetHostByName (98 has no getaddrinfo). X11: getaddrinfo, which blocks (usually milliseconds).
// Returns 0 if the lookup could not even start.
int window_resolve(const std::string& host);
// Wakes the window loop from another thread: a Wake event arrives on the window thread.
// It is the only function of this interface that may be called from another thread.
void window_wake();

// Clipboard. Copying is immediate; pasting arrives later as a Paste event
// (on X11 the other program sends the text, and it may take a while).
void clipboard_set(const std::string& utf8);
void clipboard_request();

// Opens an external link in the browser.
void open_url(const std::string& url);

