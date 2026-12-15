#include "mapper_001.h"
#include "../bus.h"
#include "../ppu.h"
#include "../cartridge.h"

#include <stdlib.h>

const mirror_t mapper_001_mirror[4] = {
    MIRROR_ONESCREEN_LO,
    MIRROR_ONESCREEN_HI,
    MIRROR_VERTICAL,
    MIRROR_HORIZONTAL};

static inline unsigned char *get_pgr_bank(mapper_001_state_t *state, unsigned char index);
static inline unsigned char *get_chr_bank_8kb(mapper_001_state_t *state, unsigned char index);
static inline unsigned char *get_chr_bank_4kb(mapper_001_state_t *state, unsigned char index);
static inline void load_chr_ram(mapper_001_state_t *state, unsigned char *bank, unsigned short size, unsigned long offest);

static void mapper_001_remap_windows(mapper_001_state_t *state, bus_t *bus)
{
  unsigned char *windows[2];

  if (state->control.prg_rom_bank_mode < 2)
  {
    for (int p = 0; p < 2; p++)
    {
      windows[p] = state->ptr_prg_bank_16kb[p + 2];
    }
  }

  else
  {
    for (int p = 0; p < 2; p++)
    {
      windows[p] = state->ptr_prg_bank_16kb[p];
    }
  }

  for (int p = MAPPER001_PRG_ROM_START_PAGE; p <= MAPPER001_PRG_ROM_FIRST_END_PAGE; p++)
  {
    bus->read_pages[p] = windows[0] + ((p - MAPPER001_PRG_ROM_START_PAGE) * PAGE_SIZE);
  }

  for (int p = MAPPER001_PRG_ROM_SECOND_START_PAGE; p <= MAPPER001_PRG_ROM_END_PAGE; p++)
  {
    bus->read_pages[p] = windows[1] + ((p - MAPPER001_PRG_ROM_SECOND_START_PAGE) * PAGE_SIZE);
  }
}

static void mapper_001_remap_chr_pages(mapper_001_state_t *state, ppu2C02_t *ppu)
{
  if (state->control.chr_bank_mode == 0)
  {
    for (int p = 0x00; p <= PPU_END_PAGE; p++)
    {
      ppu->ppu_read_pages[p] = state->ptr_chr_bank_8kb + (p * PAGE_SIZE);

      if (state->num_CHR_banks == 0)
      {
        ppu->ppu_write_pages[p] = state->ptr_chr_bank_8kb + (p * PAGE_SIZE);
      }
    }

    return;
  }

  for (int p = 0x00; p <= MAPPER001_CHR_FIRST_HALF_END_PAGE; p++)
  {
    ppu->ppu_read_pages[p] = state->ptr_chr_bank_4kb[0] + (p * PAGE_SIZE);
    if (state->num_CHR_banks == 0)
    {
      ppu->ppu_write_pages[p] = state->ptr_chr_bank_4kb[0] + (p * PAGE_SIZE);
    }
  }

  for (int p = MAPPER001_CHR_SECOND_HALF_START_PAGE; p <= PPU_END_PAGE; p++)
  {
    ppu->ppu_read_pages[p] = state->ptr_chr_bank_4kb[1] + ((p - MAPPER001_CHR_SECOND_HALF_START_PAGE) * PAGE_SIZE);
    if (state->num_CHR_banks == 0)
    {
      ppu->ppu_write_pages[p] = state->ptr_chr_bank_4kb[1] + ((p - MAPPER001_CHR_SECOND_HALF_START_PAGE) * PAGE_SIZE);
    }
  }
}

