#pragma once

#include <optional>
#include <vector>

#include "../CImg.h"

namespace task3 {

struct Seed {
    int x;
    int y;
};

enum class GrowCriterion { Seed, Local, Mean };

struct GrowOptions {
    int tolerance = 15;
    int connectivity = 4;
    GrowCriterion criterion = GrowCriterion::Seed;
    std::optional<int> merge_tolerance;
};

using LabelImage = cimg_library::CImg<unsigned int>;

// Seeds use (x, y) from the upper left. Labels follow seed order starting at 1.
// Label 0 indicates unassigned pixels. Seeds are reserved before the first expansion.
LabelImage region_grow(const cimg_library::CImg<unsigned char>& gray,
                       const std::vector<Seed>& seeds, const GrowOptions& options = {});

} // namespace task3
