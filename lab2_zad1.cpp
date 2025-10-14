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

  leds_init();
  buttons_init();

  // Inicjalizacja terminala i RS485
  term_init(TERM_UART_ID, TERM_BAUD_RATE, TERM_TX_PIN, TERM_RX_PIN);
  rs485_init(RS485_ID, TRS485_BAUD_RATE, RS485_TX_PIN, RS485_RX_PIN, 8, 1, UART_PARITY_NONE);
  gpio_init(RS485_DIR_PIN);
  gpio_set_dir(RS485_DIR_PIN, GPIO_OUT);

  while (true) {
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
    sleep_ms(100);
  }
}
