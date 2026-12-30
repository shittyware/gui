#pragma once
#include <cstddef>

#include "gui/canvas.h"

// Decodes PNG or JPEG from memory. Empty image on failure.
Image image_decode(const unsigned char* data, size_t size);

// Shrinks (or enlarges) with area averaging: looks good when scaling down a lot, like a 1024 logo to 20.
Image image_scale(const Image& src, int w, int h);

// Fake cover for the showcase: dark gradient with noise, until there are real covers.
Image image_placeholder_cover(int size);
