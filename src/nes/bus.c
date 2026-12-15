#include "bus.h"
#include "cartridge.h"
#include "controller.h"
#include "apu.h"
#include "nes_platform.h"

unsigned char default_read_handler(bus_t *bus, unsigned short addr)
{
  (void)bus;
  (void)addr;
  return 0x00;
}

void default_write_handler(bus_t *bus, unsigned short addr, unsigned char value)
{
  (void)bus;
  (void)addr;
  (void)value;
}

unsigned char ppu_bus_read_handler(bus_t *bus, unsigned short addr)
{
  return ppu_cpu_read(&bus->ppu, addr & PPU_REG_SELECT_MASK);
}

void ppu_bus_write_handler(bus_t *bus, unsigned short addr, unsigned char data)
{
  ppu_cpu_write(&bus->ppu, addr & PPU_REG_SELECT_MASK, data);
}

static void bus_apu_io_write_handler(bus_t *bus, unsigned short addr, unsigned char data)
{
  if (addr <= APU_ADDR_DMC_SAMPLE_LENGTH || addr == APU_ADDR_STATUS || addr == APU_ADDR_FRAME_COUNTER)
  {
    apu_cpu_write(&bus->apu, addr, data);
    return;
  }
  if (addr == APU_ADDR_OAM_DMA)
  {
    cpu_OAM_DMA(&bus->cpu, data);
    return;
  }
  else if (addr == CTRL_REG_STROBE)
  {
    controller_write(&bus->ctrl1, data);
    controller_write(&bus->ctrl2, data);
  }
}

static unsigned char bus_apu_io_read_handler(bus_t *bus, unsigned short addr)
{
  switch (addr)
  {
  case APU_ADDR_STATUS:
    return apu_read_status(&bus->apu);
  case CTRL_REG_STROBE:
    return controller_read(&bus->ctrl1);
  case CTRL_REG_P2_READ:
    return controller_read(&bus->ctrl2);
  default:
    return 0;
  }
}

void bus_build_tables(bus_t *bus)
{
   
  for (int p = 0; p < NUM_PAGES; p++)
  {
    bus->read_pages[p] = NULL;
    bus->write_pages[p] = NULL;
    bus->read_handlers[p] = default_read_handler;
    bus->write_handlers[p] = default_write_handler;
  }

   
  for (int p = BUS_RAM_START_PAGE; p <= BUS_RAM_END_PAGE; p++)
  {
    unsigned char *base = &bus->ram[(p % BUS_RAM_MIRROR_PAGES) * PAGE_SIZE];
    bus->read_pages[p] = base;
    bus->write_pages[p] = base;
  }

   
  for (int p = BUS_PPU_REG_START_PAGE; p <= BUS_PPU_REG_END_PAGE; p++)
  {
    bus->read_handlers[p] = ppu_bus_read_handler;
    bus->write_handlers[p] = ppu_bus_write_handler;
  }

  bus->write_handlers[BUS_APU_IO_PAGE] = bus_apu_io_write_handler;
  bus->read_handlers[BUS_APU_IO_PAGE] = bus_apu_io_read_handler;
}

NES_HOT void bus_write(bus_t *bus, unsigned short addr, unsigned char data)
{
  unsigned short page_index = addr >> BUS_PAGE_SHIFT;
  unsigned char *page = bus->write_pages[page_index];
  if (page)
  {
    page[addr & BUS_PAGE_OFFSET_MASK] = data;
    return;
  }
  bus->write_handlers[page_index](bus, addr, data);
}

NES_HOT unsigned char bus_read(bus_t *bus, unsigned short addr)
{
  unsigned short page_index = addr >> BUS_PAGE_SHIFT;
  unsigned char *page = bus->read_pages[page_index];
  return page ? page[addr & BUS_PAGE_OFFSET_MASK]
              : bus->read_handlers[page_index](bus, addr);
}

void bus_set_ppu_mirror(bus_t *bus, mirror_t mirror)
{
  ppu_set_mirror(&bus->ppu, mirror);
}

mirror_t bus_get_ppu_mirror(bus_t *bus)
{
  return ppu_get_mirror(&bus->ppu);
}

void bus_connect_cartridge(bus_t *bus, cartridge_t *cart)
{
  bus->cart = cart;
  cart->bus = bus;
  ppu_connect_cartridge(&bus->ppu, cart);
}

void bus_nmi(bus_t *bus)
{
  cpu_nmi(&bus->cpu);
}

void bus_irq(bus_t *bus)
{
  cpu6502_irq(&bus->cpu);
}

void bus_init(bus_t *bus)
{
  memset(bus->ram, 0, sizeof(bus->ram));
  bus->apu.bus = bus;
  apu_init(&bus->apu);

  cpu6502_init(&bus->cpu);
  controller_init(&bus->ctrl1);
  controller_init(&bus->ctrl2);

  cpu_connect_bus(&bus->cpu, bus);
  ppu_connect_bus(&bus->ppu, bus);
}

void bus_reset(bus_t *bus)
{
  memset(bus->ram, 0, sizeof(bus->ram));
  bus_build_tables(bus);
  cartridge_reset(bus->cart);
  cartridge_map_pages(bus->cart, bus);
  bus_set_ppu_mirror(bus, bus->cart->mirror);
  ppu_build_page_tables(&bus->ppu);
  cartridge_map_ppu_pages(bus->cart, &bus->ppu);
  ppu_reset(&bus->ppu);
  bus->ppu.ppu_status.vblank = 1;
}
