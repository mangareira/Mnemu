#ifndef BUS_H

#define BUS_H

#include "cpu6502.h"
#include "ppu.h"
#include "controller.h"
#include "apu.h"

#include <string.h>

#define RAM_SIZE 0x0800
#define PAGE_SIZE 256
#define NUM_PAGES 256
#define BUS_PAGE_SHIFT 8
#define BUS_PAGE_OFFSET_MASK 0xFF
#define BUS_RAM_START_PAGE 0x00
#define BUS_RAM_END_PAGE 0x1F
#define BUS_RAM_MIRROR_PAGES (RAM_SIZE / PAGE_SIZE)
#define BUS_PPU_REG_START_PAGE 0x20
#define BUS_PPU_REG_END_PAGE 0x3F
 
#define BUS_APU_IO_PAGE 0x40

typedef struct bus_t bus_t;
typedef struct cartridge cartridge_t;

typedef unsigned char (*read_handler_t)(bus_t *bus, unsigned short addr);
typedef void (*write_handler_t)(bus_t *bus, unsigned short addr, unsigned char value);

struct bus_t
{
  cpu6502_t cpu;
  ppu2C02_t ppu;
  controller_t ctrl1;
  controller_t ctrl2;
  apu_t apu;
  unsigned char ram[RAM_SIZE];

   
  cartridge_t *cart;

   
  unsigned char *read_pages[NUM_PAGES];
  unsigned char *write_pages[NUM_PAGES];

   
  read_handler_t read_handlers[NUM_PAGES];
  write_handler_t write_handlers[NUM_PAGES];
};

void bus_init(bus_t *bus);
void bus_reset(bus_t *bus);

 
unsigned char default_read_handler(bus_t *bus, unsigned short addr);
void default_write_handler(bus_t *bus, unsigned short addr, unsigned char value);

void bus_build_tables(bus_t *bus);

void bus_write(bus_t *bus, unsigned short addr, unsigned char data);
unsigned char bus_read(bus_t *bus, unsigned short addr);

void bus_set_ppu_mirror(bus_t *bus, mirror_t mirror);
mirror_t bus_get_ppu_mirror(bus_t *bus);

void bus_connect_cartridge(bus_t *bus, cartridge_t *cart);

void bus_nmi(bus_t *bus);
void bus_irq(bus_t *bus);

#endif