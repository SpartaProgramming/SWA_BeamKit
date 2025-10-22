#include "commands.h"

static bool executing_from_rs485 = false;

// array of commands
const terminal_command_t commands[] = {
    {.name = "help",
     .n_args = 0,
     .function = cmd_help,
     .desc = "Display this help"}, // designated initializers, give value based on name
    {.name = "led", .n_args = 2, .function = cmd_led, .desc = "Control LED: led N state lub led BITMASK"},
    {.name = "txt", .n_args = 1, .function = cmd_txt, .desc = "Send text to terminal"},
    {.name = "485", .n_args = 1, .function = cmd_485_data, .desc = "Send text to RS485"},
    {.name = "reboot", .n_args = 0, .function = cmd_reboot, "Reboot the device"},
    {.name = "uptime", .n_args = 0, .function = cmd_uptime, .desc = "Show system uptime"},
    {.name = "settime", .n_args = 6, .function = cmd_settime, .desc = "settime YYYY MM DD hh mm ss"},
    {"pwm", 2, cmd_pwm, "pwm N value // N=0..2, value=0..100%"},
    {.name = "time", .n_args = 0, .function = cmd_time, .desc = "Show current time"},
    {.name = "mb", .n_args = 3, .function = mb_command, .desc = "Send comand to Relay. "},
    {.name = "ws", .n_args = 2, .function = cmd_ws, .desc = "Set WS diode"},
    {"iam", 1, cmd_iam, "Set device ID"},
    {.name = NULL, .n_args = 0, .function = cmd_invalid, .desc = NULL} // last command, sentinel
};

#define N_COMMANDS sizeof(commands) / sizeof(commands[0])
#define NUM_LEDS 3

static inline bool isdec(char c) { return c >= '0' && c <= '9'; }
static inline bool ishex(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }

uint32_t process_arg(char **s) {
  uint32_t result = 0;
  while (!isdec(**s))
    (*s)++;
  while (isdec(**s)) {
    result = result * 10 + (**s - '0');
    (*s)++;
  }
  return result;
}

static inline uint8_t hex2dec(char c) {
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'f')
    return c - 'a' + 10;
  if (c >= 'A' && c <= 'F')
    return c - 'A' + 10;
  return 0;
}

uint32_t process_hex_arg(char **s) { // pointer to string pointer (modify position of pointer)
  uint32_t result = 0;
  while (!ishex(**s))
    (*s)++;
  while (ishex(**s)) {
    result = result * 16 + hex2dec(**s);
    (*s)++;
  }
  return result;
}

// Process command from terminal, find it in commands table and call proper function
void process_command(char *txt) {
  int n, cmd_len;
  bool found = false;

  for (n = 0; n < N_COMMANDS - 1; n++) {
    cmd_len = strlen(commands[n].name);
    if (strncmp(commands[n].name, txt, cmd_len) == 0) {
      if (txt[cmd_len] == '\0') { // no args
        if (commands[n].n_args) {
          printf("Error: missing command argument(s).\r\n");
          cmd_help((char *)commands[n].name);
        } else {
          commands[n].function(0L); // command without args == NULL
        }
      } else {
        if (txt[cmd_len] == ' ')
          commands[n].function(txt + cmd_len + 1); // command with args, skip space- calculate pointer to args
        else
          printf("Error: wrong command name or syntax error.\r\n");
      }
      found = true;
    }
  }
}

// Show error for invalid command
void cmd_invalid(const char *args) { printf("Error: invalid command.\r\n"); }

// Show help for all commands or for specific command
void cmd_help(const char *args) {
  uint8_t n;
  char tmp[100];
  printf("Help:\r\n");
  for (n = 0; n < N_COMMANDS - 1; ++n) {
    if (args == NULL || strcmp(commands[n].name, args) == 0) {
      sprintf(tmp, "> %s - %s\r\n", commands[n].name, commands[n].desc);
      printf(tmp);
    }
  }
}

void cmd_led(const char *args) {
  if (!args || strlen(args) == 0) {
    printf("Błąd: brak argumentów. Użyj: led N state lub led XYZ\r\n");
    return;
  }

  // Jeśli pierwszy znak jest cyfrą i długość = 1..2 -> forma bitmaski lub pojedynczy LED
  if (strlen(args) == NUM_LEDS && strspn(args, "01") == NUM_LEDS) {
    // Bitmaskowa forma: led XYZ
    for (int i = 0; i < NUM_LEDS; i++) {
      int state = args[i] - '0';
      control_led(i, state);
    }
  } else {
    // Forma: led N state
    char *endptr;
    int led_num = strtol(args, &endptr, 10);
    while (*endptr == ' ')
      ++endptr;
    int state = strtol(endptr, NULL, 10);

    if (led_num >= 0 && led_num < NUM_LEDS && state >= 0 && state <= 2) {
      control_led(led_num, state);
    } else {
      printf("Błąd: led N state, gdzie N=0..%d, state=0(off),1(on),2(toggle)\r\n", NUM_LEDS - 1);
    }
  }
}