static void mapper_001_shift_write(bus_t *bus, unsigned short addr, unsigned char data)
{
  mapper_001_state_t *state = (mapper_001_state_t *)bus->cart->mapper.state;

  if (!(data & MAPPER001_SHIFT_RESET_BIT))
  {
    state->load.reg = (state->load.reg >> 1) | ((data & MAPPER001_SHIFT_DATA_MASK) << MAPPER001_SHIFT_LOAD_HIGH_BIT);
    state->load_writes++;

    if (state->load_writes == 5)
    {
      switch ((addr >> MAPPER001_REG_SELECT_SHIFT) & MAPPER001_REG_SELECT_MASK)
      {
      case 0:
        state->control.reg = state->load.reg & MAPPER001_LOAD_MASK;
        cartridge_set_mirror_mode(state->cart, mapper_001_mirror[state->control.nametable_arrangement]);
        break;
      case 1:
        state->CHR_bank_0 = state->load.reg & MAPPER001_LOAD_MASK;
        if (state->control.chr_bank_mode == 0)
        {
          if (state->num_CHR_banks == 0)
          {
            load_chr_ram(state, state->ptr_chr_bank_8kb, MAPPER001_CHR_BANK_8KB_SIZE, (state->CHR_bank_0 & MAPPER001_CHR_PAIR_MASK) * MAPPER001_CHR_BANK_8KB_SIZE);
          }
          else
          {
            state->ptr_chr_bank_8kb = get_chr_bank_8kb(state, state->CHR_bank_0 & MAPPER001_CHR_PAIR_MASK);
          }
        }
        else
        {
          if (state->num_CHR_banks == 0)
          {
            load_chr_ram(state, state->ptr_chr_bank_4kb[0], MAPPER001_CHR_BANK_4KB_SIZE, state->CHR_bank_0 * MAPPER001_CHR_BANK_4KB_SIZE);
          }
          else
          {
            state->ptr_chr_bank_4kb[0] = get_chr_bank_4kb(state, state->CHR_bank_0);
          }
        }

        mapper_001_remap_chr_pages(state, &bus->ppu);
        break;
      case 2:
        state->CHR_bank_1 = state->load.reg & MAPPER001_LOAD_MASK;

        if (state->control.chr_bank_mode == 1)
        {
          if (state->num_CHR_banks == 0)
          {
            load_chr_ram(state, state->ptr_chr_bank_4kb[1], MAPPER001_CHR_BANK_4KB_SIZE, state->CHR_bank_1 * MAPPER001_CHR_BANK_4KB_SIZE);
          }
          else
          {
            state->ptr_chr_bank_4kb[1] = get_chr_bank_4kb(state, state->CHR_bank_1);
          }
        }

        mapper_001_remap_chr_pages(state, &bus->ppu);

        break;

      case 3:
        state->PRG_bank = state->load.reg & MAPPER001_LOAD_MASK;

        switch (state->control.prg_rom_bank_mode)
        {
        case 0:
        case 1:
          state->ptr_prg_bank_16kb[2] = get_pgr_bank(state, state->PRG_bank & MAPPER001_PRG_PAIR_MASK);
          state->ptr_prg_bank_16kb[3] = get_pgr_bank(state, (state->PRG_bank & MAPPER001_PRG_PAIR_MASK) + 1);
          break;
        case 2:
          state->ptr_prg_bank_16kb[0] = get_pgr_bank(state, 0);
          state->ptr_prg_bank_16kb[1] = get_pgr_bank(state, state->PRG_bank & MAPPER001_PRG_MASK);
          break;
        case 3:
          state->ptr_prg_bank_16kb[0] = get_pgr_bank(state, state->PRG_bank & MAPPER001_PRG_MASK);
          state->ptr_prg_bank_16kb[1] = get_pgr_bank(state, state->num_PGR_banks - 1);
          break;
        default:

          break;
        }

        mapper_001_remap_windows(state, bus);
        break;
      default:
        break;
      }
      state->load.reg = 0x00;
      state->load_writes = 0;
    }
  }
  else
  {
    state->load.reg = 0x00;
    state->load_writes = 0;
    state->control.reg |= MAPPER001_CONTROL_OR_MASK;
  }
}

mapper_t create_mapper_001(unsigned char PGR_banks, unsigned char CHR_banks, cartridge_t *cart)
{
  mapper_t mapper;
  mapper_001_state_t *state = calloc(1, sizeof(mapper_001_state_t));

  mapper_bank_init(&state->prg_16kb_cache, state->prg_banks_16kb, NUM_PGR_BANKS_16KB, MAPPER001_PRG_BANK_SIZE, cart);
  if (CHR_banks == 0)
  {
    state->CHR_RAM = (unsigned char *)malloc(MAPPER001_CHR_BANK_8KB_SIZE);
    memset(state->CHR_RAM, 0, MAPPER001_CHR_BANK_8KB_SIZE);
  }
  else
  {
    mapper_bank_init(&state->chr_8kb_cache, state->chr_banks_8kb, NUM_CHR_BANKS_8KB, MAPPER001_CHR_BANK_8KB_SIZE, cart);
    mapper_bank_init(&state->chr_4kb_cache, state->chr_banks_4kb, NUM_CHR_BANKS_4KB, MAPPER001_CHR_BANK_4KB_SIZE, cart);
  }

  state->RAM = (unsigned char *)malloc(MAPPER001_PRG_RAM_SIZE);
  state->num_PGR_banks = PGR_banks;
  state->num_CHR_banks = CHR_banks;
  state->cart = cart;
  mapper.state = state;

  return mapper;
}

