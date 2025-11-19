CC = gcc
CFLAGS = -O3 -Wall -Wextra -std=c99
TARGET = amoebasim

# Detect OS for SDL2 paths
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    # macOS with homebrew
    SDL2_CFLAGS = $(shell sdl2-config --cflags)
    SDL2_LDFLAGS = $(shell sdl2-config --libs)
else
    # Linux
    SDL2_CFLAGS = $(shell sdl2-config --cflags)
    SDL2_LDFLAGS = $(shell sdl2-config --libs)
endif

all: $(TARGET)

$(TARGET): main.c stb_image.h
	$(CC) $(CFLAGS) $(SDL2_CFLAGS) -o $(TARGET) main.c $(SDL2_LDFLAGS) -lm

clean:
	rm -f $(TARGET)

.PHONY: all clean
