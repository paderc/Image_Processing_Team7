#include "Flood_Fill.h"
#include <stdexcept>


void Flood_Fill::modify_inherited() {
	const int w = image.width(), h = image.height();
	CImg<bool> temp = quantise();
	
	if (px < 0 || px >= w || py < 0 || py >= h)
		throw std::runtime_error("Seed point is outside the image");

	bool region_color = image(px, py);
	
	Kernel k = Kernel::get_kernel_at(3);

	CImg<bool> x(w, h, 1, 1, !region_color);
	x(px, py) = region_color;

	CImg<bool> prev_x;
	do {
		prev_x = x;
		x = dilation(x, k, region_color);
		x = intersect(x, temp, region_color);
	} while (!std::equal(x.begin(), x.end(), prev_x.begin()));

	image = x;
	image *= 255;
}