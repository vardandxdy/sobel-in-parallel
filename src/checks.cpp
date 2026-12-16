#include "checks.hpp"

#include "parallel_sobel.hpp"
#include "sobel.hpp"

#include <mpi.h>

#include <algorithm>
#include <cstdio>
#include <random>

// Random pixels make every row different, so a misplaced row cannot go unnoticed.
static Image makeRandomImage(int width, int height) {
    Image image{width, height, std::vector<std::uint8_t>(static_cast<std::size_t>(width) * height)};
    std::mt19937 random(42);
    for (std::uint8_t& pixel : image.pixels) pixel = static_cast<std::uint8_t>(random());
    return image;
}

// Hand-calculated case: pixel = 3x + 4y gives Gx = 24, Gy = 32, magnitude = 40.
static bool kernelIsCorrect() {
    const Image ramp{3, 3, {0, 3, 6, 4, 7, 10, 8, 11, 14}};
    const std::vector<std::uint8_t> expected{0, 0, 0, 0, 40, 0, 0, 0, 0};
    return serialSobel(ramp).pixels == expected;
}

bool runTests() {
    int rank, ranks;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &ranks);

    int passed = 1;
    if (rank == 0) {
        passed = kernelIsCorrect();
        std::printf("ranks=%d  known 3x3 answer  %s\n", ranks, passed ? "OK" : "FAIL");
    }

    // Covers tiny images, fewer rows than ranks, and heights that do not divide evenly.
    const int sizes[][2] = {{1, 1}, {1, 9}, {5, 2}, {200, 3}, {64, 64}, {101, 67}, {640, 479}};
    for (const auto& [width, height] : sizes) {
        const Image input = rank == 0 ? makeRandomImage(width, height) : Image{};
        const Image parallel = parallelSobel(input);
        if (rank != 0) continue;

        const bool same = parallel.pixels == serialSobel(input).pixels;
        std::printf("ranks=%d  %4d x %-4d       %s\n", ranks, width, height, same ? "OK" : "FAIL");
        if (!same) passed = 0;
    }

    MPI_Bcast(&passed, 1, MPI_INT, 0, MPI_COMM_WORLD);
    return passed;
}

// Returns the fastest of 10 runs in milliseconds, which filters out system noise.
template <typename Function>
static double bestTimeMs(Function run) {
    double best = 1e30;
    for (int i = 0; i < 10; ++i) {
        MPI_Barrier(MPI_COMM_WORLD);
        const double start = MPI_Wtime();
        run();
        best = std::min(best, (MPI_Wtime() - start) * 1000);
    }
    return best;
}

void runBenchmark() {
    int rank, ranks;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &ranks);

    for (const int side : {256, 8192}) {
        const Image input = rank == 0 ? makeRandomImage(side, side) : Image{};

        const double serial = bestTimeMs([&] { if (rank == 0) serialSobel(input); });
        const double parallel = bestTimeMs([&] { parallelSobel(input); });

        // Rank 0 finishes last because it gathers the result, so its time is the total time.
        if (rank == 0) {
            std::printf("ranks=%d  %4d x %-4d  serial %8.3f ms  parallel %8.3f ms  speedup %.2fx\n",
                        ranks, side, side, serial, parallel, serial / parallel);
        }
    }
}
