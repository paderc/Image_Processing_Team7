#include "Binary_Mask.h"

#include <stdexcept>

namespace task3 {

Mask to_grayscale(Mask input) {
    if (input.is_empty() || input.depth() != 1 ||
        (input.spectrum() != 1 && input.spectrum() != 3 && input.spectrum() != 4)) {
        throw std::invalid_argument("expected a 2D grayscale or RGB image");
    }
    if (input.spectrum() == 1) {
        return input;
    }

    Mask gray(input.width(), input.height(), 1, 1);
    const auto pixels = gray.size();
    const auto* red = input.data();
    const auto* green = red + pixels;
    const auto* blue = green + pixels;
    for (std::size_t index = 0; index < pixels; ++index) {
        gray[index] = static_cast<unsigned char>(
            (299 * red[index] + 587 * green[index] + 114 * blue[index] + 500) / 1000);
    }
    return gray;
}

Mask to_binary_mask(const Mask& input, bool white_foreground) {
    Mask mask = to_grayscale(input);
    for (auto& pixel : mask) {
        pixel = (pixel >= 128) == white_foreground;
    }
    return mask;
}

std::size_t restore_mask_polarity(Mask& mask, bool white_foreground) {
    std::size_t foreground = 0;
    for (auto& pixel : mask) {
        foreground += pixel != 0;
        pixel = (static_cast<bool>(pixel) == white_foreground) ? 255 : 0;
    }
    return foreground;
}

}  // namespace task3
