#include "controller.h"

void controller_init(controller_t *ctrl)
{
  ctrl->buttons = 0;
  ctrl->shift = 0;
  ctrl->strobe = 0;
}

void controller_write(controller_t *ctrl, unsigned char data)
{
  ctrl->strobe = data & 1;
  if (ctrl->strobe)
  {
    ctrl->shift = ctrl->buttons;
  }
}

unsigned char controller_read(controller_t *ctrl)
{
  unsigned char result = ctrl->shift & 1;
  if (!ctrl->strobe)
  {
    ctrl->shift >>= 1;
    ctrl->shift |= CTRL_SHIFT_SILENCE_MASK;
  }

  return result;
}
