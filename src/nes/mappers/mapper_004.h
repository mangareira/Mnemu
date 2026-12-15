#ifndef MAPPER_004_H
#define MAPPER_004_H

#include "../mapper.h"
#include "../mirror_mode.h"

#define NUM_PRG_BANKS_8KB 17
#define NUM_CHR_BANKS_1KB 16

 
#define MAPPER004_PRG_BANK_SIZE (8U * 1024U)
#define MAPPER004_CHR_BANK_SIZE (1U * 1024U)
#define MAPPER004_PRG_RAM_SIZE (8U * 1024U)
#define MAPPER004_PRG_START_PAGE 0x80
#define MAPPER004_PRG_HALF_PAGE 0x20
#define MAPPER004_CHR_PATTERN_START_PAGE 0x00
#define MAPPER004_CHR_PATTERN_PAGE_STEP 0x04
#define MAPPER004_RAM_START_PAGE 0x60
#define MAPPER004_RAM_END_PAGE 0x7F
#define MAPPER004_PRG_REG_END_PAGE 0x9F
#define MAPPER004_MIRROR_REG_START_PAGE 0xA0
#define MAPPER004_MIRROR_REG_END_PAGE 0xBF
#define MAPPER004_IRQ_LATCH_START_PAGE 0xC0
#define MAPPER004_IRQ_LATCH_END_PAGE 0xDF
#define MAPPER004_IRQ_ENABLE_START_PAGE 0xE0
#define MAPPER004_IRQ_ENABLE_END_PAGE 0xFF

 
#define MAPPER004_REG_SELECT_MASK 0x01
#define MAPPER004_CHR_EVEN_MASK 0xFE
#define MAPPER004_MIRROR_MASK 0x01
#define MAPPER004_PRG_PAGE_WINDOW_MASK 0x1F
#define MAPPER004_CHR_PAGE_WINDOW_MASK 0x03

typedef union bank_select
{
  unsigned char reg;
  struct
  {
    unsigned char bank_register : 3;
    unsigned char not_use : 3;
    unsigned char prg_rom_bank_mode : 1;
    unsigned char chr_rom_bank_mode : 1;
  };
} bank_select_t;

typedef union mirroring_reg
{
  unsigned char reg;
  struct
  {
    unsigned char mirror_mode : 1;
    unsigned char not_use : 7;
  };
} mirroring_reg_t;

typedef struct mapper_004_state
{
  cartridge_t *cart;

  unsigned char *RAM;

  unsigned char num_PRG_banks;
  unsigned char num_CHR_banks;
  unsigned char *ptr_prg_bank_8kb[4];
  unsigned char *ptr_chr_bank_1kb[8];

  unsigned char bank_register[8];

  bank_t prg_banks_8kb[NUM_PRG_BANKS_8KB];
  bank_t chr_banks_1kb[NUM_CHR_BANKS_1KB];

  bank_cache_t prg_8kb_cache;
  bank_cache_t chr_1kb_cache;

  bank_select_t bank_select;
  mirroring_reg_t mirroring;
  unsigned char irq_latch;
  unsigned char irq_counter;
  unsigned char irq_enable;

  unsigned short pgr_mask;
  unsigned short chr_mask;

} mapper_004_state_t;

mapper_t create_mapper_004(unsigned char PRG_banks, unsigned char CHR_banks, cartridge_t *cart);
void reset_mapper_004(mapper_t *mapper);

void mapper_004_map_pages(mapper_t *mapper, bus_t *bus);
void mapper_004_map_ppu_pages(mapper_t *mapper, ppu2C02_t *ppu);
void mapper_004_scanline(mapper_t *mapper);

#endif
