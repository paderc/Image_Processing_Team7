#include "Frequency_Filtering_Cli.h"
#include "Frequency_Filtering.h"
#include "../CImg.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace frequency_filtering {
namespace {

using cimg_library::CImg;

constexpr double pi = 3.14159265358979323846;

struct GrayImage {
    std::size_t width;
    std::size_t height;
    Coefficients samples;
};

std::string extension(const char* filename) {
    std::string result = std::filesystem::path(filename).extension().string();
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return result;
}

GrayImage loadImage(const char* filename) {
    CImg<double> source;
    const std::string format = extension(filename);
    if (format == ".bmp") {
        source.load_bmp(filename);
    } else if (format == ".pgm" || format == ".ppm") {
        source.load_pnm(filename);
    } else {
        throw std::invalid_argument("Input must be an 8-bit BMP, PGM or PPM image.");
    }
    if (source.is_empty() || source.depth() != 1) {
        throw std::invalid_argument("Input must be a nonempty 2-D image.");
    }

    GrayImage image{static_cast<std::size_t>(source.width()),
                    static_cast<std::size_t>(source.height()), {}};
    image.samples.reserve(image.width * image.height);
    for (int y = 0; y < source.height(); ++y) {
        for (int x = 0; x < source.width(); ++x) {
            double intensity = source(x, y);
            if (source.spectrum() >= 3) {
                intensity = (299.0 * source(x, y, 0, 0) + 587.0 * source(x, y, 0, 1)
                           + 114.0 * source(x, y, 0, 2)) / 1000.0;
            }
            if (intensity < 0.0 || intensity > 255.0) {
                throw std::invalid_argument("Input intensity is outside the 8-bit range.");
            }
            image.samples.emplace_back(intensity, 0.0);
        }
    }
    return image;
}

void checkOutput(const char* filename) {
    const std::string format = extension(filename);
    if (format != ".bmp" && format != ".pgm") {
        throw std::invalid_argument("Output filename must end in .bmp or .pgm.");
    }
}

template<class PixelValue>
void saveImage(const char* filename, const GrayImage& image, PixelValue pixelValue) {
    CImg<unsigned char> output(static_cast<unsigned int>(image.width),
                               static_cast<unsigned int>(image.height), 1, 1);
    for (std::size_t i = 0; i < image.width * image.height; ++i) {
        output.data()[i] = static_cast<unsigned char>(std::lround(std::clamp(pixelValue(i), 0.0, 255.0)));
    }
    if (extension(filename) == ".bmp") {
        output.save_bmp(filename);
    } else {
        output.save_pnm(filename, 1);
    }
}

void saveSpectrum(const char* filename, const GrayImage& image, const Coefficients& spectrum) {
    const auto display = centeredSpectrum(spectrum, image.width, image.height);
    saveImage(filename, image, [&display](std::size_t i) { return display[i]; });
}

void saveMask(const char* filename, const GrayImage& image, const Coefficients& mask, Filter filter) {
    saveImage(filename, image, [&](std::size_t i) {
        const std::size_t x = (i % image.width + (image.width + 1) / 2) % image.width;
        const std::size_t y = (i / image.width + (image.height + 1) / 2) % image.height;
        const auto coefficient = mask[y * image.width + x];
        if (filter == Filter::PhaseShift) {
            return 255.0 * (std::arg(coefficient) + pi) / (2.0 * pi);
        }
        return 255.0 * coefficient.real();
    });
}

Method parseMethod(std::string_view value) {
    if (value == "dft") return Method::Direct;
    if (value == "fft") return Method::Fast;
    throw std::invalid_argument("Transform method must be dft or fft.");
}

double parseNumber(const char* value, const char* name) {
    std::size_t parsed = 0;
    try {
        const double number = std::stod(value, &parsed);
        if (value[parsed] == '\0' && std::isfinite(number)) return number;
    } catch (const std::invalid_argument&) {
    } catch (const std::out_of_range&) {
    }
    throw std::invalid_argument(std::string(name) + " must be a finite number.");
}

int parseInteger(const char* value, const char* name) {
    std::size_t parsed = 0;
    try {
        const int number = std::stoi(value, &parsed);
        if (value[parsed] == '\0') return number;
    } catch (const std::invalid_argument&) {
    } catch (const std::out_of_range&) {
    }
    throw std::invalid_argument(std::string(name) + " must be an integer.");
}

Filter parseFilter(std::string_view value) {
    if (value.size() == 2 && (value[0] == 'F' || value[0] == 'f')
        && value[1] >= '1' && value[1] <= '6') {
        return static_cast<Filter>(value[1] - '0');
    }
    throw std::invalid_argument("Filter must be one of F1 through F6.");
}

void transformImage(int argc, char* argv[]) {
    if (argc != 6) {
        throw std::invalid_argument("Usage: ip_program --transform fft|dft INPUT SPECTRUM RECONSTRUCTION");
    }
    const Method method = parseMethod(argv[2]);
    checkOutput(argv[4]);
    checkOutput(argv[5]);

    GrayImage image = loadImage(argv[3]);
    auto spectrum = transform(std::move(image.samples), image.width, image.height, method);
    saveSpectrum(argv[4], image, spectrum);
    const auto reconstruction = transform(std::move(spectrum), image.width, image.height, method, true);
    saveImage(argv[5], image, [&reconstruction](std::size_t i) { return reconstruction[i].real(); });
}

void filterImage(int argc, char* argv[]) {
    if (argc < 7) {
        throw std::invalid_argument("See ip_program --help for the filter parameters.");
    }
    const Filter filter = parseFilter(argv[2]);
    const bool hasSpectrum = std::string_view(argv[argc - 2]) == "--spectrum";
    const int count = argc - 6 - (hasSpectrum ? 2 : 0);

    FilterParameters parameters;
    switch (filter) {
    case Filter::LowPass:
    case Filter::HighPass:
        if (count != 1) throw std::invalid_argument("F1 and F2 require RADIUS.");
        parameters.low = parseNumber(argv[6], "RADIUS");
        break;
    case Filter::BandPass:
    case Filter::BandCut:
        if (count != 2) throw std::invalid_argument("F3 and F4 require LOW HIGH.");
        parameters.low = parseNumber(argv[6], "LOW");
        parameters.high = parseNumber(argv[7], "HIGH");
        break;
    case Filter::DirectionalHighPass:
        if (count != 3) throw std::invalid_argument("F5 requires RADIUS ANGLE APERTURE.");
        parameters.low = parseNumber(argv[6], "RADIUS");
        parameters.angle = parseNumber(argv[7], "ANGLE");
        parameters.aperture = parseNumber(argv[8], "APERTURE");
        break;
    case Filter::PhaseShift:
        if (count != 2) throw std::invalid_argument("F6 requires K L.");
        parameters.k = parseInteger(argv[6], "K");
        parameters.l = parseInteger(argv[7], "L");
        break;
    }

    checkOutput(argv[4]);
    checkOutput(argv[5]);
    if (hasSpectrum) checkOutput(argv[argc - 1]);
    GrayImage image = loadImage(argv[3]);
    const auto mask = frequencyMask(image.width, image.height, filter, parameters);
    auto spectrum = transform(std::move(image.samples), image.width, image.height);
    applyMask(spectrum, mask, filter);

    if (hasSpectrum) saveSpectrum(argv[argc - 1], image, spectrum);
    const auto filtered = transform(std::move(spectrum), image.width, image.height, Method::Fast, true);
    const bool signedDetail = filter == Filter::HighPass || filter == Filter::DirectionalHighPass
                           || (filter == Filter::BandPass && parameters.low > 0.0);
    const double displayOffset = signedDetail ? 128.0 : 0.0;
    saveImage(argv[4], image, [&](std::size_t i) { return filtered[i].real() + displayOffset; });
    saveMask(argv[5], image, mask, filter);
}

template<class Operation>
Coefficients measure(Operation operation, std::vector<double>& times) {
    const auto start = std::chrono::steady_clock::now();
    auto result = operation();
    const auto end = std::chrono::steady_clock::now();
    times.push_back(std::chrono::duration<double, std::milli>(end - start).count());
    return result;
}

double median(std::vector<double>& times) {
    std::sort(times.begin(), times.end());
    const std::size_t middle = times.size() / 2;
    if (times.size() % 2 != 0) return times[middle];
    return (times[middle - 1] + times[middle]) / 2.0;
}

double maxDifference(const Coefficients& first, const Coefficients& second) {
    double result = 0.0;
    for (std::size_t i = 0; i < first.size(); ++i) {
        result = std::max(result, std::abs(first[i] - second[i]));
    }
    return result;
}

void benchmark(int argc, char* argv[]) {
    if (argc != 3 && argc != 4) {
        throw std::invalid_argument("Usage: ip_program --benchmark INPUT [REPEATS]");
    }
    const int repeats = argc == 4 ? parseInteger(argv[3], "REPEATS") : 5;
    if (repeats < 1) throw std::invalid_argument("REPEATS must be positive.");

    const GrayImage image = loadImage(argv[2]);
    std::array<std::vector<double>, 4> timings;
    double coefficientError = 0.0;
    double directError = 0.0;
    double fastError = 0.0;
    for (int run = 0; run < repeats; ++run) {
        auto direct = measure([&] {
            return transform(image.samples, image.width, image.height, Method::Direct);
        }, timings[0]);
        auto fast = measure([&] {
            return transform(image.samples, image.width, image.height);
        }, timings[2]);
        coefficientError = maxDifference(direct, fast);
        const auto inverseDirect = measure([&] {
            return transform(std::move(direct), image.width, image.height, Method::Direct, true);
        }, timings[1]);
        const auto inverseFast = measure([&] {
            return transform(std::move(fast), image.width, image.height, Method::Fast, true);
        }, timings[3]);
        directError = maxDifference(inverseDirect, image.samples);
        fastError = maxDifference(inverseFast, image.samples);
    }

    std::cout << "width,height,dft_ms,idft_ms,fft_ms,ifft_ms,max_coefficient_error,"
                 "max_dft_round_trip_error,max_fft_round_trip_error\n";
    std::cout << std::setprecision(12) << image.width << ',' << image.height;
    for (auto& times : timings) std::cout << ',' << median(times);
    std::cout << ',' << coefficientError << ',' << directError << ',' << fastError << '\n';
}

} // namespace

