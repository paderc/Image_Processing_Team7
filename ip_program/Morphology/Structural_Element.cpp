#include "Structural_Element.h"

#include <stdexcept>

namespace task3 {

Element make_element(std::string_view name) {
    if (name == "square") {
        return {{-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {0, 0}, {1, 0},
                {-1, 1}, {0, 1}, {1, 1}};
    }
    if (name == "cross") {
        return {{0, -1}, {-1, 0}, {0, 0}, {1, 0}, {0, 1}};
    }
    if (name == "horizontal") {
        return {{-1, 0}, {0, 0}, {1, 0}};
    }
    if (name == "vertical") {
        return {{0, -1}, {0, 0}, {0, 1}};
    }
    throw std::invalid_argument("Unknown structural element. Use square, cross, horizontal or vertical.");
}

}  // namespace task3
