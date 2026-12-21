#include "Region_Growing.h"
#include <stdexcept>
#include "Morphological.h"
#include <chrono>

namespace {
	void print_controls() {
		std::cout << "1,2 - kernel size \n 3,4 - radius from seed)\n 5,6 - tolerance";
	}
}
void Region_Growing::open_editor() {
	const int w = image.width();
	const int h = image.height();
	CImg<bool> mask(w, h, 1, 1, 0);
	CImg<unsigned char> result(w, h, 1, 1, 0);
	CImgList<unsigned char> list(image, mask, result);
	CImgDisplay display(list);
	auto refresh = [&]() {
		mask = apply_tolerance();
		CImg<bool> orange = mod_bw(mask);
		result = as_orange(image, orange);
		list[1] = CImg<unsigned char>(mask) * 255;
		list[2] = result;
		display.display(list);
		};
	print_controls();
	const int max_kernel = std::min(w, h);
	auto update_title = [&]() {
		std::string title = "Kernel: " + std::to_string(kernel_rect_size) + " Radius: " + std::to_string(radius_percent) + "%"
			+ " Tolerance: " + std::to_string(tolerance);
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
			refresh();
		}
		else if (display.is_key2()) {
			if (kernel_rect_size < max_kernel) kernel_rect_size++;
			kernel = Kernel(kernel_rect_size, 1);
			update_title();
			refresh();
		}
		else if (display.is_key3()) {
			if (radius_percent > 1) radius_percent--;
			update_title();
			refresh();
		}
		else if (display.is_key4()) {
			if (radius_percent < 100) radius_percent++;
			update_title();
			refresh();
		}
		if (display.is_key5()) {
			if (tolerance > 0) tolerance--;
			update_title();
			refresh();
		}
		else if (display.is_key6()) {
			if (tolerance < 255) tolerance++;
			update_title();
			refresh();
		}

		// LMB
		const bool down = (display.button() & 1) != 0;
		if (down && !was_down) {
			const int mx = display.mouse_x();
			const int my = display.mouse_y();
			if (mx > 0 && mx < w - 1 && my > 0 && my < h - 1) {
				px = mx;
				py = my;
				refresh();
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
CImg<bool> Region_Growing::apply_tolerance() {
	const int w = image.width(), h = image.height();
	if (px < 0 || px >= w || py < 0 || py >= h)
		throw std::runtime_error("Seed point is outside the image");

	const bool is_gray = image.spectrum() == 1;
	bool is_binary = is_gray;
	if (is_gray) {
		cimg_forXY(image, x, y) {
			if (image(x, y) != 0 && image(x, y) != 255) { is_binary = false; break; }
		}
	}

	CImg<bool> temp(w, h, 1, 1, false);
	if (is_binary) {
		temp = Morph::quantise_to_bw(image);
	}
	else {
		const double max_d2 = std::pow(std::max(w, h) * radius_percent / 100.0, 2);
		const CImg<unsigned char> gray(image);
		const int seed_val = gray(px, py);
		cimg_forXY(gray, x, y) {
			bool below_tolerance = std::abs(int(gray(x, y)) - seed_val) <= tolerance;
			int dx = x - px, dy = y - py;
			bool inside_radius = /*(dx * dx + dy * dy <= max_d2)*/true;
			if (below_tolerance && inside_radius) {
				temp(x, y) = true;
			}
		}
	}
	return temp;
}
CImg<bool> Region_Growing::mod_bw(CImg<bool>& im_bw) {
	const int w = image.width(), h = image.height();

	CImg<bool> temp = apply_tolerance();
	const Kernel flood_kernel(3, 1);
	const bool region_color = temp(px, py);

	CImg<bool> out(w, h, 1, 1, false);
	out(px, py) = true;

	std::vector<std::pair<int, int>> frontier, border;
	frontier.emplace_back(px, py);

	const double max_d2 = std::pow(std::max(w, h) * radius_percent / 100.0, 2);

	while (!frontier.empty()) {
		border.clear();
		for (auto [x, y] : frontier) {
			const double dx = x - px, dy = y - py;
			const Kernel& curr_kernel = (dx * dx + dy * dy > max_d2) ? flood_kernel : kernel;
			for (const KPoint& p : curr_kernel.points) {
				if (p.val != 1) continue;
				const int nx = x - p.x, ny = y - p.y;
				if (nx < 0 || nx >= w || ny < 0 || ny >= h) continue;
				if (out(nx, ny)) continue;                    // already visited
				if (temp(nx, ny) != region_color) continue;   // different class
				out(nx, ny) = true;
				border.emplace_back(nx, ny);
			}
		}
		frontier.swap(border);
	}

	return out;
}
CImg<unsigned char> Region_Growing::as_orange(CImg<unsigned char> &grayscale, CImg<bool>& mask) {
	int w = grayscale.width(), h = grayscale.height();
	if (w != mask.width() || h != mask.height()) throw DWRITE_E_UNSUPPORTEDOPERATION;
	CImg<unsigned char> result(grayscale);
	result.resize(-100, -100, -100, 3, 0);
	cimg_forXY(grayscale, x, y) {
		if (mask(x, y)) {
			result(x, y, 0, 0) = 255;
			result(x, y, 0, 1) = 165;
			result(x, y, 0, 2) = 0;
		}
	}
	return result;
}
void Region_Growing::modify_inherited() {
	CImg<bool> mask = apply_tolerance();
	image = CImg<unsigned char>(mod_bw(mask)) * 255;
}