#ifndef COMMANDS_H
#define COMMANDS_H

#include "hardware/pwm.h"
#include "hardware/uart.h"
#include "hardware/watchdog.h"
#include "pico/aon_timer.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include "ws2812.h"
#include "ws2812.pio.h"
#include <led.h>
#include <rs485.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <terminal.h>
#include <time.h>

void process_command(char *txt);
void cmd_help(const char *args);
void cmd_led(const char *args);
void cmd_invalid(const char *args);
void term_send_str(const char *src);
void cmd_txt(const char *args);
void cmd_485_data(const char *args);
void cmd_iam(const char *args);
void cmd_reboot(const char *args);
void cmd_uptime(const char *args);
void cmd_settime(const char *args);
void cmd_time(const char *args);
void cmd_pwm(const char *args);
uint16_t modbus_crc16(const uint8_t *buf, uint16_t len);
void mb_command(const char *args);
void cmd_ws(const char *args);

extern time_t system_start_time;

extern PIO pio;
extern uint sm;
extern uint offset;

extern int32_t control_led(uint led_idx, uint8_t state);

/// @brief Structure describing terminal command
typedef struct terminal_command {
  const char *name; // command name
  uint8_t n_args;
  void (*function)(const char *); // function to call, pointer
  const char *desc;
} terminal_command_t;

#endif
