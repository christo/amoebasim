# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

Monte Carlo simulation: 2D grid with color palette that evolves through probabilistic cell swaps.

## Core Algorithm

- Each iteration: randomly select 1 cell, evaluate swaps with 8 neighbors
- Scoring: for each potential swap, calculate:
  1. Count immediate same-color neighbors (8-connectivity) for both pixels
  2. If either has 8 neighbors (fully surrounded), skip flood-fill calculation
  3. Otherwise, calculate sum of resulting contiguous region sizes (flood-fill, 4-connectivity)
  4. Total score = region_score + (neighbor_count * NEIGHBOR_WEIGHT)
- Swap with neighbor yielding highest score; if tied, choose randomly from top scores
- NEIGHBOR_WEIGHT configurable via #define in main.c (default: 8)
- Optimization: neighbor count == 8 means fully surrounded, skip expensive flood-fill

## Implementation Requirements

- Language: C with SDL2
- Build: Makefile
- Performance: critical priority (runtime optimization)
- Input: command-line image file OR random initialization
  - Images must be color-quantized to palette size
- Parameters:
  - Palette size (command line)
  - Dimensions (from image or command line)
  - Frames per display update (default: 1)

## Build Commands

```bash
make              # build project
make clean        # clean build artifacts
./amoebasim <args>  # run simulation
```

## Key Architecture Points

- Flood fill algorithm: `flood_fill_size()` for contiguous region calculation (4-connectivity)
- Neighbor scoring includes both region sizes and immediate adjacency (8-connectivity)
- Image quantization: uses stb_image.h for loading, simple nearest-color matching
- Frame skipping for performance (calculate N iterations, display every Nth)
- Single-file implementation in main.c (~280 LOC)

## Code Structure

- `Grid`: holds width, height, palette, grid data (indices), and reusable visited buffer
- `SWAP(a,b)`: macro for safe cell swapping
- `flood_fill_size()`: recursive 4-connectivity flood fill
- `calculate_region_score()`: temporarily swaps and measures region sizes
- `count_immediate_neighbors()`: static inline 8-connectivity count (returns 8 if fully surrounded)
- `calculate_swap_score()`: combined scoring, skips flood-fill if neighbor_count == 8
- `monte_carlo_step()`: core iteration logic with tie-breaking
- Image loading: stb_image.h (single-header library)
- Palette generation: random or sampled from input image

## Performance Notes

- Use `-f` flag to skip display frames (e.g., `-f 10` for 10x speedup)
- Flood fill is recursive (may stack overflow on very large regions)
- No caching of region calculations between iterations
- Fully surrounded cells skip flood-fill (significant speedup as simulation converges)

## Performance Optimizations

- Reusable visited buffer: allocated once, eliminates malloc/free in hot path
- Inlined neighbor counting: `static inline` for frequently called function
- Cached grid indices: avoid repeated `y * width + x` calculations
- SWAP macro: cleaner, safer swap operations
- Static neighbor offsets: allocated once, not per iteration
- Simplified swap logic: reduced from 3 swaps to 2 in scoring function
