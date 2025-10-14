#include "commands.h"

// array of commands
const terminal_command_t commands[] = {
    {.name = "help",
     .n_args = 0,
     .function = cmd_help,
     .desc = "Display this help"}, // designated initializers, give value based on name
    {.name = "led", .n_args = 2, .function = cmd_led, .desc = "Control LED: led N state"},
    {.name = "txt", .n_args = 1, .function = cmd_txt, .desc = "Send text to terminal"},
    {.name = "485", .n_args = 1, .function = cmd_485_data, .desc = "Send text to RS485"},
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
  int led_num = -1, state = -1; // to know if arguments are valid
  if (args) {                   // !NULL
    // Parsowanie: "N state"
    char *endptr;
    led_num =
        strtol(args, &endptr,
               10); // konwersja pierwszego argumentu na int, endptr - wskaźnik na pierwszy znak po liczbie, 10 - base
    while (*endptr == ' ')
      ++endptr;                       // pomiń spacje między argumentami
    state = strtol(endptr, NULL, 10); // NULL bo nie potrzebujemy już nic więcej

    if (led_num >= 0 && led_num < NUM_LEDS && state >= 0 && state <= 2) {
      control_led(led_num, state); // zapisuje stan do tablicy i ustawia GPIO
      printf("LED %d ustawiono na %d\r\n", led_num, state);
    } else {
      printf("Błąd: led N state, gdzie N=0..2, state=0(off),1(on),2(toggle)\r\n");
    }
  } else {
    printf("Błąd: brak argumentów. Użyj: led N state\r\n");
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
    process_command(cmd_token); // lokalne wykonanie polecenia, mogę sterować swoją płytką
  }

  // Wyślij dalej po RS485 tylko jeśli to nie jest nasza własna komenda
  char send_buf[128];
  snprintf(send_buf, sizeof(send_buf), "485 %s %s\r\n", id_token, cmd_token);
  rs485_send_str(send_buf);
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
