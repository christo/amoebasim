#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define NEIGHBOR_WEIGHT 18
#define SWAP(a, b) do { uint8_t _tmp = (a); (a) = (b); (b) = _tmp; } while(0)

typedef struct {
    uint8_t r, g, b;
} Color;

typedef struct {
    int width;
    int height;
    int palette_size;
    Color *palette;
    uint8_t *grid;  // indices into palette
    bool *visited;  // reusable buffer for flood fill
} Grid;

// Flood fill to calculate region size (4-connectivity)
int flood_fill_size(Grid *grid, bool *visited, int x, int y, uint8_t color) {
    if (x < 0 || x >= grid->width || y < 0 || y >= grid->height)
        return 0;
    if (visited[y * grid->width + x])
        return 0;
    if (grid->grid[y * grid->width + x] != color)
        return 0;

    visited[y * grid->width + x] = true;
    int size = 1;
    size += flood_fill_size(grid, visited, x + 1, y, color);
    size += flood_fill_size(grid, visited, x - 1, y, color);
    size += flood_fill_size(grid, visited, x, y + 1, color);
    size += flood_fill_size(grid, visited, x, y - 1, color);
    return size;
}

// Calculate sum of all region sizes after a swap
int calculate_region_score(Grid *grid, int x1, int y1, int x2, int y2) {
    int idx1 = y1 * grid->width + x1;
    int idx2 = y2 * grid->width + x2;

    // Temporarily swap
    SWAP(grid->grid[idx1], grid->grid[idx2]);

    uint8_t color1 = grid->grid[idx1];
    uint8_t color2 = grid->grid[idx2];

    // Calculate region sizes for both affected pixels
    memset(grid->visited, 0, grid->width * grid->height);
    int score = flood_fill_size(grid, grid->visited, x1, y1, color1);

    memset(grid->visited, 0, grid->width * grid->height);
    score += flood_fill_size(grid, grid->visited, x2, y2, color2);

    // Swap back
    SWAP(grid->grid[idx1], grid->grid[idx2]);

    return score;
}

// Count immediate same-color neighbors (8-connectivity)
static inline int count_immediate_neighbors(Grid *grid, int x, int y) {
    int width = grid->width;
    int height = grid->height;
    uint8_t *g = grid->grid;
    uint8_t color = g[y * width + x];
    int count = 0;

    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0) continue;
            int nx = x + dx, ny = y + dy;
            if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                if (g[ny * width + nx] == color)
                    count++;
            }
        }
    }
    return count;
}

// Calculate total score for a potential swap
int calculate_swap_score(Grid *grid, int x1, int y1, int x2, int y2) {
    int idx1 = y1 * grid->width + x1;
    int idx2 = y2 * grid->width + x2;

    // Temporarily swap to count neighbors in post-swap state
    SWAP(grid->grid[idx1], grid->grid[idx2]);

    // Count immediate neighbors
    int n1 = count_immediate_neighbors(grid, x1, y1);
    int n2 = count_immediate_neighbors(grid, x2, y2);
    int neighbor_score = n1 + n2;

    // Swap back to original state
    SWAP(grid->grid[idx1], grid->grid[idx2]);

    // Calculate region score if neither cell fully surrounded
    int region_score = 0;
    if (n1 < 8 || n2 < 8) {
        region_score = calculate_region_score(grid, x1, y1, x2, y2);
    }

    return region_score + (neighbor_score * NEIGHBOR_WEIGHT);
}

// Perform one Monte Carlo iteration
void monte_carlo_step(Grid *grid) {
    static const int neighbors[8][2] = {{-1,-1},{0,-1},{1,-1},{-1,0},{1,0},{-1,1},{0,1},{1,1}};

    int x = rand() % grid->width;
    int y = rand() % grid->height;
    int idx = y * grid->width + x;

    // Calculate score for no swap (current state)
    int neighbor_count = count_immediate_neighbors(grid, x, y);
    int no_swap_score = neighbor_count * NEIGHBOR_WEIGHT;

    // Only calculate region score if not fully surrounded (< 8 neighbors)
    if (neighbor_count < 8) {
        memset(grid->visited, 0, grid->width * grid->height);
        no_swap_score += flood_fill_size(grid, grid->visited, x, y, grid->grid[idx]);
    }

    int best_score = no_swap_score;
    int best_dx = 0, best_dy = 0;
    int tie_count = 1;

    // Evaluate all 8 neighbors
    for (int i = 0; i < 8; i++) {
        int nx = x + neighbors[i][0];
        int ny = y + neighbors[i][1];

        if (nx < 0 || nx >= grid->width || ny < 0 || ny >= grid->height)
            continue;

        int score = calculate_swap_score(grid, x, y, nx, ny);

        if (score > best_score) {
            best_score = score;
            best_dx = neighbors[i][0];
            best_dy = neighbors[i][1];
            tie_count = 1;
        } else if (score == best_score) {
            tie_count++;
            if (rand() % tie_count == 0) {
                best_dx = neighbors[i][0];
                best_dy = neighbors[i][1];
            }
        }
    }

    // Perform swap if better than no swap
    if (best_dx != 0 || best_dy != 0) {
        int nx = x + best_dx;
        int ny = y + best_dy;
        SWAP(grid->grid[idx], grid->grid[ny * grid->width + nx]);
    }
}

