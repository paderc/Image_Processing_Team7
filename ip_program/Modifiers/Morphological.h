#pragma once
#include "../CImg.h"
#include <vector>
struct Kernel;

namespace Morph {
	cimg_library::CImg<bool> quantise_to_bw(cimg_library::CImg<unsigned char>& img);
	cimg_library::CImg<bool> intersect_bw(cimg_library::CImg<bool>& img1, cimg_library::CImg<bool>& img2, bool fg_color);
	cimg_library::CImg<bool> complement_bw(cimg_library::CImg<bool>& image);
	cimg_library::CImg<bool> dilation_bw(cimg_library::CImg<bool>& image, Kernel& kernel, bool fg_color);
	cimg_library::CImg<bool> erosion_bw(cimg_library::CImg<bool>& image, Kernel& kernel, bool fg_color);
	cimg_library::CImg<bool> hmt_bw(cimg_library::CImg<bool>& image, Kernel& kernel, bool fg_color);
	cimg_library::CImg<bool> opening_bw(cimg_library::CImg<bool>& image, Kernel& kernel, bool fg_color);
	cimg_library::CImg<bool> closing_bw(cimg_library::CImg<bool>& image, Kernel& kernel, bool fg_color);
}
