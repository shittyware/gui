#pragma once
#include <string>

#include "gui/window.h"

// A small window apart from the main one, borderless with rounded corners (the desktop widget).
// Runs on the same thread as window_run and opens once the main window is open. It is not in the
// taskbar and never steals focus. Windows only (2000 and later); on Linux and 9x
// popup_open returns false.

enum class PopupLayer {
  Desktop,  // at the bottom, behind every window
  Top,      // always on top
};

struct PopupSpec {
  int w = 380, h = 60;
  int x = 0, y = 0;
  bool has_pos = false;  // false: bottom right of the work area
  float radius = 16;     // corners
  PopupLayer layer = PopupLayer::Desktop;
  std::string app_id = "gui-popup";
};

// Receives MouseMove, MouseDown, MouseUp, MouseLeave and Wheel. on_paint draws the whole popup.
bool popup_open(WindowHandler* handler, const PopupSpec& spec);
void popup_close();
bool popup_is_open();
void popup_invalidate();
void popup_set_layer(PopupLayer layer);
void popup_set_cursor(MouseCursor c);
// From a MouseDown: the popup follows the mouse until the button is released.
void popup_begin_drag();
// Where it is (screen). false if it is not open.
bool popup_pos(int* x, int* y);
