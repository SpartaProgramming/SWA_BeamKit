#ifndef COMMANDS_H
#define COMMANDS_H

#include "hardware/uart.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <led.h>
#include <rs485.h>
#include <terminal.h>

void process_command(char *txt);
void cmd_help(const char *args);
void cmd_led(const char *args);
void cmd_invalid(const char *args);
void term_send_str(const char *src);
void cmd_txt(const char *args);
void cmd_485_data(const char *args);
void cmd_iam(const char *args);

extern int32_t control_led(uint led_idx, uint8_t state);

/// @brief Structure describing terminal command
typedef struct terminal_command {
  const char *name; // command name
  uint8_t n_args;
  void (*function)(const char *); // function to call, pointer
  const char *desc;
} terminal_command_t;

#endif
