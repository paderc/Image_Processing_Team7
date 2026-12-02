#pragma once
#include <vector>
#include <initializer_list>
#include <array>

struct KPoint {
	int x;
	int y;
	int val;
	KPoint(int _x, int _y, int _val) : x(_x), y(_y), val(_val) {}
	static constexpr std::array<int, 3> vals = {
		0, //WHITE
		1, //BLACK
		2  //GRAY
	};
};

class Kernel
{
public:
	std::vector<KPoint> points;
	Kernel(std::initializer_list<KPoint> init_list) : points(init_list) {}
	Kernel(int rect_size, int default_val);
	static Kernel get_kernel_at(int index);
};
