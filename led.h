#ifndef led
#define led

#include "hardware/uart.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <stdlib.h>

// LED states
#define LED_OFF 0
#define LED_ON 1
#define LED_TOGGLE 2

// LED pins
#define LED0_PIN 11
#define LED1_PIN 12
#define LED2_PIN 13

void leds_init(void);
int32_t control_led(uint led_idx, uint8_t state);
extern uint led_pins[];

#endif // led
