#pragma once

#include "Structural_Element.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace task3 {

namespace morphology_detail {

using Coordinate = std::int64_t;

inline void validate_mask(const Mask& input) {
    if (input.is_empty() || input.depth() != 1 || input.spectrum() != 1) {
        throw std::invalid_argument("Morphology needs a nonempty two-dimensional binary mask.");
    }
    if (std::any_of(input.data(), input.data() + input.size(),
                    [](unsigned char pixel) { return pixel > 1; })) {
        throw std::invalid_argument("Binary mask pixels must be 0 or 1.");
    }
}

inline void validate_element(const Element& element) {
    if (element.empty()) {
        throw std::invalid_argument("The structural element must have an active offset.");
    }
}

inline bool sample(const Mask& input, Coordinate x, Coordinate y) {
    return x >= 0 && y >= 0 && x < input.width() && y < input.height() &&
           input(static_cast<int>(x), static_cast<int>(y)) != 0;
}

template<bool Dilation>
bool probe(const Mask& input, const Element& element, Coordinate x, Coordinate y) {
    constexpr Coordinate direction = Dilation ? -1 : 1;
    for (const Offset& offset : element) {
        if (sample(input, x + direction * offset.x, y + direction * offset.y) == Dilation) {
            return Dilation;
        }
    }
    return !Dilation;
}

template<bool Dilation>
Mask transform(const Mask& input, const Element& element, int width, int height,
               Coordinate left = 0, Coordinate top = 0) {
    Mask output(width, height);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            output(x, y) = probe<Dilation>(input, element, left + x, top + y);
        }
    }
    return output;
}

}  // namespace morphology_detail

}  // namespace task3
