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
	Kernel flood_kernel;
	Kernel kernel;
private:
	CImg<unsigned char> mod_bw(CImg<unsigned char>& img);
	void open_editor();
};

