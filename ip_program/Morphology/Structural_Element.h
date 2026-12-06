#pragma once

#include "../CImg.h"

#include <string_view>
#include <vector>

namespace task3 {

// A two-dimensional, single-channel image with 1 for foreground and 0 for background.
using Mask = cimg_library::CImg<unsigned char>;

struct Offset {
    int x;
    int y;
};

using Element = std::vector<Offset>;

struct HitMissElement {
    Element foreground;
    Element background;
    // Offsets omitted from both lists are inactive.
};

Element make_element(std::string_view name);

}  // namespace task3
