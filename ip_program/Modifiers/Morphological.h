#pragma once
#include "../CImg.h"
#include <vector>
struct Kernel;

namespace Morph {
	cimg_library::CImg<bool> quantise_to_bw(cimg_library::CImg<unsigned char>& img);
	cimg_library::CImg<bool> intersect_bw(cimg_library::CImg<bool>& img1, cimg_library::CImg<bool>& img2, bool fg_color);
	cimg_library::CImg<bool> complement_bw(cimg_library::CImg<bool>& image);
	cimg_library::CImg<bool> dilation_bw(cimg_library::CImg<bool>& image, Kernel& kernel, int px, int py, int radius_percent);
	cimg_library::CImg<bool> dilation_bw(cimg_library::CImg<bool>& image, Kernel& kernel);
}
