CXX = mpicxx
CXXFLAGS = -std=c++17 -O3 -Wall -Wextra

sobel: $(wildcard src/*.cpp src/*.hpp)
	$(CXX) $(CXXFLAGS) src/*.cpp -o $@

# Runs Sobel on the sample image and converts the result to PNG for viewing.
demo: sobel
	mpirun -np 4 ./sobel samples/input.pgm output.pgm
	sips -s format png output.pgm --out output.png

# Stops at the first rank count that fails.
test: sobel
	for n in 1 2 4; do mpirun -np $$n ./sobel --test || exit 1; done

bench: sobel
	for n in 1 2 4; do mpirun -np $$n ./sobel --bench || exit 1; done

clean:
	rm -f sobel output.pgm output.png

.PHONY: demo test bench clean
