#include "hardware/uart.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <stdlib.h>

// LED states
#define LED_OFF 0
#define LED_ON 1
#define LED_TOGGLE 2

#define LED0_PIN 11
#define LED1_PIN 12
#define LED2_PIN 13

#define BTN0_PIN 19
#define BTN1_PIN 20
#define BTN2_PIN 21

#define BTN_PRESSED 0
#define BTN_RELEASED 1

#define COUNT(t) (sizeof(t) / sizeof(t[0])) // MAKRO, for arrays count elements

static const uint btn_pins[] = {BTN0_PIN, BTN1_PIN, BTN2_PIN}; // [19,20,21]
#define N_BUTTONS COUNT(btn_pins)
volatile bool btn_state[N_BUTTONS];   // volatile - zmienna może być zmieniana w przerwaniu
volatile uint btn_changed[N_BUTTONS]; // flaga informująca o zmianie stanu przycisku

static uint led_pins[] = {LED0_PIN, LED1_PIN, LED2_PIN}; // scope file, perserve value
#define NUM_LEDS (sizeof(led_pins) / sizeof(led_pins[0]))
static uint8_t led_state[NUM_LEDS];

static int32_t control_led(uint led_idx, uint8_t state) {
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
  gpio_put(led_pins[led_idx], led_state[led_idx] == LED_ON ? 1 : 0);
  return 0;
}

static void leds_init(void) {
  for (uint i = 0; i < NUM_LEDS; ++i) {
    gpio_init(led_pins[i]);
    gpio_set_dir(led_pins[i], GPIO_OUT);
    gpio_put(led_pins[i], LED_OFF); // drive low
  }
}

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
  }
}

static void buttons_init(void) {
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

#define TERM_UART_ID uart0
#define TERM_BAUD_RATE 115200 // bitrate for UART terminal
#define TERM_TX_PIN 0
#define TERM_RX_PIN 1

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

/// @brief Structure describing terminal command
typedef struct terminal_command {
  const char *name; // command name
  uint8_t n_args;
  void (*function)(char *); // function to call, pointer
  const char *desc;
} terminal_command_t;

void cmd_help(char *args);
void cmd_led(char *args);
void cmd_invalid(char *args);

// array of commands
const terminal_command_t commands[] = {
    {.name = "help",
     .n_args = 0,
     .function = cmd_help,
     .desc = "Display this help"}, // designated initializers, give value based on name
    {.name = "led", .n_args = 2, .function = cmd_led, .desc = "Control LED: led N state"},
    {.name = NULL, .n_args = 0, .function = cmd_invalid, .desc = NULL} // last command, sentinel
};
void term_send_str(const char *src);

#define N_COMMANDS COUNT(commands)

void term_process_command(char *t) {
  char *sp = strchr(t, ' ');
  if (sp) // komenda z argumentami
  {
    *sp++ = '\0';
    int arg = atoi(sp); // arg: liczba całkowita
    term_send_str("\r\ncommand: >>> ");
    term_send_str(t);
    term_send_str(" <<<\r\nargs: >>> ");
    term_send_str(sp);
    term_send_str(" <<<\r\n");
  } else { // komenda bez argumentów
    term_send_str("\r\ncommand: >>> ");
    term_send_str(t);
    term_send_str(" <<<\r\n");
  }
}

// void cmd_led(char *arg) {
//   uint8_t i;
//   i = (uint8_t)process_arg(&arg);
//   if (i >= 0 && i <= 2) {
//     set_active_led(i);
//   }
// }

// void cmd_df(char *arg) // for "set RGB dance floor"
// {
//   uint8_t r = 0, g = 0, b = 0, err = 0;

//   if (ishex(*arg))
//     r = (uint8_t)process_hex_arg(&arg);
//   else
//     ++err;

//   if (*arg)
//     ++arg; // skip space

//   if (ishex(*arg))
//     g = (uint8_t)process_hex_arg(&arg);
//   else
//     ++err;

//   if (*arg)
//     ++arg; // skip space

//   if (ishex(*arg))
//     b = (uint8_t)process_hex_arg(&arg);
//   else
//     ++err;

//   if (!err) {
//     printf("df: %d %d %d\r\n", r, g, b);
//     for (int i = 0; i < NUM_PIXELS; ++i)
//       set_pixel(i, (g << 16) | (r << 8) | (b << 0));
//   } else {
//     printf("df: syntax error\r\n");
//   }
// }

static inline bool isdec(char c) { return c >= '0' && c <= '9'; }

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

static inline bool ishex(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }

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
          commands[n].function(txt + cmd_len + 1); // command with args, skip space
        else
          printf("Error: wrong command name or syntax error.\r\n");
      }
      found = true;
    }
  }
}

// Show error for invalid command
void cmd_invalid(char *args) { printf("Error: invalid command.\r\n"); }