void print_command_help() {
    std::cout << R"(
Frequency-domain image processing

--transform fft|dft INPUT SPECTRUM RECONSTRUCTION
--filter F1 INPUT OUTPUT MASK RADIUS                Low-pass
--filter F2 INPUT OUTPUT MASK RADIUS                High-pass
--filter F3 INPUT OUTPUT MASK LOW HIGH              Band-pass
--filter F4 INPUT OUTPUT MASK LOW HIGH              Band-stop
--filter F5 INPUT OUTPUT MASK RADIUS ANGLE APERTURE Directional high-pass
--filter F6 INPUT OUTPUT MASK K L                   Fourier phase shift
--benchmark INPUT [REPEATS]

Input BMP, PGM and PPM images use 8-bit intensities. RGB is converted to grayscale.
Give each output a .bmp or .pgm filename. For any filter, add --spectrum FILE to
save the centered log magnitude of the filtered coefficients.

F1 passes frequencies through RADIUS. F2 passes those above RADIUS.
F3 passes the inclusive LOW to HIGH band. F4 removes that band.
Radii are in frequency bins. F5 ANGLE is the edge direction in degrees clockwise
from horizontal. APERTURE is the total width of each frequency wedge in degrees.
F6 shifts cyclically by K rows down and L columns right. Negative shifts reverse
those directions. Its mask shows phase from -pi to +pi, dark to light.
F2, F5 and F3 with LOW above zero display signed detail relative to gray 128.
)";
}

bool try_command(int argc, char* argv[]) {
    if (argc < 2) {
        return false;
    }

    std::string_view command(argv[1]);
    if (command.starts_with("--")) {
        command.remove_prefix(2);
    }

    void (*run_command)(int, char*[]);
    if (command == "transform") {
        run_command = transformImage;
    } else if (command == "filter") {
        run_command = filterImage;
    } else if (command == "benchmark") {
        run_command = benchmark;
    } else {
        return false;
    }

    cimg_library::cimg::exception_mode(0);
    run_command(argc, argv);
    return true;
}

} // namespace frequency_filtering
