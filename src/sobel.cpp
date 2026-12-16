#include "sobel.hpp"

#include <algorithm>
#include <cmath>

void sobelRow(const std::uint8_t* above, const std::uint8_t* current, const std::uint8_t* below,
              std::uint8_t* output, int width) {
    // Border rule: the first and last columns have no full 3x3 neighbourhood.
    output[0] = 0;
    output[width - 1] = 0;

    for (int x = 1; x < width - 1; ++x) {
        // Gx: right column minus left column, weights 1-2-1.
        const int gx = (above[x + 1] + 2 * current[x + 1] + below[x + 1])
                     - (above[x - 1] + 2 * current[x - 1] + below[x - 1]);

        // Gy: row below minus row above, weights 1-2-1.
        const int gy = (below[x - 1] + 2 * below[x] + below[x + 1])
                     - (above[x - 1] + 2 * above[x] + above[x + 1]);

        // Adding 0.5 rounds to nearest; min() keeps the value inside 0..255.
        const float magnitude = std::sqrt(static_cast<float>(gx * gx + gy * gy));
        output[x] = static_cast<std::uint8_t>(std::min(magnitude + 0.5f, 255.0f));
    }
}

Image serialSobel(const Image& input) {
    const std::size_t width = input.width;

    // All pixels start at 0, so the first and last rows already follow the border rule.
    Image output{input.width, input.height, std::vector<std::uint8_t>(input.pixels.size(), 0)};

    for (int y = 1; y < input.height - 1; ++y) {
        const std::uint8_t* current = input.pixels.data() + y * width;
        sobelRow(current - width, current, current + width, output.pixels.data() + y * width, input.width);
    }
    return output;
}
