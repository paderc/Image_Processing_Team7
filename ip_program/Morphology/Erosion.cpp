#include "Erosion.h"
#include "Morphology_Detail.h"

namespace task3 {

Mask erode(const Mask& input, const Element& element) {
    morphology_detail::validate_mask(input);
    morphology_detail::validate_element(element);
    return morphology_detail::transform<false>(input, element, input.width(), input.height());
}

}  // namespace task3
