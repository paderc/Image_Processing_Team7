#include "Flood_Fill.h"
#include <stdexcept>
#include "Morphological.h"
namespace {
	void print_controls() {
		std::cout << "1,2 (-,+) - kernel size";
	}
}
void Flood_Fill::open_editor() {
	const int w = image.width();
	const int h = image.height();
	CImg<unsigned char> result(w, h, 1, 1, 0);
	CImgList list(image, result);
	CImgDisplay display(list, "Point selection");
	print_controls();
	
	const int max_size = std::min(w, h);
	int kernel_rect_size = 3;

	const std::string base_title("Kernel size: ");
	auto update_title = [&]() {
		std::string title = base_title + std::to_string(kernel_rect_size);
		display.set_title("%s", title.c_str());
		};
	update_title();
	kernel = Kernel(kernel_rect_size, 1);

	bool was_down = false;

	while (!display.is_closed()) {
		display.wait();

		if (display.is_key1()) {
			if (kernel_rect_size > 3) kernel_rect_size--;
			kernel = Kernel(kernel_rect_size, 1);
			update_title();
		}
		else if (display.is_key2()) {
			if (kernel_rect_size < max_size) kernel_rect_size++;
			kernel = Kernel(kernel_rect_size, 1);
			update_title();
		}


		// LMB
		const bool down = (display.button() & 1) != 0;
		if (down && !was_down) {
			const int mx = display.mouse_x();
			const int my = display.mouse_y();
			if (mx > 0 && mx < w - 1 && my > 0 && my < h - 1) {
				px = mx;
				py = my;
				result = CImg<unsigned char>(mod() * 255);
				list[1] = result;
				display.display(list);
				std::cout << "Saved fill for (" << px << ", " << py << ")" << std::endl;
			}
		}
		was_down = down;

		if (display.is_keyESC()) {
			display.close();
			throw std::runtime_error("Point selection cancelled");
		}
	}
}
CImg<unsigned char> Flood_Fill::mod() {
	const int w = image.width(), h = image.height();
	CImg<bool> temp = Morph::quantise_to_bw(image);

	if (px < 0 || px >= w || py < 0 || py >= h) throw std::runtime_error("Seed point is outside the image");

	bool region_color = temp(px, py);

	CImg<bool> x(w, h, 1, 1, !region_color);
	x(px, py) = region_color;

	CImg<bool> prev_x;
	do {
		prev_x = x;
		x = Morph::dilation_bw(x, kernel, region_color);
		x = Morph::intersect_bw(x, temp, region_color);
	} while (!std::equal(x.begin(), x.end(), prev_x.begin()));
	
	return CImg<unsigned char>(x) * 255;
}
void Flood_Fill::modify_inherited() {
	image = mod();
}