// Quantize image to palette
void quantize_image(uint8_t *image_data, int width, int height,
                   Color *palette, int palette_size, uint8_t *grid) {
    for (int i = 0; i < width * height; i++) {
        int r = image_data[i * 3 + 0];
        int g = image_data[i * 3 + 1];
        int b = image_data[i * 3 + 2];

        // Find closest palette color
        int min_dist = INT32_MAX;
        int best_idx = 0;
        for (int j = 0; j < palette_size; j++) {
            int dr = r - palette[j].r;
            int dg = g - palette[j].g;
            int db = b - palette[j].b;
            int dist = dr*dr + dg*dg + db*db;
            if (dist < min_dist) {
                min_dist = dist;
                best_idx = j;
            }
        }
        grid[i] = best_idx;
    }
}

// Generate random palette
void generate_random_palette(Color *palette, int size) {
    for (int i = 0; i < size; i++) {
        palette[i].r = rand() % 256;
        palette[i].g = rand() % 256;
        palette[i].b = rand() % 256;
    }
}

// Build palette from image (k-means-like simple approach)
void build_palette_from_image(uint8_t *image_data, int width, int height,
                             Color *palette, int palette_size) {
    // Simple approach: sample uniformly from image
    int step = (width * height) / palette_size;
    if (step < 1) step = 1;

    for (int i = 0; i < palette_size; i++) {
        int idx = (i * step) % (width * height);
        palette[i].r = image_data[idx * 3 + 0];
        palette[i].g = image_data[idx * 3 + 1];
        palette[i].b = image_data[idx * 3 + 2];
    }
}

int main(int argc, char *argv[]) {
    srand(time(NULL));

    // Default parameters
    int width = 256, height = 256;
    int palette_size = 4;
    int frames_per_display = 100;
    char *image_file = NULL;

    // Parse command line
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            palette_size = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-f") == 0 && i + 1 < argc) {
            frames_per_display = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-w") == 0 && i + 1 < argc) {
            width = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-h") == 0 && i + 1 < argc) {
            height = atoi(argv[++i]);
        } else {
            image_file = argv[i];
        }
    }

    // Initialize grid
    Grid grid;
    grid.palette_size = palette_size;
    grid.palette = malloc(palette_size * sizeof(Color));

    // Load image or initialize random
    if (image_file) {
        int channels;
        uint8_t *image_data = stbi_load(image_file, &width, &height, &channels, 3);
        if (!image_data) {
            fprintf(stderr, "Failed to load image: %s\n", image_file);
            return 1;
        }

        grid.width = width;
        grid.height = height;
        grid.grid = malloc(width * height);

        build_palette_from_image(image_data, width, height, grid.palette, palette_size);
        quantize_image(image_data, width, height, grid.palette, palette_size, grid.grid);

        stbi_image_free(image_data);
    } else {
        grid.width = width;
        grid.height = height;
        grid.grid = malloc(width * height);

        generate_random_palette(grid.palette, palette_size);
        for (int i = 0; i < width * height; i++) {
            grid.grid[i] = rand() % palette_size;
        }
    }

    // Allocate reusable visited buffer
    grid.visited = malloc(width * height * sizeof(bool));

    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("Amoeba Sim",
        SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
        width, height, SDL_WINDOW_SHOWN);

    if (!window) {
        fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_RaiseWindow(window);

    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        fprintf(stderr, "Renderer creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_Texture *texture = SDL_CreateTexture(renderer,
        SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING,
        width, height);

    if (!texture) {
        fprintf(stderr, "Texture creation failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Main loop
    bool running = true;
    SDL_Event event;
    uint8_t *pixels = malloc(width * height * 3);

    // Initial render
    for (int i = 0; i < width * height; i++) {
        uint8_t idx = grid.grid[i];
        pixels[i * 3 + 0] = grid.palette[idx].r;
        pixels[i * 3 + 1] = grid.palette[idx].g;
        pixels[i * 3 + 2] = grid.palette[idx].b;
    }
    SDL_UpdateTexture(texture, NULL, pixels, width * 3);
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
        }

        // Perform Monte Carlo steps
        for (int i = 0; i < frames_per_display; i++) {
            monte_carlo_step(&grid);
        }

        // Render
        for (int i = 0; i < width * height; i++) {
            uint8_t idx = grid.grid[i];
            pixels[i * 3 + 0] = grid.palette[idx].r;
            pixels[i * 3 + 1] = grid.palette[idx].g;
            pixels[i * 3 + 2] = grid.palette[idx].b;
        }

        SDL_UpdateTexture(texture, NULL, pixels, width * 3);
        SDL_RenderClear(renderer);
        SDL_RenderCopy(renderer, texture, NULL, NULL);
        SDL_RenderPresent(renderer);

        SDL_Delay(16);  // ~60 FPS
    }

    // Cleanup
    free(pixels);
    free(grid.grid);
    free(grid.palette);
    free(grid.visited);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
