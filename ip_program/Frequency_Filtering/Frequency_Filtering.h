#pragma once

#include <complex>
#include <cstddef>
#include <vector>

namespace frequency_filtering {

using Coefficients = std::vector<std::complex<double>>;

enum class Method { Direct, Fast };

enum class Filter {
    LowPass = 1,
    HighPass,
    BandPass,
    BandCut,
    DirectionalHighPass,
    PhaseShift
};

struct FilterParameters {
    double low = 0.0;       // Cutoff or lower band edge, in frequency bins.
    double high = 0.0;      // Upper band edge for F3 and F4, in frequency bins.
    double angle = 0.0;     // Edge direction in degrees clockwise from horizontal.
    double aperture = 30.0; // Full angular width of each F5 lobe, in degrees.
    int k = 0;              // Vertical shift in pixels. Positive values move down.
    int l = 0;              // Horizontal shift in pixels. Positive values move right.
};

// Data is row-major. Forward and inverse transforms use the same unitary scale.
Coefficients transform(Coefficients data, std::size_t width, std::size_t height,
                       Method method = Method::Fast, bool inverse = false);

// Centered log magnitude rescaled to the display range [0, 255].
std::vector<double> centeredSpectrum(const Coefficients& data, std::size_t width,
                                     std::size_t height);

// Masks use the transform's native order with DC in the upper left.
Coefficients frequencyMask(std::size_t width, std::size_t height, Filter filter,
                           const FilterParameters& parameters);

void applyMask(Coefficients& data, const Coefficients& mask, Filter filter);

} // namespace frequency_filtering
