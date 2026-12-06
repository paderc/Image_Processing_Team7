#pragma once

#include "Structural_Element.h"

#include <cstddef>

namespace task3 {

struct Component {
    Mask mask;
    std::size_t iterations;
    std::size_t pixels;
};

// Frontier layers reproduce the constrained dilations of M3 until equality.
Component connected_component(const Mask& input, Offset seed, const Element& element);

}  // namespace task3
