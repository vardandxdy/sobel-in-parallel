#pragma once

#include "image.hpp"

// Computes one output row from the input row and its two neighbours.
void sobelRow(const std::uint8_t* above, const std::uint8_t* current, const std::uint8_t* below,
              std::uint8_t* output, int width);

// Runs Sobel on the whole image in one process; border pixels are 0.
Image serialSobel(const Image& input);
