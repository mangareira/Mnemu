#ifndef PC_INPUT_H
#define PC_INPUT_H

#include <stdbool.h>

#include "nes/nes.h"

bool input_poll(nes_t *nes, const char **rom_path);

#endif
