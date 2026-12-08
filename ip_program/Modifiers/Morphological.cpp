#include "Morphological.h"
#include "../Kernel/Kernel.h"
#include "Modifier.h"
#include <stdexcept>
#include <vector>
using namespace cimg_library;

namespace Morph {
	CImg<bool> quantise_to_bw(CImg<unsigned char>& img) {
		CImg<bool> out(img.width(), img.height(), 1, 1, 0);
		cimg_forXY(img, x, y) {
			double sum = 0;
			for (int c = 0; c < img.spectrum(); c++) {
				sum += img(x, y);
			}
			if (sum / 3 > 127) out(x, y) = 1;
		}
		return out;
	}
	CImg<bool> intersect_bw(CImg<bool>& img1, CImg<bool>& img2, bool fg_color) {
		if (img1.spectrum() != 1 || img2.spectrum() != 1) throw std::runtime_error("Images must be grayscale/binary");
		if (img1.width() != img2.width() || img1.height() != img2.height()) throw std::runtime_error("Images must be of same size");

		CImg<bool> output(img1.width(), img1.height(), 1, 1, !fg_color);
		cimg_forXY(img1, x, y) {
			if (img1(x, y) == fg_color && img2(x, y) == fg_color) output(x, y) = fg_color;
		}
		return output;
	};

	CImg<bool> complement_bw(CImg<bool>& img) {
		if (img.spectrum() != 1) throw std::runtime_error("Image must be grayscale/binary");

		size_t w = img.width();
		size_t h = img.height();

		CImg<bool> output(img);

		cimg_forXY(img, x, y) {
			output(x, y) = !output(x, y);
		}
		return output;
	}
	CImg<bool> dilation_bw(CImg<bool>& image, Kernel& kernel) {
		return dilation_bw(image, kernel, -1, -1, -1);
	}
	CImg<bool> dilation_bw(CImg<bool>& image, Kernel& kernel, int px, int py, int radius_percent) {
		
		size_t w = image.width();
		size_t h = image.height();

		bool should_rgrow = !(px == -1 || py == -1 || radius_percent < 0);
		bool fg_color = image(px, py);
		
		Kernel flood_kernel = Kernel(3, 1);
		CImg<bool> output(w, h, 1, 1, !fg_color);

		auto should_seek_region = [&](int x, int y) {
			static int radius_squared = std::pow(std::max(w, h) * double(radius_percent) / 100, 2);
			return radius_squared < std::pow(px - x, 2) + std::pow(py - y, 2);
			};
		for (int y = 0; y < h; y++) {
			for (int x = 0; x < w; x++) {
				Kernel* iter_kernel = should_rgrow ? (should_seek_region(x, y) ? &kernel : &flood_kernel) : &kernel;

				for (KPoint p : iter_kernel->points) {
					int nx = x - p.x;
					int ny = y - p.y;
					if (nx < 0 || nx > w - 1 || ny < 0 || ny > h - 1) continue;

					if (p.val == 1 && image(nx, ny) == fg_color) {
						output(x, y) = fg_color;
						break;
					}
				}
			}
		}
		return output;
	}
}