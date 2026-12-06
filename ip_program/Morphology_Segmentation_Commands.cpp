#include "Morphology_Segmentation_Commands.h"

#include "Morphology/Morphology.h"
#include "Segmentation/Region_Growing.h"

#include <array>
#include <charconv>
#include <chrono>
#include <fstream>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

void task3::print_command_help() {
    std::cout <<
        "Task 3 commands\n"
        "  ip_program --morph <dilate|erode|open|close|hmt> <input.bmp> <output.bmp>\n"
        "              [--element cross|square|horizontal|vertical] [--foreground white|black]\n"
        "  ip_program --m3 <input.bmp> <output.bmp> [--seed x,y]\n"
        "           [--element cross|square|horizontal|vertical] [--foreground white|black]\n"
        "  ip_program --grow <input.bmp> <overlay.bmp> --seed x,y [--seed x,y ...]\n"
        "             [--tolerance 0..255] [--criterion seed|local|mean] [--connectivity 4|8]\n"
        "             [--merge 0..255] [--labels output.pgm]\n"
        "  Add --timer or -t to print algorithm runtime in milliseconds.\n"
        "  Coordinates start at (0,0) in the top-left. M3 defaults to square (iii).\n"
        "  Basic morphology defaults to cross. HMT uses its top-left corner pattern.\n";
}

namespace {

using task3::GrowCriterion;
using task3::GrowOptions;
using task3::LabelImage;
using task3::Mask;
using task3::Seed;

int parse_number(std::string_view text, const char* option) {
    int number = 0;
    const auto result = std::from_chars(text.data(), text.data() + text.size(), number);
    if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) {
        throw std::invalid_argument(std::string(option) + " expects an integer");
    }
    return number;
}

Seed parse_seed(std::string_view value) {
    const auto comma = value.find(',');
    if (comma == std::string_view::npos) {
        throw std::invalid_argument("--seed expects x,y");
    }
    return {parse_number(value.substr(0, comma), "seed x"),
            parse_number(value.substr(comma + 1), "seed y")};
}

std::string_view option_value(int argc, char* argv[], int& index) {
    if (index + 1 >= argc || std::string_view(argv[index + 1]).substr(0, 2) == "--") {
        throw std::invalid_argument(std::string(argv[index]) + " requires a value");
    }
    return argv[++index];
}

void print_time(std::chrono::steady_clock::time_point start, bool enabled) {
    if (enabled) {
        const auto milliseconds = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start);
        std::cout << "Algorithm time: " << milliseconds.count() << " ms\n";
    }
}

void run_morphology(int argc, char* argv[], bool component) {
    const int input_index = component ? 2 : 3;
    const int output_index = input_index + 1;
    if (argc <= output_index) {
        throw std::invalid_argument("expected an input and output image path");
    }
    const std::string_view operation = component ? "m3" : argv[2];
    std::optional<std::string_view> element_name;
    std::optional<Seed> seed;
    bool white_foreground = true;
    bool timer = false;
    for (int index = output_index + 1; index < argc; ++index) {
        const std::string_view option = argv[index];
        if (option == "--timer" || option == "-t") {
            timer = true;
        } else if (option == "--element" && operation != "hmt") {
            element_name = option_value(argc, argv, index);
        } else if (option == "--foreground") {
            const auto polarity = option_value(argc, argv, index);
            if (polarity != "white" && polarity != "black") {
                throw std::invalid_argument("--foreground expects white or black");
            }
            white_foreground = polarity == "white";
        } else if (option == "--seed" && component && !seed) {
            seed = parse_seed(option_value(argc, argv, index));
        } else {
            throw std::invalid_argument("unexpected option: " + std::string(option));
        }
    }

    const auto mask = task3::to_binary_mask(Mask(argv[input_index]), white_foreground);
    if (component && !seed) {
        std::cout << "Seed x,y (image " << mask.width() << " by " << mask.height() << "): "
                  << std::flush;
        std::string input;
        if (!std::getline(std::cin, input)) {
            throw std::invalid_argument("a seed is required. Use --seed x,y");
        }
        seed = parse_seed(input);
    }

    const auto element = task3::make_element(element_name.value_or(component ? "square" : "cross"));
    const auto start = std::chrono::steady_clock::now();
    Mask output;
    std::optional<std::size_t> iterations;
    if (component) {
        auto result = task3::connected_component(mask, {seed->x, seed->y}, element);
        output = std::move(result.mask);
        iterations = result.iterations;
    } else if (operation == "dilate") {
        output = task3::dilate(mask, element);
    } else if (operation == "erode") {
        output = task3::erode(mask, element);
    } else if (operation == "open") {
        output = task3::opening(mask, element);
    } else if (operation == "close") {
        output = task3::closing(mask, element);
    } else if (operation == "hmt") {
        output = task3::hit_miss(mask, task3::corner_element());
    } else {
        throw std::invalid_argument("unknown morphology operation: " + std::string(operation));
    }
    print_time(start, timer);
    const auto foreground = task3::restore_mask_polarity(output, white_foreground);
    output.save_bmp(argv[output_index]);
    std::cout << "Foreground pixels: " << foreground << '\n';
    if (iterations) {
        std::cout << "Fixed-point iteration: " << *iterations << '\n';
    }
}

