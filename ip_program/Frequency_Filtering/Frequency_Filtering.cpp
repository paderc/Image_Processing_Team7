#include "Frequency_Filtering.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace frequency_filtering {
namespace {

using Complex = std::complex<double>;
constexpr double pi = 3.14159265358979323846;

std::size_t pixelCount(std::size_t width, std::size_t height)
{
    if (width == 0 || height == 0 || width > std::numeric_limits<std::size_t>::max() / height) {
        throw std::invalid_argument("Invalid Fourier dimensions.");
    }
    return width * height;
}

void validateSize(const Coefficients& data, std::size_t width, std::size_t height)
{
    if (data.size() != pixelCount(width, height)) {
        throw std::invalid_argument("Fourier data size does not match the dimensions.");
    }
}

void directLine(Complex* line, std::size_t length, std::size_t stride,
                const Coefficients& roots, Coefficients& result)
{
    for (std::size_t bin = 0; bin < length; ++bin) {
        Complex sum{};
        std::size_t rootIndex = 0;
        for (std::size_t sample = 0; sample < length; ++sample) {
            sum += line[sample * stride] * roots[rootIndex];
            rootIndex += bin;
            if (rootIndex >= length) {
                rootIndex -= length;
            }
        }
        result[bin] = sum;
    }
    for (std::size_t index = 0; index < length; ++index) {
        line[index * stride] = result[index];
    }
}

void fastLine(Complex* line, std::size_t length, std::size_t stride,
              const Coefficients& roots)
{
    // Bit reversal orders the even and odd subsequences for iterative DIT butterflies.
    for (std::size_t index = 1, reversed = 0; index < length; ++index) {
        std::size_t bit = length / 2;
        while ((reversed & bit) != 0) {
            reversed ^= bit;
            bit /= 2;
        }
        reversed ^= bit;
        if (index < reversed) {
            std::swap(line[index * stride], line[reversed * stride]);
        }
    }

    for (std::size_t half = 1; half < length; half *= 2) {
        const std::size_t span = 2 * half;
        const std::size_t rootStep = length / span;
        for (std::size_t block = 0; block < length; block += span) {
            Complex& firstEven = line[block * stride];
            Complex& firstOdd = line[(block + half) * stride];
            const Complex firstOddValue = firstOdd;
            firstOdd = firstEven - firstOddValue;
            firstEven += firstOddValue;

            for (std::size_t offset = 1; offset < half; ++offset) {
                Complex& even = line[(block + offset) * stride];
                Complex& odd = line[(block + offset + half) * stride];
                const Complex weightedOdd = odd * roots[offset * rootStep];
                odd = even - weightedOdd;
                even += weightedOdd;
            }
        }
    }
}

void transformAxis(Coefficients& data, std::size_t length, std::size_t stride,
                   std::size_t lineCount, std::size_t lineStep, Method method, bool inverse)
{
    if (length == 1) {
        return;
    }

    const bool fast = method == Method::Fast && (length & (length - 1)) == 0;
    const std::size_t rootCount = fast ? length / 2 : length;
    const double step = (inverse ? 2.0 : -2.0) * pi / static_cast<double>(length);
    Coefficients roots(rootCount);
    for (std::size_t index = 0; index < rootCount; ++index) {
        roots[index] = std::polar(1.0, step * static_cast<double>(index));
    }

    if (fast) {
        for (std::size_t line = 0; line < lineCount; ++line) {
            fastLine(data.data() + line * lineStep, length, stride, roots);
        }
    } else {
        Coefficients result(length);
        for (std::size_t line = 0; line < lineCount; ++line) {
            directLine(data.data() + line * lineStep, length, stride, roots, result);
        }
    }
}

double signedFrequency(std::size_t index, std::size_t length)
{
    if (index <= (length - 1) / 2) {
        return static_cast<double>(index);
    }
    return -static_cast<double>(length - index);
}

void validateRadius(double radius)
{
    if (!std::isfinite(radius) || radius < 0.0) {
        throw std::invalid_argument("Filter cutoff must be a finite, nonnegative radius.");
    }
}

struct RadialMask {
    Filter filter;
    double lowSquared;
    double highSquared = 0.0;
    double normalX = 0.0;
    double normalY = 0.0;
    double cosineSquared = 0.0;

    RadialMask(Filter type, const FilterParameters& parameters)
        : filter(type), lowSquared(parameters.low * parameters.low)
    {
        validateRadius(parameters.low);
        if (type == Filter::BandPass || type == Filter::BandCut) {
            validateRadius(parameters.high);
            if (parameters.high < parameters.low) {
                throw std::invalid_argument("The upper band edge must be at least the lower band edge.");
            }
            highSquared = parameters.high * parameters.high;
        }
        if (type == Filter::DirectionalHighPass) {
            if (!std::isfinite(parameters.angle) || !std::isfinite(parameters.aperture) ||
                parameters.aperture <= 0.0 || parameters.aperture > 180.0) {
                throw std::invalid_argument("Edge direction must be finite and aperture in (0, 180] degrees.");
            }
            const double angle = std::remainder(parameters.angle, 180.0) * pi / 180.0;
            normalX = -std::sin(angle);
            normalY = std::cos(angle);
            const double cosine = parameters.aperture == 180.0
                ? 0.0 : std::cos(parameters.aperture * pi / 360.0);
            cosineSquared = cosine * cosine;
        }
    }

