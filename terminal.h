#ifndef TERMINAL_H
#define TERMINAL_H

#include "hardware/uart.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <stdlib.h>

#define TERM_UART_ID uart0
#define TERM_BAUD_RATE 115200 // bitrate for UART terminal
#define TERM_TX_PIN 0
#define TERM_RX_PIN 1

#define N_TERM_BUF 256 // Intentionally that short
extern char term_buf[N_TERM_BUF];
extern uint32_t term_idx;
extern uart_inst_t *term_uart; // instancja UART0

extern char my_id[32];

void term_init(uart_inst_t *uart, uint baudrate, uint tx_pin, uint rx_pin);
void term_send_str(const char *src);
void term_process_command(char *t);
void on_term_rx();

#endif
