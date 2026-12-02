#include <iostream>
#include <chrono>
#include "Modifier.h"

using namespace std;
using namespace cimg_library;

string Modifier::make_name(string_view base_name, string_view extension) {
	return string(base_name).append("_modified").append(extension);
}
string Modifier::describe() {
	return string("Modified image ").append(filename);
}

void Modifier::modify(bool timer, bool verbose) {
	if (verbose) {
		cout << describe() << endl;
	}
	chrono::steady_clock::time_point start = chrono::steady_clock::now();
	
	modify_inherited();

	if (timer) {
		chrono::steady_clock::time_point end = chrono::steady_clock::now();
		double ms = chrono::duration<double, milli>(end - start).count();
		cout << "Modification took " << ms << " ms\n";
	}
	
}
CImg<bool> Modifier::quantise() {
	CImg<bool> out(image.width(), image.height());
	cimg_forXY(image, x, y) {
		double sum = 0;
		for (int c = 0; c < image.spectrum(); c++) {
			sum += image(x, y);
		}
		if (sum/3 > 127) out(x, y) = 1;
		else out(x, y) = 0;
	}
	return out;
}
CImg<bool> Modifier::intersect(CImg<bool>& img1, CImg<bool>& img2, bool fg_color) {
	if (img1.spectrum() != 1 || img2.spectrum() != 1) throw std::runtime_error("Images must be grayscale/binary");
	if (img1.width() != img2.width() || img1.height() != img2.height()) throw std::runtime_error("Images must be of same size");

	CImg<bool> output(img1.width(), img1.height(), 1, 1, !fg_color);
	cimg_forXY(img1, x, y) {
		if (img1(x, y) > 0 && img2(x, y) > 0) output(x, y) = fg_color;
	}
	return output;
};

CImg<bool> Modifier::complement(CImg<bool>& img) {
	if (img.spectrum() != 1) throw std::runtime_error("Image must be grayscale/binary");
	
	size_t w = img.width();
	size_t h = img.height();

	CImg<bool> output(img);

	cimg_forXY(img, x, y) {
		output(x, y) = !output(x, y);
	}
	return output;
}

CImg<bool> Modifier::dilation(CImg<bool>& img, Kernel& kernel, bool fg_color) {

	if (img.spectrum() != 1) throw std::runtime_error("Image must be grayscale/binary");

	size_t w = img.width();
	size_t h = img.height();

	CImg<bool> output(w, h, 1, 1, !fg_color);

	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			for (KPoint p : kernel.points) {
				int px = x - p.x;
				int py = y - p.y;
				if (px < 0 || px > w - 1 || py < 0 || py > h - 1) continue;
				
				if (p.val == 1 && img(px, py) == fg_color) {
					output(x, y) = fg_color;
					break;
				}
			}
		}
	}
	return output;
}