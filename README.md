# Amoeba Sim

Monte Carlo simulation of 2D grid with color evolution.

## Build

```bash
make
```

Requires SDL2 (`brew install sdl2` on macOS).

## Usage

```bash
# Random initialization with defaults (256x256, 16 colors)
./amoebasim

# Custom palette size
./amoebasim -p 32

# Custom dimensions
./amoebasim -w 512 -h 512

# Load from image (auto-quantized to palette)
./amoebasim image.png

# Load from image with custom palette size
./amoebasim -p 8 image.png

# Performance: calculate 10 frames per display update
./amoebasim -f 10
```

## Command Line Options

- `-p N`: Palette size (default: 16)
- `-w N`: Width (default: 256)
- `-h N`: Height (default: 256)
- `-f N`: Frames per display (default: 1, higher = faster)
- `<file>`: Load image file

## Algorithm

Each iteration:
1. Pick random cell
2. Evaluate swaps with 8 neighbors
3. Score = region sizes (flood fill) + immediate neighbor counts
4. Swap with highest-scoring neighbor (random if tied)
