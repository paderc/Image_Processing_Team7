#include "Region_Growing.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <limits>
#include <map>
#include <numeric>
#include <stdexcept>

namespace task3 {
namespace {

constexpr std::array<Seed, 8> neighbors = {{
    {0, -1}, {-1, 0}, {1, 0}, {0, 1},
    {-1, -1}, {1, -1}, {-1, 1}, {1, 1}
}};

struct Region {
    int seed_value = 0;
    std::uint64_t sum = 0;
    std::uint64_t count = 0;

    void add(unsigned char intensity) {
        sum += intensity;
        ++count;
    }

    // Integer endpoints keep thresholds inclusive without floating-point rounding.
    std::array<int, 2> allowed_values(int tolerance) const {
        const int floor_mean = static_cast<int>(sum / count);
        const int ceil_mean = floor_mean + (sum % count != 0);
        return {ceil_mean - tolerance, floor_mean + tolerance};
    }
};

using Pending = std::map<int, std::vector<std::size_t>>;

std::optional<std::size_t> eligible_pending(
    Pending& pending, const LabelImage& labels, const Region& region, int tolerance) {
    const auto limits = region.allowed_values(tolerance);
    auto bucket = pending.lower_bound(limits[0]);
    while (bucket != pending.end() && bucket->first <= limits[1]) {
        auto& candidates = bucket->second;
        while (!candidates.empty()) {
            const std::size_t position = candidates.back();
            candidates.pop_back();
            if (labels[position] == 0) {
                if (candidates.empty()) {
                    pending.erase(bucket);
                }
                return position;
            }
        }
        bucket = pending.erase(bucket);
    }
    return std::nullopt;
}

unsigned int representative(std::vector<unsigned int>& parents, unsigned int label) {
    while (parents[label] != label) {
        parents[label] = parents[parents[label]];
        label = parents[label];
    }
    return label;
}

bool similar_means(const Region& a, const Region& b, int tolerance) {
    const auto floor_a = static_cast<int>(a.sum / a.count);
    const auto floor_b = static_cast<int>(b.sum / b.count);
    const int difference = floor_a - floor_b;
    if (std::abs(difference) != tolerance) {
        return std::abs(difference) < tolerance;
    }

    const auto remainder_a = a.sum % a.count;
    const auto remainder_b = b.sum % b.count;
    constexpr auto max = std::numeric_limits<std::uint64_t>::max();
    if (remainder_a <= max / b.count && remainder_b <= max / a.count) {
        const auto fraction_a = remainder_a * b.count;
        const auto fraction_b = remainder_b * a.count;
        if (tolerance == 0) {
            return fraction_a == fraction_b;
        }
        return difference > 0 ? fraction_a <= fraction_b : fraction_b <= fraction_a;
    }

    const long double fraction_a = static_cast<long double>(remainder_a) / a.count;
    const long double fraction_b = static_cast<long double>(remainder_b) / b.count;
    if (tolerance == 0) {
        return fraction_a == fraction_b;
    }
    return difference > 0 ? fraction_a <= fraction_b : fraction_b <= fraction_a;
}

// Compare the means at the end of growing, then take the transitive closure of
// admissible adjacent pairs. The smallest seed label represents each merged set.
void merge_regions(LabelImage& labels, const std::vector<Region>& regions,
                          int connectivity, int tolerance) {
    std::vector<unsigned int> parents(regions.size());
    std::iota(parents.begin(), parents.end(), 0u);
    constexpr std::array<Seed, 4> forward_neighbors = {{{1, 0}, {0, 1}, {-1, 1}, {1, 1}}};
    const int neighbor_count = connectivity == 4 ? 2 : 4;

    for (int y = 0; y < labels.height(); ++y) {
        for (int x = 0; x < labels.width(); ++x) {
            const unsigned int label = labels(x, y);
            if (label == 0) {
                continue;
            }
            for (int index = 0; index < neighbor_count; ++index) {
                const int nx = x + forward_neighbors[index].x;
                const int ny = y + forward_neighbors[index].y;
                if (nx < 0 || nx >= labels.width() || ny >= labels.height()) {
                    continue;
                }
                const unsigned int other = labels(nx, ny);
                if (other == 0 || other == label) {
                    continue;
                }
                const unsigned int root = representative(parents, label);
                const unsigned int other_root = representative(parents, other);
                if (root != other_root && similar_means(regions[label], regions[other], tolerance)) {
                    parents[std::max(root, other_root)] = std::min(root, other_root);
                }
            }
        }
    }

    for (std::size_t i = 0; i < labels.size(); ++i) {
        if (labels[i] != 0) {
            labels[i] = representative(parents, labels[i]);
        }
    }
}

} // namespace

LabelImage region_grow(const cimg_library::CImg<unsigned char>& gray,
                       const std::vector<Seed>& seeds, const GrowOptions& options) {
    if (gray.is_empty() || gray.depth() != 1 || gray.spectrum() != 1) {
        throw std::invalid_argument("Region growing needs a nonempty 2D grayscale image.");
    }
    if (seeds.empty() || seeds.size() >= std::numeric_limits<unsigned int>::max()) {
        throw std::invalid_argument("Supply at least one seed within the label range.");
    }
    if (options.connectivity != 4 && options.connectivity != 8) {
        throw std::invalid_argument("Connectivity must be 4 or 8.");
    }
    if (options.tolerance < 0 || options.tolerance > 255 ||
        (options.merge_tolerance && (*options.merge_tolerance < 0 || *options.merge_tolerance > 255))) {
        throw std::invalid_argument("Growth and merge tolerances must be within 0 to 255.");
    }
    if (options.criterion != GrowCriterion::Seed && options.criterion != GrowCriterion::Local &&
        options.criterion != GrowCriterion::Mean) {
        throw std::invalid_argument("Unknown region-growing criterion.");
    }

    const int width = gray.width();
    const int height = gray.height();
    LabelImage labels(width, height, 1, 1, 0);
    std::vector<Region> regions(seeds.size() + 1);
    std::deque<std::size_t> frontier;
    const bool uses_mean = options.criterion == GrowCriterion::Mean;
    // Fixed-seed and local criteria only need the queue of accepted positions.
    std::vector<Pending> pending(uses_mean ? regions.size() : 0);

    for (std::size_t index = 0; index < seeds.size(); ++index) {
        const auto [x, y] = seeds[index];
        if (x < 0 || x >= width || y < 0 || y >= height) {
            throw std::invalid_argument("Seed coordinates must lie within the image.");
        }
        if (labels(x, y) != 0) {
            throw std::invalid_argument("Seed coordinates must be distinct.");
        }
        const auto label = static_cast<unsigned int>(index + 1);
        const auto position = static_cast<std::size_t>(y) * width + x;
        labels[position] = label;
        regions[label].seed_value = gray[position];
        regions[label].add(gray[position]);
        frontier.push_back(position);
    }

    while (!frontier.empty()) {
        const std::size_t position = frontier.front();
        frontier.pop_front();
        const int x = static_cast<int>(position % width);
        const int y = static_cast<int>(position / width);
        const unsigned int label = labels[position];
        Region& region = regions[label];
        const int reference = options.criterion == GrowCriterion::Local ? gray[position] : region.seed_value;

        const auto assign = [&](std::size_t next) {
            labels[next] = label;
            region.add(gray[next]);
            frontier.push_back(next);
        };

        for (int index = 0; index < options.connectivity; ++index) {
            const int nx = x + neighbors[index].x;
            const int ny = y + neighbors[index].y;
            if (nx < 0 || nx >= width || ny < 0 || ny >= height) {
                continue;
            }
            const auto next = static_cast<std::size_t>(ny) * width + nx;
            if (labels[next] != 0) {
                continue;
            }
            const int value = gray[next];
            if (uses_mean) {
                const auto limits = region.allowed_values(options.tolerance);
                if (value >= limits[0] && value <= limits[1]) {
                    assign(next);
                } else {
                    pending[label][value].push_back(next);
                }
            } else if (std::abs(value - reference) <= options.tolerance) {
                assign(next);
            }
        }

        // A changing mean can make a previously rejected boundary pixel eligible.
        // Each recovered pixel is itself queued, so an eligible boundary cannot be
        // left behind when the queue runs dry.
        if (uses_mean) {
            const auto next = eligible_pending(pending[label], labels, region, options.tolerance);
            if (next) {
                assign(*next);
            }
        }
    }

    if (options.merge_tolerance) {
        merge_regions(labels, regions, options.connectivity, *options.merge_tolerance);
    }
    return labels;
}

} // namespace task3
