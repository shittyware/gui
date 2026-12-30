#pragma once
#include "gui/canvas.h"

// An image stuck on top of everything on the desktop (song lyrics, for example): per-pixel
// transparency, never takes focus, not in the taskbar, and clicks go through to what is below. Runs on
// the same thread as window_run. Windows only (2000 and later); on Linux overlay_show returns false.

// Shows `img` (RGBA, straight alpha) with its top-left corner at screen (x, y). If it is already
// visible, it is replaced (and moved).
bool overlay_show(const Image& img, int x, int y);
void overlay_hide();
bool overlay_visible();

// Work area of the primary monitor (the screen minus the taskbar). On Linux, the whole screen if a
// window is open; otherwise 1920 x 1080.
Rect screen_work_area();

// The same thing drawn on black and on white gives each pixel's color and transparency: that is how the
// overlay image is built from what Canvas draws (Canvas has no alpha). Both must be the same size.
Image image_from_black_white(const Canvas& on_black, const Canvas& on_white);
