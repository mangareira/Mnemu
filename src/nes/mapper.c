#include "mapper.h"
#include "cartridge.h"

#include <stdlib.h>

void mapper_bank_init(bank_cache_t *cache, bank_t *banks, unsigned char num_banks, unsigned long bank_size, cartridge_t *cart)
{
  cache->banks = banks;
  cache->num_banks = num_banks;
  cache->tick = 0;
  cache->cart = cart;

  for (int i = 0; i < num_banks; i++)
  {
    cache->banks[i].bank_id = MAPPER_CACHE_INVALID_BANK;
    cache->banks[i].last_used = 0;
    cache->banks[i].size = bank_size;

     
     
    cache->banks[i].bank_ptr = NULL;
  }
}

unsigned char *mapper_get_bank(bank_cache_t *cache, unsigned char bank_id, rom_type_t rom)
{
   
   
  {
    const unsigned long size = cache->banks[0].size;
    const unsigned long offset = (unsigned long)bank_id * size;
    unsigned char *direct = (rom == PRG) ? cartridge_prg_ptr(cache->cart, offset, size)
                                         : cartridge_chr_ptr(cache->cart, offset, size);
    if (direct)
      return direct;
  }

   
   
  cache->tick++;

  for (int i = 0, n = cache->num_banks; i < n; i++)
  {
    if (cache->banks[i].bank_id == bank_id)
    {
      cache->banks[i].last_used = cache->tick;
      return cache->banks[i].bank_ptr;
    }
  }

  int bank_index = 0;

  unsigned long min_use = cache->banks[0].last_used;

  for (int i = 1, n = cache->num_banks; i < n; i++)
  {
    if (cache->banks[i].last_used < min_use)
    {
      min_use = cache->banks[i].last_used;
      bank_index = i;
    }
  }

  unsigned char *bank = cache->banks[bank_index].bank_ptr;
  unsigned long size = cache->banks[bank_index].size;
  if (!bank)  
  {
    bank = (unsigned char *)calloc(1, size);
    cache->banks[bank_index].bank_ptr = bank;
  }
  if (rom == PRG)
  {
    cartridge_load_prg_bank(cache->cart, bank, size, bank_id * size);
  }
  else if (rom == CHR)
  {
    cartridge_load_chr_bank(cache->cart, bank, size, bank_id * size);
  }

  cache->banks[bank_index].bank_id = bank_id;
  cache->banks[bank_index].last_used = cache->tick;

  return bank;
}