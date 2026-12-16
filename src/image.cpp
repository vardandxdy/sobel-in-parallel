#include "image.hpp"

#include <fstream>
#include <limits>
#include <stdexcept>

// Reads the next header number, skipping "# comment" lines.
static int readHeaderNumber(std::istream& file) {
    while ((file >> std::ws) && file.peek() == '#') {
        file.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
    int value = 0;
    file >> value;
    return value;
}

Image readPgm(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("cannot open " + path);

    std::string format;
    file >> format;
    if (format != "P2" && format != "P5") throw std::runtime_error(path + " is not a PGM file");

    Image image;
    image.width = readHeaderNumber(file);
    image.height = readHeaderNumber(file);
    const int maxValue = readHeaderNumber(file);
    if (!file || image.width <= 0 || image.height <= 0 || maxValue != 255) {
        throw std::runtime_error(path + " must be a non-empty 8-bit PGM (max value 255)");
    }

    image.pixels.resize(static_cast<std::size_t>(image.width) * image.height);
    if (format == "P5") {
        file.get();  // exactly one whitespace byte separates the header from the pixels
        file.read(reinterpret_cast<char*>(image.pixels.data()), image.pixels.size());
    } else {
        for (std::uint8_t& pixel : image.pixels) {
            int value = 0;
            file >> value;
            pixel = static_cast<std::uint8_t>(value);
        }
    }
    if (!file) throw std::runtime_error(path + " has missing or invalid pixels");
    return image;
}

void writePgm(const std::string& path, const Image& image) {
    std::ofstream file(path, std::ios::binary);
    file << "P5\n" << image.width << ' ' << image.height << "\n255\n";
    file.write(reinterpret_cast<const char*>(image.pixels.data()), image.pixels.size());
    file.close();
    if (!file) throw std::runtime_error("cannot write " + path);
}
