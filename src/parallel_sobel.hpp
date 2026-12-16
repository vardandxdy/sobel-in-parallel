#pragma once

#include "image.hpp"

// Runs Sobel on all ranks of MPI_COMM_WORLD; every rank must call it.
// Only rank 0 needs a filled input, and only rank 0 gets a filled output.
Image parallelSobel(const Image& input);
