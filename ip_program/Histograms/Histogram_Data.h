#pragma once
#include "../CImg.h"
#include <limits>
#include <vector>
#include <memory>

using namespace std;
using namespace cimg_library;



class Histogram_Data {
public:
	Histogram_Data(CImg<unsigned char>& _image)
		: image(_image), max_value(std::numeric_limits<unsigned char>::max()) {}
	
	size_t max_value;
	virtual CImg<unsigned char> makeGraph(int width, int height, bool darkMode) = 0;
	virtual ~Histogram_Data() = default;
protected:
	virtual void fill_data() = 0;
	CImg<unsigned char>& image;
	
};

class Single_Channel_Data : public Histogram_Data {
public:
	Single_Channel_Data(CImg<unsigned char>& image) : Histogram_Data(image){}
	vector<unsigned int> occurences;
};
class Divided_Data : public Histogram_Data {
public:
	Divided_Data(CImg<unsigned char>& _image) : Histogram_Data(_image) {
		spectrum_occurences.resize(max_value + 1);
		for (size_t i = 0; i < max_value + 1; i++) {
			spectrum_occurences.at(i).resize(image.spectrum());
		}
		fill_data();
	}
	vector<vector<unsigned int>> spectrum_occurences;
	CImg<unsigned char> makeGraph(int width, int height, bool darkMode) override;
private:
	void fill_data() override;
};

class Intensity_Data : public Single_Channel_Data {
public:
	Intensity_Data(CImg<unsigned char>& _image) : Single_Channel_Data(_image) {
		occurences.resize(max_value + 1);
		fill_data();
	}
	CImg<unsigned char> makeGraph(int width, int height, bool darkMode) override;
	
private:
	void fill_data() override;
};
class Luminance_Data : public Single_Channel_Data {
public:
	Luminance_Data(CImg<unsigned char>& _image) : Single_Channel_Data(_image) {
		occurences.resize(max_value + 1);
		fill_data();
	}
	CImg<unsigned char> makeGraph(int width, int height, bool darkMode) override;
	vector<unsigned int> occurences;
private:
	void fill_data() override;
};

using default_single_channel_class = Luminance_Data;

template <class Single_Channel_Data>
shared_ptr<default_single_channel_class> default_single_channel_data(CImg<unsigned char>& image) {
	return make_shared<default_single_channel_class>(image);
}