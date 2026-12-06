#include "Opening.h"
#include "Morphology_Detail.h"

namespace task3 {

Mask opening(const Mask& input, const Element& element) {
    using namespace morphology_detail;
    validate_mask(input);
    validate_element(element);

    // Every erosion match contains this sample. Its offset determines the erosion's full support.
    const Coordinate anchor_x = element.front().x;
    const Coordinate anchor_y = element.front().y;
    const Mask eroded = transform<false>(input, element, input.width(), input.height(), -anchor_x, -anchor_y);
    return transform<true>(eroded, element, input.width(), input.height(), anchor_x, anchor_y);
}

}  // namespace task3
