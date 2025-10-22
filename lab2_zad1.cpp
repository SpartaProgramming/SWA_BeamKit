#include "FreeRTOS.h"
#include "buttons.h"
#include "hardware/watchdog.h"
#include "pico/stdlib.h"
#include "task.h"
#include <stdio.h>

// --- System initialization ---
void system_init(void) {
  stdio_init_all();
  if (watchdog_caused_reboot()) {
    printf("Watchdog reset detected!\n");
  }
  sleep_ms(500);
  watchdog_enable(15000, 1); // 15s watchdog
}

// --- Task: watchdog ---
void watchdog_task(void *params) {
  (void)params;
  while (true) {
    watchdog_update();
    vTaskDelay(pdMS_TO_TICKS(1000)); // co 1s
  }
}

int main() {
  system_init();
  buttons_init(); // inicjalizacja przycisków i IRQ

  // --- FreeRTOS task creation ---
  xTaskCreate(buttons_task, "ButtonsTask", 256, NULL, 2, NULL);
  xTaskCreate(watchdog_task, "WatchdogTask", 128, NULL, 3, NULL);

  // Start scheduler
  vTaskStartScheduler();

  while (1)
    ;
}
