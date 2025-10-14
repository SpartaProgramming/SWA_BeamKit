#include "led.h"

static uint led_pins[] = {LED0_PIN, LED1_PIN, LED2_PIN}; // scope file, perserve value
#define NUM_LEDS (sizeof(led_pins) / sizeof(led_pins[0]))
static uint8_t led_state[NUM_LEDS];

void led_toggle(uint pin) { gpio_put(pin, !gpio_get(pin)); }

int32_t control_led(uint led_idx, uint8_t state) {
  if (led_idx < 0 || led_idx >= NUM_LEDS)
    return -1;
  switch (state) {
  case LED_OFF:
    led_state[led_idx] = LED_OFF;
    break;
  case LED_ON:
    led_state[led_idx] = LED_ON;
    break;
  case LED_TOGGLE:
    led_state[led_idx] = (led_state[led_idx] == LED_ON ? LED_OFF : LED_ON);
    break;

  default:
    break;
  }
  printf("LED %d stan %d\r\n", led_idx, led_state[led_idx]);
  gpio_put(led_pins[led_idx], led_state[led_idx] == LED_ON ? 1 : 0);
  return 0;
}

void leds_init(void) {
  for (uint i = 0; i < NUM_LEDS; ++i) {
    gpio_init(led_pins[i]);
    gpio_set_dir(led_pins[i], GPIO_OUT);
    gpio_put(led_pins[i], LED_OFF); // drive low
  }
}