GrowCriterion parse_criterion(std::string_view name) {
    if (name == "seed") {
        return GrowCriterion::Seed;
    }
    if (name == "local") {
        return GrowCriterion::Local;
    }
    if (name == "mean") {
        return GrowCriterion::Mean;
    }
    throw std::invalid_argument("--criterion expects seed, local, or mean");
}

// Binary PGM stores 16-bit labels in network byte order, with 0 reserved for background.
void save_labels(const LabelImage& labels, const std::string& filename) {
    std::ofstream stream(filename, std::ios::binary);
    if (!stream) {
        throw std::runtime_error("could not open label output: " + filename);
    }
    stream << "P5\n" << labels.width() << ' ' << labels.height() << "\n65535\n";
    std::vector<unsigned char> row(static_cast<std::size_t>(labels.width()) * 2);
    for (int y = 0; y < labels.height(); ++y) {
        for (int x = 0; x < labels.width(); ++x) {
            const auto label = labels(x, y);
            const auto offset = static_cast<std::size_t>(x) * 2;
            row[offset] = static_cast<unsigned char>(label >> 8);
            row[offset + 1] = static_cast<unsigned char>(label & 0xff);
        }
        stream.write(reinterpret_cast<const char*>(row.data()), row.size());
    }
    stream.close();
    if (!stream) {
        throw std::runtime_error("could not write label output: " + filename);
    }
}

Mask render_overlay(const Mask& gray, const LabelImage& labels) {
    constexpr std::array<std::array<unsigned char, 3>, 8> palette{{
        {41, 176, 249}, {255, 155, 57}, {90, 205, 134}, {220, 108, 215},
        {255, 223, 81}, {88, 210, 201}, {246, 115, 122}, {173, 144, 247}
    }};
    Mask output(gray.width(), gray.height(), 1, 3);
    const auto count = gray.size();
    for (std::size_t index = 0; index < count; ++index) {
        const unsigned int label = labels[index];
        for (std::size_t channel = 0; channel < 3; ++channel) {
            output[channel * count + index] = label == 0 ? gray[index] :
                static_cast<unsigned char>((gray[index] + 2 * palette[(label - 1) % palette.size()][channel]) / 3);
        }
    }
    return output;
}

void run_segmentation(int argc, char* argv[]) {
    if (argc < 4) {
        throw std::invalid_argument("expected an input and output image path");
    }
    std::vector<Seed> seeds;
    GrowOptions options;
    std::optional<std::string> label_file;
    bool timer = false;
    for (int index = 4; index < argc; ++index) {
        const std::string_view option = argv[index];
        if (option == "--timer" || option == "-t") {
            timer = true;
        } else if (option == "--seed") {
            seeds.push_back(parse_seed(option_value(argc, argv, index)));
        } else if (option == "--criterion") {
            options.criterion = parse_criterion(option_value(argc, argv, index));
        } else if (option == "--tolerance") {
            options.tolerance = parse_number(option_value(argc, argv, index), "--tolerance");
        } else if (option == "--connectivity") {
            options.connectivity = parse_number(option_value(argc, argv, index), "--connectivity");
        } else if (option == "--merge") {
            options.merge_tolerance = parse_number(option_value(argc, argv, index), "--merge");
        } else if (option == "--labels") {
            label_file = option_value(argc, argv, index);
        } else {
            throw std::invalid_argument("unexpected option: " + std::string(option));
        }
    }
    if (label_file && seeds.size() > 65535) {
        throw std::invalid_argument("PGM output supports up to 65535 seed labels");
    }
    const auto gray = task3::to_grayscale(Mask(argv[2]));
    const auto start = std::chrono::steady_clock::now();
    const auto labels = task3::region_grow(gray, seeds, options);
    print_time(start, timer);
    render_overlay(gray, labels).save_bmp(argv[3]);
    if (label_file) {
        save_labels(labels, *label_file);
    }
    std::vector<std::size_t> areas(seeds.size() + 1);
    for (auto label : labels) {
        ++areas[label];
    }
    std::cout << "Unassigned pixels: " << areas[0] << '\n';
    for (std::size_t label = 1; label < areas.size(); ++label) {
        if (areas[label] != 0) {
            std::cout << "Region " << label << ": " << areas[label] << " pixels\n";
        }
    }
}

} // namespace

bool task3::try_command(int argc, char* argv[]) {
    if (argc < 2) {
        return false;
    }
    std::string_view command(argv[1]);
    if (command.starts_with("--")) {
        command.remove_prefix(2);
    }

    if (command != "morph" && command != "m3" && command != "grow") {
        return false;
    }
    cimg_library::cimg::exception_mode(1);

    if (command == "grow") {
        run_segmentation(argc, argv);
    } else {
        run_morphology(argc, argv, command == "m3");
    }
    return true;
}