    bool passes(double x, double y, bool nyquistX, bool nyquistY) const
    {
        const double squaredRadius = x * x + y * y;
        switch (filter) {
        case Filter::LowPass:
            return squaredRadius <= lowSquared;
        case Filter::HighPass:
            return squaredRadius > lowSquared;
        case Filter::BandPass:
            return squaredRadius >= lowSquared && squaredRadius <= highSquared;
        case Filter::BandCut:
            return squaredRadius < lowSquared || squaredRadius > highSquared;
        case Filter::DirectionalHighPass: {
            if (squaredRadius <= lowSquared) {
                return false;
            }
            const double horizontal = x * normalX;
            const double vertical = y * normalY;
            double projection = horizontal + vertical;
            // +Nyquist and -Nyquist are the same bin. Accept either sign to keep
            // conjugate pairs together and reconstruct real-valued images.
            if (nyquistX || nyquistY) {
                projection = std::abs(horizontal) + std::abs(vertical);
            }
            return projection * projection >= squaredRadius * cosineSquared;
        }
        default:
            throw std::invalid_argument("Unknown radial filter.");
        }
    }
};

template<class Apply>
void visitMask(std::size_t width, std::size_t height, Filter filter,
               const FilterParameters& parameters, Apply apply)
{
    if (filter == Filter::PhaseShift) {
        const double shiftX = std::remainder(static_cast<double>(parameters.l),
                                             static_cast<double>(width));
        const double shiftY = std::remainder(static_cast<double>(parameters.k),
                                             static_cast<double>(height));
        Coefficients rowPhase(width);
        for (std::size_t column = 0; column < width; ++column) {
            const double cycles = signedFrequency(column, width) * shiftX / static_cast<double>(width);
            rowPhase[column] = std::polar(1.0, -2.0 * pi * std::remainder(cycles, 1.0));
        }
        for (std::size_t row = 0; row < height; ++row) {
            const double cycles = signedFrequency(row, height) * shiftY / static_cast<double>(height);
            const Complex phaseY = std::polar(1.0, -2.0 * pi * std::remainder(cycles, 1.0));
            for (std::size_t column = 0; column < width; ++column) {
                apply(row * width + column, phaseY * rowPhase[column]);
            }
        }
        return;
    }

    const RadialMask mask(filter, parameters);
    for (std::size_t row = 0; row < height; ++row) {
        const double y = signedFrequency(row, height);
        const bool nyquistY = height % 2 == 0 && row == height / 2;
        for (std::size_t column = 0; column < width; ++column) {
            const double x = signedFrequency(column, width);
            const bool nyquistX = width % 2 == 0 && column == width / 2;
            apply(row * width + column, Complex(mask.passes(x, y, nyquistX, nyquistY) ? 1.0 : 0.0));
        }
    }
}

} // namespace

Coefficients transform(Coefficients data, std::size_t width, std::size_t height,
                       Method method, bool inverse)
{
    validateSize(data, width, height);
    transformAxis(data, width, 1, height, width, method, inverse);
    transformAxis(data, height, width, width, 1, method, inverse);
    const double scale = 1.0 / std::sqrt(static_cast<double>(data.size()));
    for (Complex& value : data) {
        value *= scale;
    }
    return data;
}

std::vector<double> centeredSpectrum(const Coefficients& data, std::size_t width,
                                     std::size_t height)
{
    validateSize(data, width, height);
    std::vector<double> spectrum(data.size());
    double maximum = 0.0;
    for (std::size_t row = 0; row < height; ++row) {
        const std::size_t destinationRow = (row + height / 2) % height;
        for (std::size_t column = 0; column < width; ++column) {
            const std::size_t destinationColumn = (column + width / 2) % width;
            const double value = std::log1p(std::abs(data[row * width + column]));
            spectrum[destinationRow * width + destinationColumn] = value;
            maximum = std::max(maximum, value);
        }
    }
    if (maximum > 0.0) {
        for (double& value : spectrum) {
            value = 255.0 * (value / maximum);
        }
    }
    return spectrum;
}

Coefficients frequencyMask(std::size_t width, std::size_t height, Filter filter,
                           const FilterParameters& parameters)
{
    Coefficients mask(pixelCount(width, height));
    visitMask(width, height, filter, parameters, [&mask](std::size_t index, Complex value) {
        mask[index] = value;
    });
    return mask;
}

void applyMask(Coefficients& data, const Coefficients& mask, Filter filter)
{
    if (data.size() != mask.size()) {
        throw std::invalid_argument("Fourier data and mask sizes must match.");
    }
    if (filter == Filter::PhaseShift) {
        for (std::size_t index = 0; index < data.size(); ++index) {
            data[index] *= mask[index];
        }
    } else {
        for (std::size_t index = 0; index < data.size(); ++index) {
            if (mask[index].real() == 0.0) {
                data[index] = Complex{};
            }
        }
    }
}

} // namespace frequency_filtering
