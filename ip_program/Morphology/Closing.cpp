#include "Closing.h"
#include "Morphology_Detail.h"

#include <algorithm>
#include <limits>

namespace task3 {

namespace {

using namespace morphology_detail;

Mask close_sparse(const Mask& input, const Element& element) {
    Mask output(input.width(), input.height());
    for (int y = 0; y < input.height(); ++y) {
        for (int x = 0; x < input.width(); ++x) {
            output(x, y) = std::all_of(element.begin(), element.end(), [&](const Offset& offset) {
                return probe<true>(input, element, Coordinate{x} + offset.x, Coordinate{y} + offset.y);
            });
        }
    }
    return output;
}

}  // namespace

Mask closing(const Mask& input, const Element& element) {
    using namespace morphology_detail;
    validate_mask(input);
    validate_element(element);

    const auto x_extent = std::minmax_element(element.begin(), element.end(), [](const Offset& left, const Offset& right) {
        return left.x < right.x;
    });
    const auto y_extent = std::minmax_element(element.begin(), element.end(), [](const Offset& top, const Offset& bottom) {
        return top.y < bottom.y;
    });
    const Coordinate left = x_extent.first->x;
    const Coordinate top = y_extent.first->y;
    const Coordinate width = input.width() + Coordinate{x_extent.second->x} - left;
    const Coordinate height = input.height() + Coordinate{y_extent.second->y} - top;

    // Guard against allocating a large empty gap for widely separated active offsets.
    constexpr auto max_dimension = (std::numeric_limits<int>::max)();
    if (width > max_dimension || height > max_dimension ||
        width * height / 4 > static_cast<Coordinate>(input.size())) {
        return close_sparse(input, element);
    }

    // Erosion may look outside the canvas, where the first dilation can still be foreground.
    const Mask dilated = transform<true>(input, element, static_cast<int>(width), static_cast<int>(height), left, top);
    return transform<false>(dilated, element, input.width(), input.height(), -left, -top);
}

}  // namespace task3
