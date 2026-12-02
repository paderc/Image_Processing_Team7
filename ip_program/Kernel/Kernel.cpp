#include "Kernel.h"
#include <cmath>
#include <stdexcept>

Kernel::Kernel(int rect_size, int default_val) {

	if (default_val < 0 || default_val > KPoint::vals.size() - 1) throw std::runtime_error("Default must be in allowed range");
	if (rect_size <= 0) throw std::runtime_error("Kernel rect_size must be bigger than 0");

	int min = -(rect_size / 2);
	int max = min + rect_size;

	for (int x = min; x < max; x++) {
		for (int y = min; y < max; y++) {
			points.emplace_back(x, y, default_val);
		}
	}
}

Kernel Kernel::get_kernel_at(int index) {
	switch (index) {
	case 1:
		return Kernel(
			{
				{ 0, 0 , 1 },
				{ 1, 0, 1 }
			}
		);
	case 2:
		return Kernel(
			{
				{ 0, 0, 1 },
				{ 0, 1, 1 }
			}
		);
	case 3:
		return Kernel(3, 1);
	case 4:
		return Kernel(
			{
				{ 0,0,1 },
				{ -1,0,1 },
				{ 0,-1,1 },
				{ 1,0,1 },
				{ 0,1,1 },
			}
			);
	case 5:
		return Kernel(
			{
				{ 0,0,1 },
				{ 0,1,1 },
				{ 1,0,1 }
			}
		);
	case 6:
		return Kernel(
			{
				{ 0,0,0 },
				{ 0,1,1 },
				{ 1,0,1 }
			}
		);
	case 7:
		return Kernel(
			{
				{ 0,0,1 },
				{ 1,0,1 },
				{ -1,0,1 }
			}
		);
	case 8:
		return Kernel(
			{
				{ 0,0,0 },
				{ 1,0,1 },
				{ -1,0,1 }
			}
		);
	case 9:
		return Kernel(
			{
				{ 0,0,1 },
				{ -1,1,1 },
				{ -1,0,1 }
			}
		);
	case 10:
		return Kernel(
			{
				{ 0,0,1 },
				{ 0,-1,1 },
				{ 1,-1,1 }
			}
		);
	default:
		throw std::runtime_error("Kernel number not found");

	}
}