#ifndef MAPPER_H
#define MAPPER_H

#include "rom_type.h"

 
#define MAPPER_CACHE_INVALID_BANK 0xFF

typedef struct bus_t bus_t;
typedef struct ppu2C02 ppu2C02_t;
typedef struct cartridge cartridge_t;

typedef struct mapper_t
{
  void *state;
} mapper_t;

typedef struct bank
{
  unsigned char bank_id;
  unsigned char *bank_ptr;
  unsigned long last_used;
  unsigned long size;
} bank_t;

typedef struct bank_cache
{
  bank_t *banks;
  unsigned char num_banks;
  unsigned long tick;
  cartridge_t *cart;
} bank_cache_t;

void mapper_bank_init(bank_cache_t *cache, bank_t *banks, unsigned char num_banks, unsigned long bank_size, cartridge_t *cart);
unsigned char *mapper_get_bank(bank_cache_t *cache, unsigned char bank_id, rom_type_t rom);

#endif