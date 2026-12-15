#include <Arduino.h>

#include "frame_pacer.h"
#include "nes.h"

static unsigned long next_frame = 0;

void frame_pacer_start(void)
{
  next_frame = micros();
}

bool frame_pacer_wait(void)
{
  next_frame += NES_FRAME_TIME_US;
  const long wait = (long)(next_frame - micros());

  if (wait > 0)
  {
    delayMicroseconds(wait);
    return false;
  }

  if (wait < -(long)NES_FRAME_TIME_US)
    next_frame = micros();
  return true;
}
