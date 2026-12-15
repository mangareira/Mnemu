#include "mapper_004.h"
#include "../bus.h"
#include "../ppu.h"
#include "../cartridge.h"

#include <stdlib.h>
#include <string.h>

const mirror_t mapper_004_mirror[2] = {
    MIRROR_VERTICAL,
    MIRROR_HORIZONTAL};

static inline unsigned char *get_pgr_bank(mapper_004_state_t *state, unsigned char index);
static inline unsigned char *get_chr_bank(mapper_004_state_t *state, unsigned char index);

static void mapper_004_remap_windows(mapper_004_state_t *state, bus_t *bus)
{
  unsigned char *windows[4] = {
      state->ptr_prg_bank_8kb[0], state->ptr_prg_bank_8kb[1],
      state->ptr_prg_bank_8kb[2], state->ptr_prg_bank_8kb[3]};

  for (int i = 0; i < 4; i++)
  {
    int base = MAPPER004_PRG_START_PAGE + (i * MAPPER004_PRG_HALF_PAGE);
    for (int p = 0; p <= MAPPER004_PRG_PAGE_WINDOW_MASK; p++)
    {
      bus->read_pages[base + p] = windows[i] + (p * PAGE_SIZE);
    }
  }
}

static void mapper_004_remap_chr_pages(mapper_004_state_t *state, ppu2C02_t *ppu)
{
  unsigned char *windows[8] = {
      state->ptr_chr_bank_1kb[0], state->ptr_chr_bank_1kb[1],
      state->ptr_chr_bank_1kb[2], state->ptr_chr_bank_1kb[3],
      state->ptr_chr_bank_1kb[4], state->ptr_chr_bank_1kb[5],
      state->ptr_chr_bank_1kb[6], state->ptr_chr_bank_1kb[7]};

  for (int i = 0; i < 8; i++)
  {
    int base = MAPPER004_CHR_PATTERN_START_PAGE + (i * MAPPER004_CHR_PATTERN_PAGE_STEP);
    for (int p = 0; p <= MAPPER004_CHR_PAGE_WINDOW_MASK; p++)
    {
      ppu->ppu_read_pages[base + p] = windows[i] + (p * PAGE_SIZE);
    }
  }
}

static void mapper_004_bank_write(bus_t *bus, unsigned short addr, unsigned char data)
{
  mapper_004_state_t *state = (mapper_004_state_t *)bus->cart->mapper.state;
  if (!(addr & MAPPER004_REG_SELECT_MASK))
  {
    state->bank_select.reg = data;
    return;
  }

  state->bank_register[state->bank_select.bank_register] = data;

  unsigned char bank_register[10];
  bank_register[0] = (state->bank_register[0] & MAPPER004_CHR_EVEN_MASK) & state->chr_mask;
  bank_register[1] = (state->bank_register[1] & MAPPER004_CHR_EVEN_MASK) & state->chr_mask;
  bank_register[2] = state->bank_register[2] & state->chr_mask;
  bank_register[3] = state->bank_register[3] & state->chr_mask;
  bank_register[4] = state->bank_register[4] & state->chr_mask;
  bank_register[5] = state->bank_register[5] & state->chr_mask;
  bank_register[6] = state->bank_register[6] & state->pgr_mask;
  bank_register[7] = state->bank_register[7] & state->pgr_mask;
  bank_register[8] = ((state->bank_register[0] & MAPPER004_CHR_EVEN_MASK) + 1) & state->chr_mask;
  bank_register[9] = ((state->bank_register[1] & MAPPER004_CHR_EVEN_MASK) + 1) & state->chr_mask;
  if (state->bank_select.chr_rom_bank_mode)
  {
    state->ptr_chr_bank_1kb[0] = get_chr_bank(state, bank_register[2]);
    state->ptr_chr_bank_1kb[1] = get_chr_bank(state, bank_register[3]);
    state->ptr_chr_bank_1kb[2] = get_chr_bank(state, bank_register[4]);
    state->ptr_chr_bank_1kb[3] = get_chr_bank(state, bank_register[5]);
    state->ptr_chr_bank_1kb[4] = get_chr_bank(state, bank_register[0]);
    state->ptr_chr_bank_1kb[5] = get_chr_bank(state, bank_register[8]);
    state->ptr_chr_bank_1kb[6] = get_chr_bank(state, bank_register[1]);
    state->ptr_chr_bank_1kb[7] = get_chr_bank(state, bank_register[9]);
  }
  else
  {
    state->ptr_chr_bank_1kb[0] = get_chr_bank(state, bank_register[0]);
    state->ptr_chr_bank_1kb[1] = get_chr_bank(state, bank_register[8]);
    state->ptr_chr_bank_1kb[2] = get_chr_bank(state, bank_register[1]);
    state->ptr_chr_bank_1kb[3] = get_chr_bank(state, bank_register[9]);
    state->ptr_chr_bank_1kb[4] = get_chr_bank(state, bank_register[2]);
    state->ptr_chr_bank_1kb[5] = get_chr_bank(state, bank_register[3]);
    state->ptr_chr_bank_1kb[6] = get_chr_bank(state, bank_register[4]);
    state->ptr_chr_bank_1kb[7] = get_chr_bank(state, bank_register[5]);
  }

  if (state->bank_select.prg_rom_bank_mode)
  {
    state->ptr_prg_bank_8kb[0] = get_pgr_bank(state, (state->num_PRG_banks * 2) - 2);
    state->ptr_prg_bank_8kb[2] = get_pgr_bank(state, bank_register[6]);
  }
  else
  {
    state->ptr_prg_bank_8kb[0] = get_pgr_bank(state, bank_register[6]);
    state->ptr_prg_bank_8kb[2] = get_pgr_bank(state, (state->num_PRG_banks * 2) - 2);
  }
  state->ptr_prg_bank_8kb[1] = get_pgr_bank(state, bank_register[7]);
  state->ptr_prg_bank_8kb[3] = get_pgr_bank(state, (state->num_PRG_banks * 2) - 1);

  mapper_004_remap_windows(state, bus);
  mapper_004_remap_chr_pages(state, &bus->ppu);
  return;
}

