# Parallel Sobel Edge Detection (C++17 + Open MPI)

```bash
make demo && open output.png   # find edges in the sample photo with 4 processes
make test                      # check parallel = serial at 1, 2 and 4 processes
make bench                     # measure speed, without disk I/O
```

All commands, without make too: [RUN.md](RUN.md)

## Video explanation

[![Animated preview of the video](video_explanation/preview.gif)](video_explanation/parallel_sobel.mp4)

This is a short preview. **Click it to open the full video** (5 min, no sound).

## Result

| Input | Output |
|---|---|
| ![input](docs/input.png) | ![output](docs/output.png) |

**Idea:** cut the image into horizontal strips, find edges in all strips at the same time, join the results.

## Formula

An edge is a place where brightness changes quickly. Sobel measures the left-right change $G_x$ and the up-down change $G_y$ in the 3×3 pixels around each pixel ($*$ means: multiply the matching cells and add them up):

$$
G_x = \begin{bmatrix} -1 & 0 & 1 \\ -2 & 0 & 2 \\ -1 & 0 & 1 \end{bmatrix} * I
\qquad
G_y = \begin{bmatrix} -1 & -2 & -1 \\ 0 & 0 & 0 \\ 1 & 2 & 1 \end{bmatrix} * I
\qquad
G = \min\left(255, \sqrt{G_x^2 + G_y^2}\right)
$$

**Border rule:** pixels on the outer edge of the image are always 0.

## How it runs in parallel

Example: 10 rows, 4 processes (ranks).

```
            Scatterv            Sendrecv              Sobel       Gatherv
          ┌► rank 0: rows 0-2 ─┐ swap                 compute ─┐
 image ───┼► rank 1: rows 3-5 ─┤ edge rows with       compute ─┼──► result
 (rank 0) ├► rank 2: rows 6-7 ─┤ the ranks above      compute ─┤    (rank 0)
          └► rank 3: rows 8-9 ─┘ and below            compute ─┘
```

1. **`MPI_Bcast`**: rank 0 sends the image size to everyone.
2. **`MPI_Scatterv`**: each rank gets its strip. If rows do not divide evenly, the first ranks get one extra.
3. **`MPI_Sendrecv`**: neighbours swap one row, because row 3 needs row 2, which another rank owns:
   ```
   rank 0: [0 1 2] ── row 2 ──► rank 1
   rank 0          ◄── row 3 ── rank 1: [3 4 5]
   ```
4. **Compute**: every rank runs the same `sobelRow` function on its own rows.
5. **`MPI_Gatherv`**: rank 0 collects only the owned rows, not the borrowed ones.

## Processes and CPU cores

![One mpirun job starts 4 processes, and each runs on its own CPU core](docs/cores.svg)

- **Job:** one `mpirun` command. `-np 4` means it starts 4 copies of the program.
- **Process (rank):** one running copy. It has its own memory, so data moves only through MPI messages.
- **Core:** the part of the CPU that does the work. 4 processes on 4 cores really compute at the same moment.
- **Who picks the core?** The operating system.
- **Limit:** by default Open MPI allows one process per core.

## Speed (8192×8192 image)

Measured on an 18-core CPU. Results differ between computers.

| Ranks | Serial | Parallel | Speedup |
|---|---|---|---|
| 1 | 26.1 ms | 26.6 ms | 0.98× |
| 2 | 26.3 ms | 15.2 ms | 1.72× |
| 4 | 26.4 ms | 10.0 ms | 2.63× |
| 8 | 26.8 ms | 7.8 ms | 3.44× |
| 12 | 28.6 ms | 6.7 ms | 4.25× |
| 18 | 31.4 ms | 8.0 ms | 3.93× |

**Why not 4× with 4 ranks?** Rank 0 still has to send out and collect the whole image.

**More processes are not always faster:** 18 ranks were slower than 12 in every run.

## Credits

- Sample photo: NASA portrait of Eileen Collins, public domain, from scikit-image.
- Photo in the video: coffee cup by Rachel Michetti, CC0, from scikit-image.
