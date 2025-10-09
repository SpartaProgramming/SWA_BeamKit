#include "hardware/uart.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <stdlib.h>

void blink(int32_t n) {
  for (int32_t i = 0; i < n; ++i) {
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);
    sleep_ms(100);
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 0);
    sleep_ms(500);
  }
}

#define TERM_UART_ID uart0
#define TERM_BAUD_RATE 115200
#define TERM_TX_PIN 0
#define TERM_RX_PIN 1

#define RS485_ID uart1
#define TRS485D_RATE 115200

#define NUM_LEDS 3
#define LED0_PIN 11
#define LED1_PIN 12
#define LED2_PIN 13

void term_send_str(const char *src) {
  size_t len = strlen(src);
  uart_write_blocking(TERM_UART_ID, (const uint8_t *)src, len);
  uart_tx_wait_blocking(TERM_UART_ID); // wait for fifo
}

void led_toggle(uint pin) { gpio_put(pin, !gpio_get(pin)); }

void leds_init(void) {
  gpio_init(LED0_PIN);
  gpio_set_dir(LED0_PIN, GPIO_OUT);
  gpio_init(LED1_PIN);
  gpio_set_dir(LED1_PIN, GPIO_OUT);
  gpio_init(LED2_PIN);
  gpio_set_dir(LED2_PIN, GPIO_OUT);
}

#define N_TERM_BUF 32 // Intentionally that short
char term_buf[N_TERM_BUF];
uint32_t term_idx = 0;
uart_inst_t *term_uart; // instancja UART

void term_process_command(void);
void term_process_command_LED(void);

// RX interrupt handler, nie ruszajmy więcej;
void on_uart_rx() {
  while (uart_is_readable(term_uart)) {
    uint8_t ch = uart_getc(term_uart); // dodaj do bufora
    if (ch == '\r') {
      term_process_command(); // gdy enter
      term_idx = 0;           // Prepare for another command reception
      term_buf[term_idx] = '\0';
    } else {
      if (term_idx < N_TERM_BUF - 1) { // jeżeli mamy miejsce w buforze
        term_buf[term_idx++] = ch;
        term_buf[term_idx] = '\0';
      } else {
        term_send_str("\r\nBrak miejsca w buforze wejsciowym.\r\n");
        term_idx = 0;
      }
    }
  }
}

// Set up TERM UART
void term_init(uart_inst_t *uart, uint baudrate, uint tx_pin, uint rx_pin) {
  term_uart = uart;
  uart_init(uart, baudrate);
  gpio_set_function(tx_pin, GPIO_FUNC_UART);
  gpio_set_function(rx_pin, GPIO_FUNC_UART);
  uart_set_fifo_enabled(
      uart,
      false); // Turn off FIFO's - we want to do this character by character
  int UARTx_IRQ = uart == uart0
                      ? UART0_IRQ
                      : UART1_IRQ; // Select interrupt for the UART we are using
  irq_set_exclusive_handler(
      UARTx_IRQ, on_uart_rx); // Set up and enable the interrupt handlers
  irq_set_enabled(UARTx_IRQ, true);
  uart_set_irq_enables(
      uart, true, false); // Now enable the UART to send interrupts - RX only
}

// Set up UART
void rs485_init(uart_inst_t *uart, uint baudrate, uint tx_pin, uint rx_pin,
                uint data_bits, uint stop_bits, uart_parity_t parity) {
  uart_init(uart, baudrate);
  gpio_set_function(tx_pin, GPIO_FUNC_UART);
  gpio_set_function(rx_pin, GPIO_FUNC_UART);
  uart_set_hw_flow(uart, false,
                   false); // flow control CTS/RTS, we don't want these
  uart_set_format(uart, data_bits, stop_bits, parity); // Set our data format
  uart_set_fifo_enabled(
      uart, false); // Turn off FIFO's - we want to do this char by char
  int UARTx_IRQ =
      uart == uart0 ? UART0_IRQ : UART1_IRQ; // Select interrupt for the UART
  irq_set_exclusive_handler(
      UARTx_IRQ, on_uart_rx); // Set up and enable the interrupt handlers
  irq_set_enabled(UARTx_IRQ, true);
  uart_set_irq_enables(
      uart, true, false); // Now enable the UART to send interrupts - RX only
}