void reset_mapper_001(mapper_t *mapper)
{
  mapper_001_state_t *state = (mapper_001_state_t *)mapper->state;
  memset(state->RAM, 0, MAPPER001_PRG_RAM_SIZE);
  if (state->CHR_RAM)
  {
    memset(state->CHR_RAM, 0, MAPPER001_CHR_BANK_8KB_SIZE);
  }

  if (state->num_CHR_banks == 0)
  {
    state->ptr_chr_bank_8kb = state->CHR_RAM;
    state->ptr_chr_bank_4kb[0] = state->CHR_RAM;
    state->ptr_chr_bank_4kb[1] = state->CHR_RAM + MAPPER001_CHR_4KB_OFFSET;
  }
  else
  {
    state->ptr_chr_bank_8kb = mapper_get_bank(&state->chr_8kb_cache, 0, CHR);
    state->ptr_chr_bank_4kb[0] = mapper_get_bank(&state->chr_4kb_cache, 0, CHR);
    state->ptr_chr_bank_4kb[1] = mapper_get_bank(&state->chr_4kb_cache, 1, CHR);
  }

  state->ptr_prg_bank_16kb[0] = mapper_get_bank(&state->prg_16kb_cache, 0, PRG);
  state->ptr_prg_bank_16kb[1] = mapper_get_bank(&state->prg_16kb_cache, state->num_PGR_banks - 1, PRG);
  state->ptr_prg_bank_16kb[2] = mapper_get_bank(&state->prg_16kb_cache, 0, PRG);
  state->ptr_prg_bank_16kb[3] = mapper_get_bank(&state->prg_16kb_cache, 1, PRG);

  state->load.reg = 0x00;
  state->control.reg = MAPPER001_CONTROL_RESET_MASK;
  state->load_writes = 0;
  state->CHR_bank_0 = 0x00;
  state->CHR_bank_1 = 0x00;
  state->PRG_bank = 0x00;
  cartridge_set_mirror_mode(state->cart, MIRROR_HORIZONTAL);
}

void mapper_001_map_pages(mapper_t *mapper, bus_t *bus)
{
  mapper_001_state_t *state = (mapper_001_state_t *)mapper->state;

  for (int p = MAPPER001_RAM_START_PAGE; p <= MAPPER001_RAM_END_PAGE; p++)
  {
    bus->read_pages[p] = state->RAM + ((p - MAPPER001_RAM_START_PAGE) * PAGE_SIZE);
    bus->write_pages[p] = state->RAM + ((p - MAPPER001_RAM_START_PAGE) * PAGE_SIZE);
  }

  for (int p = MAPPER001_PRG_ROM_START_PAGE; p <= MAPPER001_PRG_ROM_END_PAGE; p++)
  {
    bus->write_handlers[p] = mapper_001_shift_write;
  }
  mapper_001_remap_windows(state, bus);
}

void mapper_001_map_ppu_pages(mapper_t *mapper, ppu2C02_t *ppu)
{
  mapper_001_state_t *state = (mapper_001_state_t *)mapper->state;
  mapper_001_remap_chr_pages(state, ppu);
}

inline unsigned char *get_pgr_bank(mapper_001_state_t *state, unsigned char index)
{
  return mapper_get_bank(&state->prg_16kb_cache, index, PRG);
}

inline unsigned char *get_chr_bank_8kb(mapper_001_state_t *state, unsigned char index)
{
  return mapper_get_bank(&state->chr_8kb_cache, index, CHR);
}

inline unsigned char *get_chr_bank_4kb(mapper_001_state_t *state, unsigned char index)
{
  return mapper_get_bank(&state->chr_4kb_cache, index, CHR);
}

inline void load_chr_ram(mapper_001_state_t *state, unsigned char *bank, unsigned short size, unsigned long offest)
{
  cartridge_load_chr_bank(state->cart, bank, size, offest);
}