static void mapper_004_mirror_write(bus_t *bus, unsigned short addr, unsigned char data)
{
  mapper_004_state_t *state = (mapper_004_state_t *)bus->cart->mapper.state;

  state->mirroring.reg = data;

  if (!(addr & MAPPER004_MIRROR_MASK))
  {
    cartridge_set_mirror_mode(state->cart, mapper_004_mirror[state->mirroring.mirror_mode]);
  }
}

static void mapper_004_irq_latch_write(bus_t *bus, unsigned short addr, unsigned char data)
{
  mapper_004_state_t *state = (mapper_004_state_t *)bus->cart->mapper.state;

  if (!(addr & MAPPER004_REG_SELECT_MASK))
  {
    state->irq_latch = data;
  }
  else
  {
    state->irq_counter = 0;
  }
}

static void mapper_004_irq_enable_write(bus_t *bus, unsigned short addr, unsigned char data)
{
  mapper_004_state_t *state = (mapper_004_state_t *)bus->cart->mapper.state;

  state->irq_enable = (addr & MAPPER004_REG_SELECT_MASK);
}

mapper_t create_mapper_004(unsigned char PRG_banks, unsigned char CHR_banks, cartridge_t *cart)
{
  mapper_t mapper;
  mapper_004_state_t *state = calloc(1, sizeof(mapper_004_state_t));

  state->RAM = (unsigned char *)malloc(MAPPER004_PRG_RAM_SIZE);

  mapper_bank_init(&state->prg_8kb_cache, state->prg_banks_8kb, NUM_PRG_BANKS_8KB, MAPPER004_PRG_BANK_SIZE, cart);
  mapper_bank_init(&state->chr_1kb_cache, state->chr_banks_1kb, NUM_CHR_BANKS_1KB, MAPPER004_CHR_BANK_SIZE, cart);

  state->num_PRG_banks = PRG_banks;
  state->num_CHR_banks = CHR_banks;
  state->cart = cart;
  mapper.state = state;
  return mapper;
}

