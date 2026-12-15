#include <Arduino.h>

#include "input.h"
#include "config.h"
#include "nes.h"

struct button_pin_t
{
  unsigned char gpio;
  unsigned char mask;
};

static const button_pin_t BUTTON_PINS[] = {
    {BUTTON_GPIO_A, NES_BUTTON_A},
    {BUTTON_GPIO_B, NES_BUTTON_B},
    {BUTTON_GPIO_SELECT, NES_BUTTON_SELECT},
    {BUTTON_GPIO_START, NES_BUTTON_START},
    {BUTTON_GPIO_UP, NES_BUTTON_UP},
    {BUTTON_GPIO_DOWN, NES_BUTTON_DOWN},
    {BUTTON_GPIO_LEFT, NES_BUTTON_LEFT},
    {BUTTON_GPIO_RIGHT, NES_BUTTON_RIGHT},
};

static const size_t NUM_BUTTONS = sizeof(BUTTON_PINS) / sizeof(BUTTON_PINS[0]);

void input_init(void)
{
  for (size_t i = 0; i < NUM_BUTTONS; i++)
    pinMode(BUTTON_PINS[i].gpio, INPUT_PULLUP);
}

unsigned char input_read(void)
{
  unsigned char mask = 0;
  for (size_t i = 0; i < NUM_BUTTONS; i++)
    if (digitalRead(BUTTON_PINS[i].gpio) == LOW)
      mask |= BUTTON_PINS[i].mask;
  return mask;
}
