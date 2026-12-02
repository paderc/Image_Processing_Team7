#pragma once
#include "Point_Modifier.h"

class Flood_Fill : public Point_Modifier
{
public:
	Flood_Fill(char* argv[]) : Point_Modifier(argv){}
private:
	void modify_inherited() override;
	int px;
	int py;
};

