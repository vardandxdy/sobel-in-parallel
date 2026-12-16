#pragma once

// Compares parallel and serial output pixel by pixel; returns true on every rank if all match.
bool runTests();

// Times serial and parallel Sobel on in-memory images, without disk I/O.
void runBenchmark();
