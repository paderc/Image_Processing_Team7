#include "Region_Growing.h"
#include <stdexcept>
#include "Morphological.h"
namespace {
	void print_controls() {
		std::cout << "1,2 (-,+) - kernel size \n 3,4 (-,+) - radius from seed)\n";
	}
}
void Region_Growing::open_editor() {
	const int w = image.width();
	const int h = image.height();
	CImgList<unsigned char> list(image, CImg<unsigned char>(w, h, 1, 1, 0));
	CImgDisplay display(list);

	print_controls();
	const int max_kernel = std::min(w, h);

	auto update_title = [&]() {
		std::string title = "Kernel: " + std::to_string(kernel_rect_size) + " Radius: " + std::to_string(radius_percent) + "%";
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
			if (kernel_rect_size < max_kernel) kernel_rect_size++;
			kernel = Kernel(kernel_rect_size, 1);
			update_title();
		}
		else if (display.is_key3()) {
			if (radius_percent > 1) radius_percent--;
			update_title();
		}
		else if (display.is_key4()) {
			if (radius_percent < 100) radius_percent++;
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
				list.at(1) = mod_bw(image);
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
CImg<unsigned char> Region_Growing::mod_bw(CImg<unsigned char>& img) {
	const int w = img.width(), h = img.height();
	

	if (px < 0 || px >= w || py < 0 || py >= h) throw std::runtime_error("Seed point is outside the image");

	bool use_bw = true;
	if (use_bw) {
		CImg<bool> temp = Morph::quantise_to_bw(image);
		bool region_color = temp(px, py);

		CImg<bool> x(w, h, 1, 1, !region_color);
		x(px, py) = region_color;

		CImg<bool> prev_x;
		do {
			prev_x = x;
			x = Morph::dilation_bw(prev_x, kernel, px, py, radius_percent);
			x = Morph::intersect_bw(x, temp, region_color);
		} while (!std::equal(x.begin(), x.end(), prev_x.begin()));

		return CImg<unsigned char>(x) * 255;
	}
	else {
		//TODO add color
	}
}
void Region_Growing::modify_inherited() {
	image = mod_bw(image);
}