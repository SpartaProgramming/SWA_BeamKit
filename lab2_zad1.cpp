#include "buttons.h"
#include "hardware/uart.h"
#include "led.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include "rs485.h"
#include "terminal.h"
#include <stdio.h>
#include <stdlib.h>

int main() {
  stdio_init_all();

  char tmp[64]; // temporary buffer for messages

  if (cyw43_arch_init()) {
    printf("Wi-Fi init failed\n");
    return -1;
  }

  leds_init();    // inicjalizuje LED
  buttons_init(); // inicjalizuje przyciski

  printf("Program start\n");

  // Inicjalizacja terminala
  term_init(TERM_UART_ID, TERM_BAUD_RATE, TERM_TX_PIN, TERM_RX_PIN);

  // Inicjalizacja RS485
  gpio_init(RS485_DIR_PIN);

  gpio_set_dir(RS485_DIR_PIN, GPIO_OUT);

  // rs485_init(RS485_ID, TRS485_BAUD_RATE, RS485_TX_PIN, RS485_RX_PIN, 8, 1, UART_PARITY_NONE);

  while (true) {
    for (int i = 0; i < N_BUTTONS; ++i) {
      if (btn_changed[i]) {
        btn_changed[i] = 0;
        control_led(i, btn_state[i] == BTN_PRESSED ? LED_ON : LED_OFF);
        sprintf(tmp, "przycisk %i stan=%i\n", i, btn_state[i]);
        uart_puts(TERM_UART_ID, tmp);
      }
    }
    // rs485_send_str("test\n");
    sleep_ms(100);
  }
}
