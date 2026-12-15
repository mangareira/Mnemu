#ifndef CARTRIDGE_H
#define CARTRIDGE_H

#include <stdio.h>

#include "mirror_mode.h"
#include "mapper.h"
#include "ppu.h"

#define HAS_TRAINER (1 << 2)
#define TEST_LSB (1 << 0)
#define HIGH_NIBBLE 0xF0
#define PRG_BANK_SIZE 16384
#define CHR_BANK_SIZE 8192
#define OFFSET_TRAINER 512

typedef struct bus_t bus_t;

typedef struct cartridge
{
   
   
   
   
   
  const unsigned char *rom_data;
  unsigned long rom_size;
  int rom_owned;  
  unsigned int prg_base;
  unsigned int chr_base;
  unsigned char number_prg_banks;
  unsigned char number_chr_banks;
  int is_valid;
  struct bus_t *bus;

  mirror_t hardware_mirror;
  mirror_t mirror;
  mapper_t mapper;
  unsigned char mapper_id;
} cartridge_t;

struct cartridge_header
{
  char name[4];
  unsigned char prg_rom_chunks;
  unsigned char chr_rom_chunks;
  unsigned char mapper1;
  unsigned char mapper2;
  unsigned char prg_ram_size;
  unsigned char tv_system;
  unsigned char tv_system2;
  char unused[5];
};

cartridge_t *cartridge_init(const char *filename);
 
cartridge_t *cartridge_init_memory(const unsigned char *data, unsigned long size);
void cartridge_reset(cartridge_t *cart);
void cartridge_destroy(cartridge_t *cart);

void cartridge_map_pages(cartridge_t *cart, bus_t *bus);
void cartridge_map_ppu_pages(cartridge_t *cart, ppu2C02_t *ppu);
void cartridge_ppu_scanline(cartridge_t *cart);
void cartridge_set_mirror_mode(cartridge_t *cart, mirror_t mirror);
mirror_t cartridge_get_mirror_mode(cartridge_t *cart);
int cartridge_is_valid(cartridge_t *cart);
void cartridge_create_mapper(cartridge_t *cart);
void cartridge_load_prg_bank(cartridge_t *cart, unsigned char *bank, unsigned short size, unsigned int offset);
void cartridge_load_chr_bank(cartridge_t *cart, unsigned char *bank, unsigned short size, unsigned int offset);
void cartridge_irq(cartridge_t *cart);
 
unsigned char *cartridge_prg_ptr(cartridge_t *cart, unsigned long offset, unsigned long size);
unsigned char *cartridge_chr_ptr(cartridge_t *cart, unsigned long offset, unsigned long size);

#endif