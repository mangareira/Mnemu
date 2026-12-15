#ifndef MAPPER_001_H
#define MAPPER_001_H

#include "../mapper.h"
#include "../mirror_mode.h"

#define NUM_PGR_BANKS_16KB 8
#define NUM_CHR_BANKS_8KB 1
#define NUM_CHR_BANKS_4KB 3

 
#define MAPPER001_PRG_BANK_SIZE (16U * 1024U)
#define MAPPER001_CHR_BANK_8KB_SIZE (8U * 1024U)
#define MAPPER001_CHR_BANK_4KB_SIZE (4U * 1024U)
#define MAPPER001_PRG_RAM_SIZE (8U * 1024U)
#define MAPPER001_PRG_ROM_START_PAGE 0x80
#define MAPPER001_PRG_ROM_FIRST_END_PAGE 0xBF
#define MAPPER001_PRG_ROM_SECOND_START_PAGE 0xC0
#define MAPPER001_PRG_ROM_END_PAGE 0xFF
#define MAPPER001_RAM_START_PAGE 0x60
#define MAPPER001_RAM_END_PAGE 0x7F

 
#define MAPPER001_SHIFT_RESET_BIT 0x80
#define MAPPER001_SHIFT_DATA_MASK 0x01
#define MAPPER001_SHIFT_LOAD_HIGH_BIT 4
#define MAPPER001_REG_SELECT_SHIFT 13
#define MAPPER001_REG_SELECT_MASK 0x03
#define MAPPER001_LOAD_MASK 0x1F
#define MAPPER001_CHR_PAIR_MASK 0x1E
#define MAPPER001_PRG_PAIR_MASK 0x0E
#define MAPPER001_PRG_MASK 0x0F
#define MAPPER001_CONTROL_OR_MASK 0x0C
#define MAPPER001_CONTROL_RESET_MASK 0x1C
#define MAPPER001_CHR_4KB_OFFSET 0x1000
#define MAPPER001_CHR_FIRST_HALF_END_PAGE 0x0F
#define MAPPER001_CHR_SECOND_HALF_START_PAGE 0x10

typedef union load_reg
{
  unsigned char reg;
  struct
  {
    unsigned char data_shift : 1;
    unsigned char not_use : 6;
    unsigned char reset_shift : 1;
  };

} load_reg_t;

typedef union control
{
  unsigned char reg;
  struct
  {
    unsigned char nametable_arrangement : 2;
    unsigned char prg_rom_bank_mode : 2;
    unsigned char chr_bank_mode : 1;
    unsigned char not_use : 3;
  };

} control_t;

typedef struct mapper_001_state
{
  cartridge_t *cart;

  unsigned char *RAM;
  unsigned char *CHR_RAM;

  unsigned char num_PGR_banks;
  unsigned char num_CHR_banks;
  unsigned char *ptr_prg_bank_16kb[4];
  unsigned char *ptr_chr_bank_8kb;
  unsigned char *ptr_chr_bank_4kb[2];

  bank_t prg_banks_16kb[NUM_PGR_BANKS_16KB];
  bank_t chr_banks_8kb[NUM_CHR_BANKS_8KB];
  bank_t chr_banks_4kb[NUM_CHR_BANKS_4KB];

  bank_cache_t prg_16kb_cache;
  bank_cache_t chr_8kb_cache;
  bank_cache_t chr_4kb_cache;

  load_reg_t load;
  control_t control;
  unsigned char load_writes;

  unsigned char CHR_bank_0;
  unsigned char CHR_bank_1;
  unsigned char PRG_bank;

} mapper_001_state_t;

mapper_t create_mapper_001(unsigned char PGR_banks, unsigned char CHR_banks, cartridge_t *cart);
void reset_mapper_001(mapper_t *mapper);

void mapper_001_map_pages(mapper_t *mapper, bus_t *bus);
void mapper_001_map_ppu_pages(mapper_t *mapper, ppu2C02_t *ppu);

#endif  
