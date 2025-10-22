#include "ws2812.h"

uint32_t pixels[MATRIX_SIZE]; // globalny bufor

#ifdef PICO_DEFAULT_WS2812_PIN
#define WS2812_PIN PICO_DEFAULT_WS2812_PIN
#else
// default to pin 2 if the board doesn't have a default WS2812 pin defined
#define WS2812_PIN 2
#endif

// Check the pin is compatible with the platform
#if WS2812_PIN >= NUM_BANK0_GPIOS
#error Attempting to use a pin>=32 on a platform that does not support it
#endif

void put_pixel(PIO pio, uint sm, uint32_t pixel_grb) { pio_sm_put_blocking(pio, sm, pixel_grb << 8u); }

uint32_t urgb_u32(uint8_t r, uint8_t g, uint8_t b) {
  return ((uint32_t)(r) << 8) | ((uint32_t)(g) << 16) | (uint32_t)(b);
}

uint32_t urgbw_u32(uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
  return ((uint32_t)(r) << 8) | ((uint32_t)(g) << 16) | ((uint32_t)(w) << 24) | (uint32_t)(b);
}

void pattern_snakes(PIO pio, uint sm, uint len, uint t) {
  for (uint i = 0; i < len; ++i) {
    uint x = (i + (t >> 1)) % 64;
    if (x < 10)
      put_pixel(pio, sm, urgb_u32(0xff, 0, 0));
    else if (x >= 15 && x < 25)
      put_pixel(pio, sm, urgb_u32(0, 0xff, 0));
    else if (x >= 30 && x < 40)
      put_pixel(pio, sm, urgb_u32(0, 0, 0xff));
    else
      put_pixel(pio, sm, 0);
  }
}

void pattern_random(PIO pio, uint sm, uint len, uint t) {
  if (t % 8)
    return;
  for (uint i = 0; i < len; ++i)
    put_pixel(pio, sm, rand());
}

void pattern_sparkle(PIO pio, uint sm, uint len, uint t) {
  if (t % 8)
    return;
  for (uint i = 0; i < len; ++i)
    put_pixel(pio, sm, rand() % 16 ? 0 : 0xffffffff);
}

void pattern_greys(PIO pio, uint sm, uint len, uint t) {
  uint max = 100; // let's not draw too much current!
  t %= max;
  for (uint i = 0; i < len; ++i) {
    put_pixel(pio, sm, t * 0x10101);
    if (++t >= max)
      t = 0;
  }
}

const pattern_entry_t pattern_table[] = {
    {pattern_snakes, "Snakes!"},
    {pattern_random, "Random data"},
    {pattern_sparkle, "Sparkles"},
    {pattern_greys, "Greys"},
};

void clear_matrix() {
  for (int i = 0; i < MATRIX_SIZE; ++i)
    pixels[i] = 0;
}

void fill_matrix(uint8_t r, uint8_t g, uint8_t b) {
  uint32_t color = urgb_u32(r, g, b);
  for (int i = 0; i < MATRIX_SIZE; ++i)
    pixels[i] = color;
}

uint get_pixel_index(uint x, uint y) {
  uint idx = x + y * 4;
  return idx;
}

// aktualizuj WS2812 (wyślij całą macierz)
void show_matrix(PIO pio, uint sm) {

  for (int i = 0; i < MATRIX_SIZE; ++i)
    put_pixel(pio, sm, pixels[i]);
  sleep_us(60); // czas resetu WS2812 (~50 µs)
}

// ustaw pojedynczy piksel i odśwież macierz
void set_single_pixel_rgb(PIO pio, uint sm, uint y, uint x, uint8_t r, uint8_t g, uint8_t b) {
  if (x >= MATRIX_WIDTH || y >= MATRIX_HEIGHT)
    return;

  uint index = get_pixel_index(x, y);
  pixels[index] = urgb_u32(r, g, b);

  show_matrix(pio, sm);
}

void set_single_pixel_rgb_idx(pio_hw_t *pio, uint sm, uint idx, char r_hex[3], char g_hex[3], char b_hex[3]) {
  if (idx >= MATRIX_SIZE)
    return;

  // konwersja hex na uint8_t
  uint8_t r = (uint8_t)strtoul(r_hex, NULL, 16);
  uint8_t g = (uint8_t)strtoul(g_hex, NULL, 16);
  uint8_t b = (uint8_t)strtoul(b_hex, NULL, 16);

  // ustawienie piksela w buforze
  pixels[idx] = urgb_u32(r, g, b);

  // odświeżenie matrycy
  show_matrix(pio, sm);
}