void cmd_txt(const char *args) {
  if (args) {
    term_send_str(args);
    term_send_str("\r\n");
  } else {
    printf("Błąd: brak argumentów. Użyj: txt your_text\r\n");
  }
}

// wysyła komendę po RS485
void cmd_485_data(const char *args) {
  if (!args)
    return;

  // Parsowanie: pierwszy token = id, reszta = polecenie
  char buffer[128];
  strncpy(buffer, args, sizeof(buffer) - 1);
  buffer[sizeof(buffer) - 1] = '\0';

  char *id_token = strtok(buffer, " "); // zmienia string
  char *cmd_token = strtok(NULL, "\0"); // reszta linii

  if (!id_token || !cmd_token) {
    term_send_str("Error: 485 requires id and command\r\n");
    return;
  }

  // Jeśli ID pasuje lub jest "all", wykonaj lokalnie
  if (strcmp(id_token, my_id) == 0 || strcmp(id_token, "all") == 0) {
    executing_from_rs485 = true; // avoid loops, get from RS485
    process_command(cmd_token);  // lokalne wykonanie polecenia, mogę sterować swoją płytką
    executing_from_rs485 = false;
  }

  if (!executing_from_rs485) {
    char send_buf[128];
    snprintf(send_buf, sizeof(send_buf), "485 %s %s\r\n", id_token, cmd_token);
    rs485_send_str(send_buf);

    // Diagnostics
    rs485_send_str(send_buf);
    term_send_str("Command sent to RS485\r\n");
  }
}

void cmd_iam(const char *args) {
  if (args) {
    strncpy(my_id, args, sizeof(my_id) - 1);
    my_id[sizeof(my_id) - 1] = '\0'; // terminator
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "ID set to: %s\r\n", my_id);
    term_send_str(tmp);
  } else {
    term_send_str("Error: provide an ID\r\n");
  }
}

void cmd_reboot(const char *args) {
  printf("Rebooting...\n");
  sleep_ms(100);
  watchdog_reboot(0, 0, 0); // natychmiastowy restart
}

void cmd_uptime(const char *args) {
  (void)args; // ignorujemy argumenty, bo n_args = 0

  time_t now = time(NULL);
  double seconds = difftime(now, system_start_time);

  int hours = (int)(seconds / 3600);
  int minutes = ((int)seconds % 3600) / 60;
  int secs = (int)seconds % 60;

  printf("Uptime: %02d:%02d:%02d\n", hours, minutes, secs);
}

void cmd_settime(const char *args) {
  if (!args || strlen(args) == 0) {
    uart_puts(uart0, "Błąd: settime YYYY MM DD hh mm ss\r\n");
    return;
  }

  int y, m, d, hh, mm, ss;
  // parsowanie sześciu pól; akceptujemy zarówno spacje jak i taby
  if (sscanf(args, "%d %d %d %d %d %d", &y, &m, &d, &hh, &mm, &ss) != 6) {
    uart_puts(uart0, "Błąd: niepoprawny format. Użyj: settime YYYY MM DD hh mm ss\r\n");
    return;
  }

  // proste walidacje
  if (y < 1970 || m < 1 || m > 12 || d < 1 || d > 31 || hh < 0 || hh > 23 || mm < 0 || mm > 59 || ss < 0 || ss > 60) {
    uart_puts(uart0, "Błąd: niepoprawne wartości daty/czasu\r\n");
    return;
  }

  struct tm tm_time;
  memset(&tm_time, 0, sizeof(tm_time)); // wyzeruj blok pamięci
  tm_time.tm_year = y - 1900;           // struct tm: years since 1900
  tm_time.tm_mon = m - 1;               // struct tm: months 0..11
  tm_time.tm_mday = d;
  tm_time.tm_hour = hh;
  tm_time.tm_min = mm;
  tm_time.tm_sec = ss;

  // ustawiamy czas kalendarzowy
  bool ok = aon_timer_set_time_calendar(
      &tm_time); // Start the AON timer running using the specified calendar date/time as the current time.
  if (!ok) {
    uart_puts(uart0, "Błąd: aon_timer_set_time_calendar zwrócił false (konwersja czasu nie powiodła się)\r\n");
    return;
  }

  ok = aon_timer_start_calendar(&tm_time);
  if (!ok) {
    uart_puts(uart0, "Błąd: aon_timer_start_calendar zwrócił false\r\n");
    return;
  }
  sleep_ms(2);
  uart_puts(uart0, "Czas ustawiony\r\n");
}

