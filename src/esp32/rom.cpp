#include "rom.h"
#include "config.h"

extern const unsigned char rom_start[] asm(ROM_SYMBOL_START);
extern const unsigned char rom_end[] asm(ROM_SYMBOL_END);

const unsigned char *rom_data(void)
{
  return rom_start;
}

unsigned long rom_size(void)
{
  return (unsigned long)(rom_end - rom_start);
}
