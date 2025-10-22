/**
 * @file ws2812_test.h
 * @brief Header file for WS2812 test patterns on Raspberry Pi Pico
 *
 * Based on Raspberry Pi Pico SDK example.
 * Provides pattern generator prototypes and configuration macros.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef WS2812_TEST_H
#define WS2812_TEST_H

#include "hardware/pio.h"
#include "pico/stdlib.h"
#include "ws2812.h"
#include "ws2812.pio.h"
#include <cstdint>
#include <cstdlib> // dla rand() i strtoul()

#define MATRIX_WIDTH 4
#define MATRIX_HEIGHT 4
#define MATRIX_SIZE (MATRIX_WIDTH * MATRIX_HEIGHT)

// === Configuration ===
#define IS_RGBW false
#define NUM_PIXELS 16

#ifdef PICO_DEFAULT_WS2812_PIN
#define WS2812_PIN PICO_DEFAULT_WS2812_PIN
#else
#define WS2812_PIN 2
#endif

// === Helper functions ===

/**
 * @brief Send a 24-bit GRB color value to the WS2812 LED chain.
 * @param pio Pointer to PIO instance.
 * @param sm  State machine number.
 * @param pixel_grb 32-bit GRB value (use urgb_u32 or urgbw_u32 to construct).
 */
void put_pixel(PIO pio, uint sm, uint32_t pixel_grb);

/**
 * @brief Pack RGB bytes into a 32-bit GRB format for WS2812.
 */
uint32_t urgb_u32(uint8_t r, uint8_t g, uint8_t b);

/**
 * @brief Pack RGBW bytes into a 32-bit GRBW format for RGBW WS2812.
 */
uint32_t urgbw_u32(uint8_t r, uint8_t g, uint8_t b, uint8_t w);

// === Pattern prototypes ===

/**
 * @brief "Snakes" pattern: moving colored blocks.
 */
void pattern_snakes(PIO pio, uint sm, uint len, uint t);

/**
 * @brief Random colors pattern.
 */
void pattern_random(PIO pio, uint sm, uint len, uint t);

/**
 * @brief Sparkle pattern: random white flashes.
 */
void pattern_sparkle(PIO pio, uint sm, uint len, uint t);

/**
 * @brief Greyscale gradient pattern.
 */
void pattern_greys(PIO pio, uint sm, uint len, uint t);

/**
 * @brief Pattern function type definition.
 */
typedef void (*pattern)(PIO pio, uint sm, uint len, uint t);

/**
 * @brief Pattern table entry structure.
 */
typedef struct {
  pattern pat;
  const char *name;
} pattern_entry_t;

// === Global pattern table ===
extern const pattern_entry_t pattern_table[];
extern uint32_t pixels[MATRIX_SIZE];

uint get_pixel_index(uint x, uint y);

void set_single_pixel_rgb(PIO pio, uint sm, uint x, uint y, uint8_t r, uint8_t g, uint8_t b);
void set_single_pixel_rgb_idx(pio_hw_t *pio, uint sm, uint idx, char r_hex[3], char g_hex[3], char b_hex[3]);
void clear_matrix();
void fill_matrix(uint8_t r, uint8_t g, uint8_t b);

#endif // WS2812_TEST_H