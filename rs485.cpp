#include "rs485.h"
#include "commands.h"
#include <string.h>

static uint rs485_dir_pin;

// extern void term_process_command(char *t);

// extern void term_send_str(const char *src);

char rs485_buf[N_RS485_BUF];
uint32_t rs485_uart_idx;
uart_inst_t *rs485_uart; // instancja UART1

// Set up UART
void rs485_init(uart_inst_t *uart, uint baudrate, uint tx_pin, uint rx_pin, uint data_bits, uint stop_bits,
                uart_parity_t parity) {
  rs485_uart = uart; // zapamietaj instancje UART
  uart_init(uart, baudrate);
  gpio_set_function(tx_pin, GPIO_FUNC_UART);
  gpio_set_function(rx_pin, GPIO_FUNC_UART);
  uart_set_hw_flow(uart, false,
                   false);                               // flow control CTS/RTS, we don't want these
  uart_set_format(uart, data_bits, stop_bits, parity);   // Set our data format
  uart_set_fifo_enabled(uart, false);                    // Turn off FIFO's - we want to do this char by char
  int UARTx_IRQ = uart == uart0 ? UART0_IRQ : UART1_IRQ; // Select interrupt for the UART
  irq_set_exclusive_handler(UARTx_IRQ, on_RS485_rx);     // Set up and enable the interrupt handlers
  irq_set_enabled(UARTx_IRQ, true);
  uart_set_irq_enables(uart, true, false); // Now enable the UART to send interrupts - RX only
}

// Send string to RS485
void rs485_send_str(const char *src) {
  gpio_put(RS485_DIR_PIN, RS485_DIR_TX); // Ustaw kierunek na nadawanie
  size_t len = strlen(src);
  uart_write_blocking(RS485_ID, (const uint8_t *)src, len);
  uart_tx_wait_blocking(RS485_ID);
  gpio_put(RS485_DIR_PIN, RS485_DIR_RX); // Ustaw kierunek na odbiór
}

void on_RS485_rx() {
  while (uart_is_readable(rs485_uart)) {
    uint8_t ch = uart_getc(rs485_uart); // dodaj do bufora
    if (ch == '\r') {
      // term_process_command(rs485_buf);
      process_command(rs485_buf);
      rs485_uart_idx = 0; // Prepare for another command reception
      rs485_buf[rs485_uart_idx] = '\0';
    } else {
      if (rs485_uart_idx < N_RS485_BUF - 1) { // jeżeli mamy miejsce w buforze
        rs485_buf[rs485_uart_idx++] = ch;
        rs485_buf[rs485_uart_idx] = '\0';
      } else {
        term_send_str("\r\nBrak miejsca w buforze wejsciowym.\r\n");
        rs485_uart_idx = 0;
      }
    }
  }
}
