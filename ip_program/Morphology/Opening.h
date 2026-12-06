#pragma once

#include "Structural_Element.h"

namespace task3 {

// The output covers the original canvas. The input is zero outside that canvas.
Mask opening(const Mask& input, const Element& element);

}  // namespace task3