/* time
   Wyświetla bieżący czas od AON timer jako kalendarz YYYY-MM-DD hh:mm:ss
*/
void cmd_time(const char *args) {
  (void)args;
  struct tm tm_now;
  bool ok = aon_timer_get_time_calendar(&tm_now);
  if (!ok) {
    uart_puts(uart0, "Błąd: nie można odczytać czasu z AON timer\r\n");
    return;
  }
  char buf[64];
  snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d\r\n", tm_now.tm_year + 1900, tm_now.tm_mon + 1,
           tm_now.tm_mday, tm_now.tm_hour, tm_now.tm_min, tm_now.tm_sec);
  uart_puts(uart0, buf);
}

void cmd_pwm(const char *args) {
  // tylko gdy zostanie wywołana dla leda to aktywuje PWM
  if (!args) {
    uart_puts(uart0, "Błąd: brak argumentów. Użyj: pwm N value\r\n");
    return;
  }

  int led_num = -1, percent = -1; // aby mieć pewność o poprawnym zainicjowaniu LEDA
  char *endptr;
  led_num =
      strtol(args, &endptr, 10); // string to long , łacuch,wskaznik na pierwszy znak po liczbie, podstawa systemu 10;
  while (*endptr == ' ')         // pomiń spacje
    ++endptr;
  percent = strtol(endptr, NULL, 10); // nie interesuje nas co po tym

  // walidacja
  if (led_num < 0 || led_num >= NUM_LEDS || percent < 0 || percent > 100) {
    uart_puts(uart0, "Błąd: pwm N value, gdzie N=0..2, value=0..100\r\n");
    return;
  }

  // Konfiguracja GPIO pod PWM (tylko raz na pin)
  uint gpio = led_pins[led_num];
  gpio_set_function(gpio, GPIO_FUNC_PWM);

  // Pobranie slice (modułu PWM) i kanału
  uint slice = pwm_gpio_to_slice_num(gpio);
  uint channel = pwm_gpio_to_channel(gpio);

  // Ustawienie zakresu (wrap) i częstotliwości
  pwm_set_wrap(slice, 1000);  // licznik od 0 do 999
  pwm_set_clkdiv(slice, 4.0); // dzielnik zegara – ustala częstotliwość PWM

  // Przeliczenie wartości procentowej (0–100%) na wartość licznika
  uint16_t level = (uint16_t)(percent * 10);

  pwm_set_chan_level(slice, channel, level);
  pwm_set_enabled(slice, true);

  char msg[64];
  sprintf(msg, "PWM LED%d ustawiono na %d%%\r\n", led_num, percent);
  uart_puts(uart0, msg);
}

uint16_t modbus_crc16(const uint8_t *buf, uint16_t len) {
  uint16_t crc = 0xFFFF;
  for (uint32_t i = 0; i < len; i++) {
    crc ^= (uint16_t)buf[i];
    for (int j = 8; j != 0; j--) {
      if ((crc & 0x0001) != 0) {
        crc >>= 1;
        crc ^= 0xA001;
      } else
        crc >>= 1;
    }
  }

  return (uint16_t)(crc << 8) | (uint16_t)(crc >> 8);
}

void mb_command(const char *args) {
  int id, rel, state;
  if (sscanf(args, "%d %d %d", &id, &rel, &state) != 3) {
    printf("Usage: mb id rel state\n");
    return;
  }
  if (rel < 0 || rel > 7 || state < 0 || state > 2) {
    printf("Invalid relay or state\n");
  }
  uint8_t frame[8];
  frame[0] = (uint8_t)id;  // device adres
  frame[1] = 0x05;         // function code
  frame[2] = 0x00;         // register high
  frame[3] = (uint8_t)rel; // register low byte

  switch (state) {
  case 0: // OFF
    frame[4] = 0x00;
    frame[5] = 0x00;
    break;
  case 1: // ON
    frame[4] = 0xFF;
    frame[5] = 0x00;
    break;
  case 2: // TOGGLE
    frame[4] = 0x55;
    frame[5] = 0x00;
    break;
  }
  uint16_t crc = modbus_crc16(frame, 6);
  frame[6] = (crc >> 8) & 0xFF; // CRC HIGH
  frame[7] = crc & 0xFF;        // CRC LOW

  printf("Sending frame: ");
  for (int i = 0; i < 8; i++)
    printf("%02X ", frame[i]); // zera z lewej, min szerokosc pola 2, X - wielka litera 16 HEX

  printf("\n");
}

void cmd_ws(const char *args) {
  int n;
  char r_hex[3], g_hex[3], b_hex[3];

  if (sscanf(args, "%d %2s%2s%2s", &n, r_hex, g_hex, b_hex) != 4) {
    printf("Błąd: niepoprawne argumenty. Format: ws N RRGGBB\n");
    return;
  }

  if (n < 0 || n > 15) {
    printf("Błąd: N musi być 0..15\n");
    return;
  }
  set_single_pixel_rgb_idx(pio, sm, n, r_hex, g_hex, b_hex);
}