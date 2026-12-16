# How to run

## 1. Install Open MPI (once)

```bash
brew install open-mpi
```

## 2. Run with make

```bash
make demo    # find edges in samples/input.pgm, result: output.png
make test    # check parallel = serial at 1, 2 and 4 processes
make bench   # measure speed at 1, 2 and 4 processes
make clean   # delete built files
```

`make` rebuilds the program by itself when the code changes.

## 3. Or run without make

Build (repeat after every code change):

```bash
mpicxx -std=c++17 -O3 src/*.cpp -o sobel
```

Run:

```bash
mpirun -np 4 ./sobel samples/input.pgm output.pgm   # process an image
mpirun -np 4 ./sobel --test                         # run the checks
mpirun -np 4 ./sobel --bench                        # measure speed
```

`-np 4` is the number of processes. Change it to 1, 2, 6, 8 and so on.

View the result:

```bash
sips -s format png output.pgm --out output.png && open output.png
```

## 4. Use your own photo

```bash
sips -m "/System/Library/ColorSync/Profiles/Generic Gray Profile.icc" -s format pbm photo.jpg --out output.photo.pgm
mpirun -np 4 ./sobel output.photo.pgm output.pgm
sips -s format png output.pgm --out output.png && open output.png
```

`sips` and `open` exist only on macOS. On other systems, use any tool that reads and writes 8-bit PGM files.

## Problems

| Message | Fix |
|---|---|
| `mpicxx: command not found` | Install Open MPI (step 1) |
| `not enough slots available` | Use a smaller `-np`, or add `--oversubscribe` after `mpirun` |
| `is not a PGM file` | Convert the photo first (step 4) |
