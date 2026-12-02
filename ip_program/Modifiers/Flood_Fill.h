#pragma once
#include "Modifier.h"

class Flood_Fill : public Modifier
{
public:
	Flood_Fill(char* argv[]) : Modifier(argv), px(0), py(0){
		init();
	}
	void modify_inherited() override;
private:
	void init();
	int px;
	int py;
};

