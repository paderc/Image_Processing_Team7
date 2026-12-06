#pragma once

#include "Structural_Element.h"

namespace task3 {

HitMissElement corner_element();
Mask hit_miss(const Mask& input, const HitMissElement& element);

}  // namespace task3
