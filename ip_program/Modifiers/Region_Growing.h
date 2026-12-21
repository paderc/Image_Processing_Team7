#pragma once
#include "Modifier.h"
#include "../Kernel/Kernel.h"

class Region_Growing : public Modifier
{
public:
	Region_Growing(char* argv[]) : Modifier(argv), px(0), py(0), kernel(kernel_rect_size, 1), flood_kernel(3, 1) {
		open_editor();
	};
	void modify_inherited() override;
	int px;
	int py;
	int radius_percent = 30;
	int kernel_rect_size = 3;
	int tolerance = 0;
	Kernel flood_kernel;
	Kernel kernel;
private:
	CImg<unsigned char> as_orange(CImg<unsigned char>& grayscale, CImg<bool>& mask);
	CImg<bool> apply_tolerance();
	CImg<bool> mod_bw(CImg<bool> &im_bw);
	void open_editor();
};

