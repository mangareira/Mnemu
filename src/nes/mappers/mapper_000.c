#include "mapper_000.h"
#include "../cartridge.h"
#include "../bus.h"
#include "../ppu.h"

#include <stdlib.h>

mapper_t create_mapper_000(unsigned char PGR_banks, unsigned char CHR_banks, cartridge_t *cart)
{
  mapper_t mapper;
  mapper_000_state_t *state = calloc(1, sizeof(mapper_000_state_t));

  state->PGR_ROM = calloc(1, (PGR_banks > 0 ? PGR_banks : DEFAULT_NUM_BANKS) * PRG_BANK_SIZE);
  state->CHR_ROM = calloc(1, (CHR_banks > 0 ? CHR_banks : DEFAULT_NUM_BANKS) * CHR_BANK_SIZE);

  state->cart = cart;
  state->num_PGR_banks = PGR_banks;
  state->num_CHR_banks = CHR_banks;

  mapper.state = state;

  return mapper;
}

void reset_mapper_000(mapper_t *mapper)
{
  mapper_000_state_t *state = (mapper_000_state_t *)mapper->state;

  state->PRG_banks[0] = &state->PGR_ROM[0];
  state->PRG_banks[1] =
      (state->num_PGR_banks > 1) ? &state->PGR_ROM[PRG_BANK_SIZE] : &state->PGR_ROM[0];
  state->CHR_bank = &state->CHR_ROM[0];

  cartridge_load_prg_bank(state->cart, state->PRG_banks[0], PRG_BANK_SIZE, 0);

  if (state->num_PGR_banks > DEFAULT_NUM_BANKS)
  {
    cartridge_load_prg_bank(state->cart, state->PRG_banks[1], PRG_BANK_SIZE, PRG_BANK_SIZE);
  }

  if (state->num_CHR_banks > 0)
  {
    cartridge_load_chr_bank(state->cart, state->CHR_bank, CHR_BANK_SIZE, 0);
  }
}

void mapper_000_map_pages(mapper_t *mapper, bus_t *bus)
{
  mapper_000_state_t *state = (mapper_000_state_t *)mapper->state;

  for (int p = START_BANK_0; p <= END_BANK_0; p++)
  {
    bus->read_pages[p] = state->PRG_banks[0] + ((p - START_BANK_0) * PAGE_SIZE);
  }

  for (int p = START_BANK_1; p <= END_BANK_1; p++)
  {
    bus->read_pages[p] = state->PRG_banks[1] + ((p - START_BANK_1) * PAGE_SIZE);
  }
}

void mapper_000_map_ppu_pages(mapper_t *mapper, ppu2C02_t *ppu)
{
  mapper_000_state_t *state = (mapper_000_state_t *)mapper->state;

  for (int p = CHR_ROM_START; p <= CHR_ROM_END; p++)
  {
    ppu->ppu_read_pages[p] = state->CHR_bank + (p * PAGE_SIZE);
    if (state->num_CHR_banks == 0)
      ppu->ppu_write_pages[p] = state->CHR_bank + (p * PAGE_SIZE);
  }
}
