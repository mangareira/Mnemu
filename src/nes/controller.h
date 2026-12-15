#ifndef CONTROLLER_H
#define CONTROLLER_H

 
#define CTRL_REG_STROBE 0x4016
#define CTRL_REG_P2_READ 0x4017
#define CTRL_SHIFT_SILENCE_MASK 0x80

typedef enum
{
  BTN_A = (1 << 0),
  BTN_B = (1 << 1),
  BTN_SELECT = (1 << 2),
  BTN_START = (1 << 3),
  BTN_UP = (1 << 4),
  BTN_DOWN = (1 << 5),
  BTN_LEFT = (1 << 6),
  BTN_RIGHT = (1 << 7),
} controller_btn_t;

typedef struct
{
  unsigned char buttons;
  unsigned char shift;
  unsigned char strobe;
} controller_t;

void controller_init(controller_t *ctrl);
void controller_write(controller_t *ctrl, unsigned char data);
unsigned char controller_read(controller_t *ctrl);

#endif