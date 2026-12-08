#pragma once
#include "Modifier.h"

class Flood_Fill : public Modifier
{
public:
	Flood_Fill(char* argv[]) : Modifier(argv), px(0), py(0), kernel(Kernel::get_kernel_at(3)) {
		open_editor();
	};
	void modify_inherited() override;
private:
	CImg<unsigned char> mod(CImg<unsigned char>& img);
	void open_editor();
	int px;
	int py;
	Kernel kernel;
};