// void term_process_command() {
//   char *sp = strchr(term_buf, ' '); // pierwsze wystąpienie spacji
//   if (sp) {
//     *sp++ = '\0';       //*sp, ++sp
//     int arg = atoi(sp); // add validation, ASCI to int
//     term_send_str("\r\ncommand: >>> ");
//     term_send_str(term_buf); // wyświetla ucięty napis;
//     term_send_str(" <<<\r\nargs: >>> ");
//     term_send_str(sp);
//     term_send_str(" <<<\r\n");
//     if (0 == strcmp(term_buf, "blink"))
//       blink(arg);
//   }

/*
term buffer - komenda
space1 - led
space2 - state
*/

void term_process_command() {
  char *space1 = strchr(term_buf, ' '); // find first space
  if (space1) {
    *space1++ =
        '\0'; // terminate command string, też adres kolejnej części napisu
    char *space2 = strchr(space1, ' '); // find second space
    if (space2) {
      *space2++ = '\0';
      int led_num = atoi(space1);
      int led_state = atoi(space2);

      if (strcmp(term_buf, "led") == 0) {
        uint pin;

        switch (led_num) {
        case 0:
          pin = LED0_PIN;
          break;
        case 1:
          pin = LED1_PIN;
          break;
        case 2:
          pin = LED2_PIN;
          break;

        default:
          term_send_str("\r\nNieprawidlowy numer diody!\r\n");
        }

        if (led_state == 0) {
          gpio_put(pin, 0);
          term_send_str("\r\nLED wyłączony.\r\n");
        } else if (led_state == 1) {
          gpio_put(pin, 1);
          term_send_str("\r\nLED włączony.\r\n");
        } else if (led_state == 2) {
          led_toggle(pin);
          term_send_str("\r\nLED przełączony.\r\n");
        } else {
          term_send_str("\r\nNieprawidlowy stan!\r\n");
        }
      } else {
        term_send_str("\r\nNieznana komenda. Wpisz 'help'.\r\n");
      }
    } else {
      term_send_str("\r\nBrak argumentu 'state'.\r\n");
    }
  } else {                      // nie ma spacji więcej
    term_process_command_LED(); // obsługa komend bez argumentów
  }
}

void term_process_command_LED(void) {
  if (strcmp(term_buf, "help") == 0) {
    term_send_str("\r\nDostepne komendy:\r\n");
    term_send_str("help - wyswietla te informacje\r\n");
    term_send_str("led0 - przelacza diode 0\r\n");
    term_send_str("led1 - przelacza diode 1\r\n");
    term_send_str("led2 - przelacza diode 2\r\n");
    term_send_str("komenda [spacja] N [spacja] state\r\n");

  } else if (strcmp(term_buf, "led0") == 0) {
    led_toggle(LED0_PIN);
    term_send_str("\r\nLED0 zmieniony.\r\n");
  } else if (strcmp(term_buf, "led1") == 0) {
    led_toggle(LED1_PIN);
    term_send_str("\r\nLED1 zmieniony.\r\n");
  } else if (strcmp(term_buf, "led2") == 0) {
    led_toggle(LED2_PIN);
    term_send_str("\r\nLED2 zmieniony.\r\n");
  } else if (term_buf[0] != '\0') {
    term_send_str("\r\nNieznana komenda. Wpisz 'help'.\r\n");
  }
}

int main() {
  stdio_init_all();

  if (cyw43_arch_init()) {
    printf("Wi-Fi init failed\n");
    return -1;
  }
  leds_init(); // inicjalizuje LED
  term_init(TERM_UART_ID, TERM_BAUD_RATE, TERM_TX_PIN, TERM_RX_PIN);
  while (true) {
    sleep_ms(1000);
  }
}
