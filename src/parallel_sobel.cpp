#include "parallel_sobel.hpp"

#include "sobel.hpp"

#include <mpi.h>

// Which rows of the full image each rank owns.
struct Strips {
    std::vector<int> rowCount;
    std::vector<int> firstRow;
};

// Splits the rows as evenly as possible: the first (height % ranks) ranks get one extra row.
static Strips splitRows(int height, int ranks) {
    Strips strips;
    int nextRow = 0;
    for (int rank = 0; rank < ranks; ++rank) {
        const int rows = height / ranks + (rank < height % ranks ? 1 : 0);
        strips.rowCount.push_back(rows);
        strips.firstRow.push_back(nextRow);
        nextRow += rows;
    }
    return strips;
}

// Fills the two ghost rows of a strip with the edge rows of the neighbouring strips.
static void exchangeGhostRows(std::uint8_t* strip, std::size_t width, const Strips& strips,
                              int rank, int ranks, MPI_Datatype rowType) {
    const int rows = strips.rowCount[rank];
    const bool hasUpper = rank > 0 && rows > 0;
    const bool hasLower = rank + 1 < ranks && strips.rowCount[rank + 1] > 0;

    // Sending to MPI_PROC_NULL does nothing, so the edge ranks need no special code.
    const int upper = hasUpper ? rank - 1 : MPI_PROC_NULL;
    const int lower = hasLower ? rank + 1 : MPI_PROC_NULL;

    std::uint8_t* upperGhost = strip;
    std::uint8_t* firstOwned = strip + width;
    std::uint8_t* lastOwned = strip + rows * width;
    std::uint8_t* lowerGhost = strip + (rows + 1) * width;

    // My first row goes up, and the lower neighbour's first row arrives from below.
    MPI_Sendrecv(firstOwned, 1, rowType, upper, 0,
                 lowerGhost, 1, rowType, lower, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    // My last row goes down, and the upper neighbour's last row arrives from above.
    MPI_Sendrecv(lastOwned, 1, rowType, lower, 1,
                 upperGhost, 1, rowType, upper, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
}

Image parallelSobel(const Image& input) {
    int rank, ranks;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &ranks);

    // Step 1: every rank learns the image size.
    int size[2] = {input.width, input.height};
    MPI_Bcast(size, 2, MPI_INT, 0, MPI_COMM_WORLD);
    const std::size_t width = size[0];
    const int height = size[1];

    const Strips strips = splitRows(height, ranks);
    const int rows = strips.rowCount[rank];
    const int firstRow = strips.firstRow[rank];

    // One MPI element is one whole image row, so all counts below are in rows.
    MPI_Datatype rowType;
    MPI_Type_contiguous(size[0], MPI_UINT8_T, &rowType);
    MPI_Type_commit(&rowType);

    // Step 2: scatter the strips, leaving one ghost row above and one below.
    std::vector<std::uint8_t> strip((rows + 2) * width);
    MPI_Scatterv(input.pixels.data(), strips.rowCount.data(), strips.firstRow.data(), rowType,
                 strip.data() + width, rows, rowType, 0, MPI_COMM_WORLD);

    // Step 3: get the missing neighbour rows.
    exchangeGhostRows(strip.data(), width, strips, rank, ranks, rowType);

    // Step 4: compute owned rows; the image's first and last rows stay 0.
    std::vector<std::uint8_t> result(rows * width, 0);
    for (int i = 0; i < rows; ++i) {
        const int imageRow = firstRow + i;
        if (imageRow == 0 || imageRow == height - 1) continue;

        const std::uint8_t* current = strip.data() + (i + 1) * width;
        sobelRow(current - width, current, current + width, result.data() + i * width, size[0]);
    }

    // Step 5: gather only the owned rows; ghost rows are never sent back.
    Image output;
    if (rank == 0) output = {size[0], height, std::vector<std::uint8_t>(height * width)};
    MPI_Gatherv(result.data(), rows, rowType,
                output.pixels.data(), strips.rowCount.data(), strips.firstRow.data(), rowType,
                0, MPI_COMM_WORLD);

    MPI_Type_free(&rowType);
    return output;
}
