#include "Hit_Or_Miss.h"
#include "Morphology_Detail.h"

#include <algorithm>

namespace task3 {

HitMissElement corner_element() {
    // Top-left corner with inactive top-right and bottom-left pixels.
    return {{{0, 0}, {1, 0}, {0, 1}, {1, 1}}, {{-1, -1}, {0, -1}, {-1, 0}}};
}

Mask hit_miss(const Mask& input, const HitMissElement& element) {
    using namespace morphology_detail;
    validate_mask(input);

    Mask output(input.width(), input.height());
    for (int y = 0; y < input.height(); ++y) {
        for (int x = 0; x < input.width(); ++x) {
            output(x, y) = probe<false>(input, element.foreground, x, y) &&
                std::none_of(element.background.begin(), element.background.end(), [&](const Offset& offset) {
                    return sample(input, Coordinate{x} + offset.x, Coordinate{y} + offset.y);
                });
        }
    }
    return output;
}

}  // namespace task3
