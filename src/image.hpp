#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Grayscale image stored row by row: pixel (x, y) is pixels[y * width + x].
struct Image {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> pixels;
};

// Reads an 8-bit PGM file, either text (P2) or binary (P5).
Image readPgm(const std::string& path);

// Writes a binary (P5) PGM file.
void writePgm(const std::string& path, const Image& image);
