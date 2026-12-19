#include "Morphological.h"
#include "../Kernel/Kernel.h"
#include "Modifier.h"
#include <stdexcept>
#include <vector>
#include <cmath>
#include <algorithm>
using namespace cimg_library;

namespace Morph {
	CImg<bool> quantise_to_bw(CImg<unsigned char>& img) {

		int spectrum = img.spectrum();
		CImg<bool> out(img.width(), img.height(), 1, 1, 0);
		cimg_forXY(img, x, y) {
			if (spectrum == 1) out(x, y) = img(x, y) > 127;
			else if (spectrum == 3) {
				double sum = 0;
				for (int c = 0; c < spectrum; c++) {
					sum += img(x, y, 0, c);
				}
				if (sum / 3 > 127) out(x, y) = 1;
			}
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
	CImg<bool> dilation_bw(CImg<bool>& image, Kernel& kernel, bool fg_color) {
		int w = image.width();
		int h = image.height();
		CImg<bool> output(w, h, 1, 1, !fg_color);

		for (int y = 0; y < h; y++) {
			for (int x = 0; x < w; x++) {

				for (KPoint &p : kernel.points) {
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
	CImg<bool> erosion_bw(CImg<bool>& image, Kernel& kernel, bool fg_color) {
		int w = image.width();
		int h = image.height();
		CImg<bool> output(image);

		for (int y = 0; y < h; y++) {
			for (int x = 0; x < w; x++) {

				for (KPoint& p : kernel.points) {
					int nx = x - p.x;
					int ny = y - p.y;
					if (nx < 0 || nx > w - 1 || ny < 0 || ny > h - 1) continue;

					if (p.val == 1 && image(nx, ny) == fg_color) {
						output(x, y) = !fg_color;
						break;
					}
				}
			}
		}
		return output;
	}
	CImg<bool> hmt_bw(CImg<bool>& image, Kernel& kernel, bool fg_color) {
		int w = image.width();
		int h = image.height();
		CImg<bool> output(w, h, 1, 1, !fg_color);

		for (int y = 0; y < h; y++) {
			for (int x = 0; x < w; x++) {
				bool hit = true;
				for (KPoint& p : kernel.points) {
					int nx = x - p.x;
					int ny = y - p.y;
					if (nx < 0 || nx > w - 1 || ny < 0 || ny > h - 1) continue;
					if (p.val == 2) continue;
					if (p.val == 1 && image(nx, ny) != fg_color) {
						hit = false;
						break;
					}
					if (p.val == 0 && image(nx, ny) != !fg_color) {
						hit = false;
						break;
					}
				}
				if (hit) {
					for (KPoint& p : kernel.points) {
						if (p.val != 2) {
							int nx = x - p.x;
							int ny = y - p.y;
							output(nx, ny) = p.val;
						}
					}
				}
			}
		}
		return output;
	}
	CImg<bool> opening_bw(CImg<bool>& image, Kernel& kernel, bool fg_color) {
		image = dilation_bw(image, kernel, fg_color);
		image = erosion_bw(image, kernel, fg_color);
	}
	CImg<bool> closing_bw(CImg<bool>& image, Kernel& kernel, bool fg_color) {
		image = erosion_bw(image, kernel, fg_color);
		image = dilation_bw(image, kernel, fg_color);
	}
}