void reset_mapper_004(mapper_t *mapper)
{
  mapper_004_state_t *state = (mapper_004_state_t *)mapper->state;
  memset(state->RAM, 0, MAPPER004_PRG_RAM_SIZE);

  state->ptr_prg_bank_8kb[0] = mapper_get_bank(&state->prg_8kb_cache, 0, PRG);
  state->ptr_prg_bank_8kb[1] = mapper_get_bank(&state->prg_8kb_cache, 0, PRG);
  state->ptr_prg_bank_8kb[2] =
      mapper_get_bank(&state->prg_8kb_cache, (state->num_PRG_banks * 2) - 2, PRG);
  state->ptr_prg_bank_8kb[3] =
      mapper_get_bank(&state->prg_8kb_cache, (state->num_PRG_banks * 2) - 1, PRG);

  state->ptr_chr_bank_1kb[0] = mapper_get_bank(&state->chr_1kb_cache, 0, CHR);
  state->ptr_chr_bank_1kb[1] = mapper_get_bank(&state->chr_1kb_cache, 0, CHR);
  state->ptr_chr_bank_1kb[2] = mapper_get_bank(&state->chr_1kb_cache, 0, CHR);
  state->ptr_chr_bank_1kb[3] = mapper_get_bank(&state->chr_1kb_cache, 0, CHR);
  state->ptr_chr_bank_1kb[4] = mapper_get_bank(&state->chr_1kb_cache, 0, CHR);
  state->ptr_chr_bank_1kb[5] = mapper_get_bank(&state->chr_1kb_cache, 0, CHR);
  state->ptr_chr_bank_1kb[6] = mapper_get_bank(&state->chr_1kb_cache, 0, CHR);
  state->ptr_chr_bank_1kb[7] = mapper_get_bank(&state->chr_1kb_cache, 0, CHR);

  state->bank_select.reg = 0x00;
  state->irq_latch = 0x00;
  state->irq_counter = 0x00;
  state->irq_enable = 0;
  state->pgr_mask = (state->num_PRG_banks * 2) - 1;
  state->chr_mask = (state->num_CHR_banks * 8) - 1;
  cartridge_set_mirror_mode(state->cart, MIRROR_HORIZONTAL);
}

void mapper_004_map_pages(mapper_t *mapper, bus_t *bus)
{
  mapper_004_state_t *state = (mapper_004_state_t *)mapper->state;

  for (int p = MAPPER004_RAM_START_PAGE; p <= MAPPER004_RAM_END_PAGE; p++)
  {
    bus->read_pages[p] = state->RAM + ((p - MAPPER004_RAM_START_PAGE) * PAGE_SIZE);
    bus->write_pages[p] = state->RAM + ((p - MAPPER004_RAM_START_PAGE) * PAGE_SIZE);
  }

  for (int p = MAPPER004_PRG_START_PAGE; p <= MAPPER004_PRG_REG_END_PAGE; p++)
  {

    bus->write_handlers[p] = mapper_004_bank_write;
  }

  for (int p = MAPPER004_MIRROR_REG_START_PAGE; p <= MAPPER004_MIRROR_REG_END_PAGE; p++)
  {
    bus->write_handlers[p] = mapper_004_mirror_write;
  }

  for (int p = MAPPER004_IRQ_LATCH_START_PAGE; p <= MAPPER004_IRQ_LATCH_END_PAGE; p++)
  {
    bus->write_handlers[p] = mapper_004_irq_latch_write;
  }

  for (int p = MAPPER004_IRQ_ENABLE_START_PAGE; p <= MAPPER004_IRQ_ENABLE_END_PAGE; p++)
  {
    bus->write_handlers[p] = mapper_004_irq_enable_write;
  }

  mapper_004_remap_windows(state, bus);
}

void mapper_004_map_ppu_pages(mapper_t *mapper, ppu2C02_t *ppu)
{

  mapper_004_state_t *state = (mapper_004_state_t *)mapper->state;
  mapper_004_remap_chr_pages(state, ppu);
}

void mapper_004_scanline(mapper_t *mapper)
{
  mapper_004_state_t *state = (mapper_004_state_t *)mapper->state;

  if (state->irq_counter == 0)
  {
    state->irq_counter = state->irq_latch;
  }
  else
  {
    state->irq_counter--;
    if ((state->irq_counter == 0) && state->irq_enable)
    {
      cartridge_irq(state->cart);
    }
  }

  return;
}

inline unsigned char *get_pgr_bank(mapper_004_state_t *state, unsigned char index)
{
  return mapper_get_bank(&state->prg_8kb_cache, index, PRG);
}

inline unsigned char *get_chr_bank(mapper_004_state_t *state, unsigned char index)
{
  return mapper_get_bank(&state->chr_1kb_cache, index, CHR);
}
