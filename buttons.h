#ifndef BUTTONS_H
#define BUTTONS_H

#include "FreeRTOS.h"
#include "buttons.h"
#include "hardware/uart.h"
#include "hardware/watchdog.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include "semphr.h"
#include "task.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

constexpr uint BTN0_PIN = 19;
constexpr uint BTN1_PIN = 20;
constexpr uint BTN2_PIN = 21;

constexpr uint btn_pins[] = {BTN0_PIN, BTN1_PIN, BTN2_PIN};
constexpr uint N_BUTTONS = sizeof(btn_pins) / sizeof(btn_pins[0]);

extern volatile bool btn_state[N_BUTTONS];
extern volatile uint btn_changed[N_BUTTONS];
extern SemaphoreHandle_t btn_sem;

#define BTN_PRESSED 1
#define BTN_RELEASED 0

#define COUNT(t) (sizeof(t) / sizeof(t[0])) // MAKRO, for arrays count elements

void buttons_init(void);
bool button_was_pressed(uint i);
bool button_state(uint i);
void buttons_task(void *params);

#endif // BUTTONS_H
