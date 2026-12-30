#pragma once
#include <cstdint>

#include "gui/canvas.h"

// Color roles the widgets draw with. The values come from the program.
// Each program defines its own palette.
struct Theme {
  const char* name;
  Color bg;          // content background
  Color sidebar;     // left column and title bar
  Color hover;       // button hover, empty progress bar
  Color line;        // 1 px borders
  Color text;        // main text
  Color text2;       // secondary text
  Color accent;      // active links, progress
  Color close_bg;    // close button hover
  Color close_fg;
  Color error;
  Color selection;   // selected text background
  Color bar_bg;      // playback bar
  Color bar_fg;
  Color bar_line;
  Color disc_line;   // border of the CD in the bar
  Color accent_bg;   // background of what is highlighted in accent (the chosen option)
  Color accent_fg;   // text on accent_bg
  Color on_accent;   // text and icons on the solid accent (buttons)
  Color raised;      // boxes on the background: bubbles, the chat field
  uint8_t text_lut[256];  // text coverage correction ("gamma"), different in light and dark
};

