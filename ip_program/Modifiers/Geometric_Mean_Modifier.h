#include <string>

#include "Modifier.h"

class Geometric_Mean_Modifier : public Modifier {
public:
	Geometric_Mean_Modifier(char* argv[]) : 
		Modifier(argv),
		width(image.width()),
		height(image.height()),
		m(std::stoi(argv[3])),
		n(std::stoi(argv[4]))
	{
		m = std::clamp(m, 0, 13);
		n = std::clamp(n, 0, 13);
	}
private:
	int width;
	int height;
	int m;
	int n;
	void modify_inherited() override;
	std::string make_name(std::string_view base_name, std::string_view extension) override;
};