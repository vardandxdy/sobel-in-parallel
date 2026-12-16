#include "checks.hpp"
#include "image.hpp"
#include "parallel_sobel.hpp"

#include <mpi.h>

#include <exception>
#include <iostream>
#include <string>

// Reads the image on rank 0, runs Sobel on all ranks, and writes the result on rank 0.
static void processFile(const std::string& inputPath, const std::string& outputPath) {
    int rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    const Image input = rank == 0 ? readPgm(inputPath) : Image{};
    const Image output = parallelSobel(input);
    if (rank == 0) {
        writePgm(outputPath, output);
        std::cout << "Wrote " << outputPath << " (" << output.width << " x " << output.height << ")\n";
    }
}

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);
    int rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    const std::string mode = argc > 1 ? argv[1] : "";
    int exitCode = 0;

    try {
        if (argc == 2 && mode == "--test") {
            exitCode = runTests() ? 0 : 1;
        } else if (argc == 2 && mode == "--bench") {
            runBenchmark();
        } else if (argc == 3) {
            processFile(argv[1], argv[2]);
        } else {
            if (rank == 0) std::cerr << "Usage: sobel input.pgm output.pgm | --test | --bench\n";
            exitCode = 1;
        }
    } catch (const std::exception& error) {
        // Abort stops all ranks; otherwise the others would wait for rank 0 forever.
        std::cerr << "Error: " << error.what() << '\n';
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    MPI_Finalize();
    return exitCode;
}
