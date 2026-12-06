#include "Connected_Component.h"
#include "Morphology_Detail.h"

#include <algorithm>
#include <deque>
#include <stdexcept>

namespace task3 {

Component connected_component(const Mask& input, Offset seed, const Element& element) {
    using namespace morphology_detail;
    validate_mask(input);
    if (seed.x < 0 || seed.y < 0 || seed.x >= input.width() || seed.y >= input.height()) {
        throw std::invalid_argument("The seed lies outside the image.");
    }
    if (std::none_of(element.begin(), element.end(), [](const Offset& offset) {
            return offset.x == 0 && offset.y == 0;
        })) {
        throw std::invalid_argument("Connected component growth requires an active origin in the structural element.");
    }

    const bool seed_is_foreground = input(seed.x, seed.y) != 0;
    Component result{Mask(input.width(), input.height(), 1, 1, 0), 0, 0};
    result.mask(seed.x, seed.y) = seed_is_foreground;
    result.pixels = seed_is_foreground;
    std::deque<Offset> frontier{seed};
    while (!frontier.empty()) {
        const std::size_t layer_size = frontier.size();
        for (std::size_t i = 0; i < layer_size; ++i) {
            const Offset current = frontier.front();
            frontier.pop_front();
            for (const Offset& offset : element) {
                const Coordinate x = Coordinate{current.x} + offset.x;
                const Coordinate y = Coordinate{current.y} + offset.y;
                if (!sample(input, x, y)) {
                    continue;
                }
                const Offset neighbor{static_cast<int>(x), static_cast<int>(y)};
                auto& visited = result.mask(neighbor.x, neighbor.y);
                if (!visited) {
                    visited = 1;
                    ++result.pixels;
                    frontier.push_back(neighbor);
                }
            }
        }
        ++result.iterations;
    }
    if (!seed_is_foreground && result.pixels == 0) {
        // The first dilation drops the background seed. One more step confirms the empty fixed point.
        ++result.iterations;
    }

    return result;
}

}  // namespace task3
