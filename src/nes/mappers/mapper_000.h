#ifndef MAPPER_000_H
#define MAPPER_000_H

#include "../mapper.h"

#define NUM_BANKS 2
#define START_BANK_0 0x80
#define END_BANK_0 0xBF
#define START_BANK_1 0xC0
#define END_BANK_1 0xFF
#define DEFAULT_NUM_BANKS 1
#define PAGE_OFFSET 256
#define CHR_ROM_START 0x00
#define CHR_ROM_END 0x1F

typedef struct mapper_000_state
{
  cartridge_t *cart;

  unsigned char num_PGR_banks;
  unsigned char num_CHR_banks;

  unsigned char *PGR_ROM;
  unsigned char *CHR_ROM;
  unsigned char *CHR_bank;

  unsigned char *PRG_banks[NUM_BANKS];
} mapper_000_state_t;

mapper_t create_mapper_000(unsigned char PGR_banks, unsigned char CHR_banks, cartridge_t *cart);
void reset_mapper_000(mapper_t *mapper);

void mapper_000_map_pages(mapper_t *mapper, bus_t *bus);
void mapper_000_map_ppu_pages(mapper_t *mapper, ppu2C02_t *ppu);

#endif
