#include "buttons.h"

volatile bool btn_state[N_BUTTONS] = {0};
volatile uint btn_changed[N_BUTTONS] = {0};

SemaphoreHandle_t btn_sem = NULL;

static void btn_irq_callback(uint _gpioNum, uint32_t _events) {
  int i = -1;
  gpio_acknowledge_irq(_gpioNum, _events);
  switch (_gpioNum) {
  case BTN0_PIN:
    i = 0;
    break;
  case BTN1_PIN:
    i = 1;
    break;
  case BTN2_PIN:
    i = 2;
    break;
  default:
    return; // nieznany przycisk
  }
  if (i >= 0) {
    ++btn_changed[i];
    btn_state[i] = gpio_get(btn_pins[i]) == 0 ? BTN_PRESSED : BTN_RELEASED;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(btn_sem, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
  }
}

void buttons_init(void) {
  btn_sem = xSemaphoreCreateBinary();
  for (uint i = 0; i < N_BUTTONS; ++i) {
    gpio_init(btn_pins[i]);
    gpio_set_dir(btn_pins[i], GPIO_IN);
    gpio_pull_up(btn_pins[i]); // pull-up
    gpio_set_input_enabled(btn_pins[i], true);
    btn_state[i] = gpio_get(btn_pins[i]);
    btn_changed[i] = 0;
    gpio_set_irq_enabled_with_callback(btn_pins[i], GPIO_IRQ_EDGE_FALL | GPIO_IRQ_EDGE_RISE, true, btn_irq_callback);
  }
}

bool button_was_pressed(uint i) {
  if (i >= N_BUTTONS)
    return false;
  if (btn_changed[i]) {
    btn_changed[i] = false;
    return true;
  }
  return false;
}

bool button_state(uint i) { return (i < N_BUTTONS) ? btn_state[i] : BTN_RELEASED; }

void buttons_task(void *params) {
  (void)params;
  char tmp[64];

  while (true) {
    if (xSemaphoreTake(btn_sem, portMAX_DELAY) == pdTRUE) {
      for (int i = 0; i < N_BUTTONS; ++i) {
        if (btn_changed[i]) {
          btn_changed[i] = 0;
          sprintf(tmp, "Przycisk %d stan=%s\n", i, btn_state[i] == BTN_PRESSED ? "PRESSED" : "RELEASED");
          printf("%s", tmp);
        }
      }
    }
  }
}
