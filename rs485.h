#ifndef RS485_H
#define RS485_H

#include "hardware/uart.h"
#include "pico/stdlib.h"

#define RS485_ID uart1
#define TRS485_BAUD_RATE 9600 // bitrate for RS485
#define RS485_TX_PIN 4        // DI
#define RS485_RX_PIN 5        // RO
#define RS485_DIR_PIN 3       // pin do sterowania kierunkiem transmisji
#define RS485_PARITY UART_PARITY_NONE
#define RS485_STOP_BITS 1
#define RS485_DATA_BITS 8

#define RS485_DIR_TX 1 // kierunek nadawania
#define RS485_DIR_RX 0 // kierunek odbioru

#define N_RS485_BUF 128 // 32
extern char rs485_buf[N_RS485_BUF];
extern uint32_t rs485_uart_idx;
extern uart_inst_t *rs485_uart; // instancja UART1

void rs485_init(uart_inst_t *uart, uint baudrate, uint tx_pin, uint rx_pin, uint data_bits, uint stop_bits,
                uart_parity_t parity);
void rs485_send_str(const char *src);
void on_RS485_rx();

#endif