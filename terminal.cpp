#include "terminal.h"
#include <string.h>

extern void process_command(char *txt); // forward declaration
char term_buf[N_TERM_BUF];
uint32_t term_idx = 0;
uart_inst_t *term_uart; // instancja UART0

char my_id[32] = "unknown"; // domyślny identyfikator

// Set up TERM UART
void term_init(uart_inst_t *uart, uint baudrate, uint tx_pin, uint rx_pin) {
  term_uart = uart; // zapamietaj instancje UART
  uart_init(uart, baudrate);
  gpio_set_function(tx_pin, GPIO_FUNC_UART);
  gpio_set_function(rx_pin, GPIO_FUNC_UART);
  uart_set_fifo_enabled(uart,
                        false); // Turn off FIFO's - we want to do this character by character
  int UARTx_IRQ = term_uart == uart0 ? UART0_IRQ : UART1_IRQ; // Select interrupt for the UART we are using
  irq_set_exclusive_handler(UARTx_IRQ, on_term_rx);           // Set up and enable the interrupt handlers
  irq_set_enabled(UARTx_IRQ, true);
  uart_set_irq_enables(uart, true, false); // Now enable the UART to send interrupts - RX only
}

// Send string to terminal
void term_send_str(const char *src) {
  size_t len = strlen(src);
  uart_write_blocking(TERM_UART_ID, (const uint8_t *)src, len);
  uart_tx_wait_blocking(TERM_UART_ID); // wait for fifo
}

// reads data from terminal
void on_term_rx() {
  while (uart_is_readable(term_uart)) {
    uint8_t ch = uart_getc(term_uart);
    if (ch == '\r') {
      process_command(term_buf);
      term_idx = 0;
      term_buf[term_idx] = '\0';
    } else {
      if (term_idx < N_TERM_BUF - 1) { // if we have space in buffer
        term_buf[term_idx++] = ch;
        term_buf[term_idx] = '\0';
      } else {
        term_send_str("\r\nBrak miejsca w buforze wejsciowym.\r\n");
        term_idx = 0;
      }
    }
  }
}

// Diagnostyczne sprawdzanie tego co odebraliśmy na RS485
void term_process_command(char *t) {
  char *sp = strchr(t, ' ');
  if (sp) // komenda z argumentami
  {
    *sp++ = '\0';
    int arg = atoi(sp); // arg: liczba całkowita
    term_send_str("\r\ncommand: >>> ");
    term_send_str(t);
    term_send_str(" <<<\r\nargs: >>> ");
    term_send_str(sp);
    term_send_str(" <<<\r\n");
  } else { // komenda bez argumentów
    term_send_str("\r\ncommand: >>> ");
    term_send_str(t);
    term_send_str(" <<<\r\n");
  }
}
