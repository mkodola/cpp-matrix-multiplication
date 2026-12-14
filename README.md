# Matrix multiplication in C++

Semester project for Programming in C/C++ (PCC) at ČVUT FEL. The program compares three algorithms for multiplying square matrices and measures their run time:

- **Naive** – the classic triple loop, O(N³)
- **Parallel** – rows of the result are split across `std::thread::hardware_concurrency()` threads
- **Strassen** – recursive divide and conquer, O(N^2.807), for sizes that are a power of two; it falls back to the naive algorithm at 64×64 and below

Matrices are stored in one contiguous `std::vector<double>` (`matrix.hpp`, `matrix.cpp`); timing uses `std::chrono::high_resolution_clock`. The full write-up in Czech, including measured results up to N = 16384, is in [dokumentace.md](dokumentace.md).

## Build

Requires a C++17 compiler and CMake 3.10+ (the default build type is Release).

```bash
cmake -S . -B build
cmake --build build
```

Or directly with g++:

```bash
g++ -std=c++17 -O3 -pthread main.cpp matrix.cpp -o semestralka
```

## Run

```bash
./semestralka              # interactive menu
./semestralka --help       # help
./semestralka --bench      # benchmark of all three algorithms on random matrices, N = 64 … 2048
./semestralka -n 1024      # one random N×N test (N must be a power of two)
./semestralka test_256.txt # multiply the matrices from a file with all three algorithms
```

The `test_*.txt` files (N = 64 … 4096) hold pairs of matrices: each matrix starts with a `rows cols` line followed by its values. If a file is not found in the current directory, the program also looks in the parent directory, so it works when run from `build/`. The program's console output is in Czech.

Migrated from gitlab.fel.cvut.cz/kodolmyk/semestral_pcc with full history.
