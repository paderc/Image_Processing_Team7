#pragma once

#include "Structural_Element.h"

#include <cstddef>

namespace task3 {

Mask to_grayscale(Mask input);
Mask to_binary_mask(const Mask& input, bool white_foreground);
std::size_t restore_mask_polarity(Mask& mask, bool white_foreground);

}  // namespace task3
