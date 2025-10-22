#include "buttons.h"
#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "hardware/uart.h"
#include "hardware/watchdog.h"
#include "led.h"
#include "pico/aon_timer.h"
#include "pico/binary_info.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include "rs485.h"
#include "ssd1306_i2c.h"
#include "terminal.h"
#include "ws2812.h"
#include "ws2812.pio.h" //musi być dołączony aby CMake wygenerował plik nagłówkowy
#include <memory.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void system_init(void) {
  stdio_init_all();
  if (watchdog_caused_reboot()) {
    printf("Watchdog reset detected!\n");
  }
  sleep_ms(500); // poczekaj na włączenie systemu
  watchdog_enable(15000, 1);
}
time_t system_start_time;

// WS
PIO pio;
uint sm;
uint offset;

uint32_t last_update_seconds;

void test_pixels(PIO pio, uint sm) {
  for (int i = 0; i < 16; ++i) {
    if (i == 6) {
      put_pixel(pio, sm, urgb_u32(255, 0, 0)); // zapal tylko 7. diodę
    } else {
      put_pixel(pio, sm, urgb_u32(0, 0, 0)); // pozostałe wyłącz
    }
  }
}

int main() {
  time_t system_start_time = time(NULL);

  system_init();

  printf("WS2812 Smoke Test, using pin %d\n", WS2812_PIN);

  char tmp[64]; // temporary buffer for messages

  if (cyw43_arch_init()) {
    printf("Wi-Fi init failed\n");
    return -1;
  }

  leds_init();
  buttons_init();

  // Inicjalizacja terminala i RS485
  term_init(TERM_UART_ID, TERM_BAUD_RATE, TERM_TX_PIN, TERM_RX_PIN);
  rs485_init(RS485_ID, TRS485_BAUD_RATE, RS485_TX_PIN, RS485_RX_PIN, 8, 1, UART_PARITY_NONE);
  gpio_init(RS485_DIR_PIN);
  gpio_set_dir(RS485_DIR_PIN, GPIO_OUT);

  // Inicjalizacja OLED
  // I2C is "open drain", pull ups to keep signal high when no data is being sent
  i2c_init(SSD1306_I2C, SSD1306_I2C_CLK);
  gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
  gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);
  gpio_pull_up(SDA_PIN);
  gpio_pull_up(SCL_PIN);

  // run through the complete initialization process
  SSD1306_init();

  // Bufor dla całego ekranu
  uint8_t buffer[SSD1306_BUF_LEN];
  memset(buffer, 0, sizeof(buffer)); // wyczyść bufor

  // Wpisz napis w buforze
  WriteString(buffer, 0, 0, "Hello Pico!");

  bool success =
      pio_claim_free_sm_and_add_program_for_gpio_range(&ws2812_program, &pio, &sm, &offset, WS2812_PIN, 1, true);
  hard_assert(success);

  ws2812_program_init(pio, sm, offset, WS2812_PIN, 800000, IS_RGBW);

  int t = 0; // licznik czasu

  // Renderujemy całość na ekrans
  struct render_area area;
  area.start_col = 0;
  area.end_col = SSD1306_WIDTH - 1;
  area.start_page = 0;
  area.end_page = SSD1306_NUM_PAGES - 1;
  calc_render_area_buflen(&area);

  while (true) {
    watchdog_update();
    render(buffer, &area);

    for (int i = 0; i < N_BUTTONS; ++i) {
      if (btn_changed[i]) {
        btn_changed[i] = 0;
        uint8_t led_state_cmd = (btn_state[i] == BTN_PRESSED) ? LED_ON : LED_OFF;
        control_led(i, led_state_cmd);
        sprintf(tmp, "przycisk %i stan=%i\n", i, btn_state[i]);
        // uart_puts(TERM_UART_ID, tmp);
        char cmd_buf[32];
        sprintf(cmd_buf, "led %d %d \r\n", i, led_state_cmd);
        rs485_send_str(cmd_buf);
      }
    }
    // int pat = rand() % count_of(pattern_table);
    // int dir = (rand() >> 30) & 1 ? 1 : -1;
    // puts(pattern_table[pat].name);
    // puts(dir == 1 ? "(forward)" : "(backward)");
    // for (int i = 0; i < 1000; ++i) {
    //   pattern_table[pat].pat(pio, sm, NUM_PIXELS, t);
    //   sleep_ms(10);
    //   t += dir;
    // }
  }
  // This will free resources and unload our program
  pio_remove_program_and_unclaim_sm(&ws2812_program, pio, sm, offset);

  sleep_ms(100);
}