// Show help for all commands or for specific command
void cmd_help(char *args) {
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

// Send string to terminal
void term_send_str(const char *src) {
  size_t len = strlen(src);
  uart_write_blocking(TERM_UART_ID, (const uint8_t *)src, len);
  uart_tx_wait_blocking(TERM_UART_ID); // wait for fifo
}

// Send string to RS485
void rs485_send_str(const char *src) {
  gpio_put(RS485_DIR_PIN, RS485_DIR_TX); // Ustaw kierunek na nadawanie
  size_t len = strlen(src);
  uart_write_blocking(RS485_ID, (const uint8_t *)src, len);
  uart_tx_wait_blocking(RS485_ID);
  gpio_put(RS485_DIR_PIN, RS485_DIR_RX); // Ustaw kierunek na odbiór
}

void led_toggle(uint pin) { gpio_put(pin, !gpio_get(pin)); }

#define N_TERM_BUF 32 // Intentionally that short
char term_buf[N_TERM_BUF];
uint32_t term_idx = 0;
uart_inst_t *term_uart = uart0; // instancja UART0

#define N_RS485_BUF 32 // Intentionally that short
char rs485_buf[N_RS485_BUF];
uint32_t rs485_uart_idx = 0;
uart_inst_t *rs485_uart; // instancja UART1

// reads data from terminal
void on_term_rx() {
  while (uart_is_readable(term_uart)) {
    uint8_t ch = uart_getc(term_uart);
    if (ch == '\r') {
      term_process_command(term_buf);

      printf(term_buf);

      term_idx = 0;
      term_buf[term_idx] = '\0';
    } else {
      if (term_idx < N_TERM_BUF - 1) { // if we have space in buffer
        term_buf[term_idx++] = ch;
        term_buf[term_idx] = '\0';
      } else {
        term_send_str("\r\nBrak miejsca w buforze wejsciowym.\r\n");
        term_idx = 0;
      }
    }
  }
}

void on_RS485_rx() {
  while (uart_is_readable(rs485_uart)) {
    uint8_t ch = uart_getc(rs485_uart); // dodaj do bufora
    if (ch == '\r') {
      term_process_command(term_buf); // gdy enter CR
      rs485_uart_idx = 0;             // Prepare for another command reception
      rs485_buf[rs485_uart_idx] = '\0';
    } else {
      if (rs485_uart_idx < N_TERM_BUF - 1) { // jeżeli mamy miejsce w buforze
        rs485_buf[rs485_uart_idx++] = ch;
        rs485_buf[rs485_uart_idx] = '\0';
      } else {
        term_send_str("\r\nBrak miejsca w buforze wejsciowym.\r\n");
        rs485_uart_idx = 0;
      }
    }
  }
}

// Set up TERM UART
void term_init(uart_inst_t *uart, uint baudrate, uint tx_pin, uint rx_pin) {
  term_uart = uart; // zapamietaj instancje UART
  uart_init(uart, baudrate);
  gpio_set_function(tx_pin, GPIO_FUNC_UART);
  gpio_set_function(rx_pin, GPIO_FUNC_UART);
  uart_set_fifo_enabled(uart,
                        false); // Turn off FIFO's - we want to do this character by character
  int UARTx_IRQ = term_uart == uart0 ? UART0_IRQ : UART1_IRQ; // Select interrupt for the UART we are using
  irq_set_exclusive_handler(UARTx_IRQ, on_term_rx);           // Set up and enable the interrupt handlers
  irq_set_enabled(UARTx_IRQ, true);
  uart_set_irq_enables(uart, true, false); // Now enable the UART to send interrupts - RX only
}

// Set up UART
void rs485_init(uart_inst_t *uart, uint baudrate, uint tx_pin, uint rx_pin, uint data_bits, uint stop_bits,
                uart_parity_t parity) {
  rs485_uart = uart; // zapamietaj instancje UART
  uart_init(uart, baudrate);
  gpio_set_function(tx_pin, GPIO_FUNC_UART);
  gpio_set_function(rx_pin, GPIO_FUNC_UART);
  uart_set_hw_flow(uart, false,
                   false);                                    // flow control CTS/RTS, we don't want these
  uart_set_format(uart, data_bits, stop_bits, parity);        // Set our data format
  uart_set_fifo_enabled(uart, false);                         // Turn off FIFO's - we want to do this char by char
  int UARTx_IRQ = uart == rs485_uart ? UART0_IRQ : UART1_IRQ; // Select interrupt for the UART
  irq_set_exclusive_handler(UARTx_IRQ, on_RS485_rx);          // Set up and enable the interrupt handlers

  irq_set_enabled(UARTx_IRQ, true);
  uart_set_irq_enables(uart, true, false); // Now enable the UART to send interrupts - RX only
}

int main() {
  stdio_init_all();

  char tmp[64]; // temporary buffer for messages

  if (cyw43_arch_init()) {
    printf("Wi-Fi init failed\n");
    return -1;
  }

  leds_init();    // inicjalizuje LED
  buttons_init(); // inicjalizuje przyciski

  // Inicjalizacja terminala
  term_init(TERM_UART_ID, TERM_BAUD_RATE, TERM_TX_PIN, TERM_RX_PIN);

  // Inicjalizacja RS485
  // gpio_init(RS485_DIR_PIN);

  // gpio_set_dir(RS485_DIR_PIN, GPIO_OUT);

  // rs485_init(RS485_ID, TRS485_BAUD_RATE, RS485_TX_PIN, RS485_RX_PIN, 8, 1, UART_PARITY_NONE);

  while (true) {
    for (int i = 0; i < N_BUTTONS; ++i) {
      if (btn_changed[i]) {
        btn_changed[i] = 0;
        control_led(i, btn_state[i] == BTN_PRESSED ? LED_ON : LED_OFF);
        sprintf(tmp, "przycisk %i stan=%i\n", i, btn_state[i]);
        uart_puts(TERM_UART_ID, tmp);
        // rs485_send_str(tmp);
      }
    }
  }
}
