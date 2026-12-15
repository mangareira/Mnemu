#include "nes.h"

#include <string.h>

void nes_init(nes_t *nes)
{
  memset(nes, 0, sizeof(*nes));
  bus_init(&nes->bus);
  ppu_init(&nes->bus.ppu);
  nes->cart = NULL;
  nes->audio_enabled = 1;
}

void nes_unload_rom(nes_t *nes)
{
  if (nes->cart)
  {
    cartridge_destroy(nes->cart);
    nes->cart = NULL;
  }
}

static int nes_attach_cartridge(nes_t *nes, cartridge_t *cart)
{
  if (!cart)
    return 0;
  if (!cartridge_is_valid(cart))
  {
    cartridge_destroy(cart);
    return 0;
  }

  nes->cart = cart;
  bus_connect_cartridge(&nes->bus, cart);
  ppu_connect_cartridge(&nes->bus.ppu, cart);

  nes_reset(nes);
  return 1;
}

int nes_load_rom(nes_t *nes, const char *path)
{
  nes_unload_rom(nes);
  return nes_attach_cartridge(nes, cartridge_init(path));
}

int nes_load_rom_memory(nes_t *nes, const unsigned char *data, unsigned long size)
{
  nes_unload_rom(nes);
  return nes_attach_cartridge(nes, cartridge_init_memory(data, size));
}

void nes_reset(nes_t *nes)
{
  if (!nes->cart)
    return;
  bus_reset(&nes->bus);
  cpu6502_reset(&nes->bus.cpu);
}

int nes_is_loaded(const nes_t *nes)
{
  return nes->cart != NULL;
}

void nes_run_frame(nes_t *nes)
{
  if (!nes->cart)
    return;

  unsigned int start = nes->bus.cpu.cycles;
  cpu6502_clock_frame(&nes->bus.cpu);
  unsigned int frame_cycles = nes->bus.cpu.cycles - start;

  if (nes->audio_enabled)
  {
    nes->bus.apu.buffer_index = 0;
    apu_clock(&nes->bus.apu, (int)frame_cycles);
  }
}

void nes_set_video_callback(nes_t *nes, nes_video_callback_t callback)
{
  nes->bus.ppu.draw_callback = callback;
}

const unsigned int *nes_palette_rgb(void)
{
  return ppu_palette_rgb_table();
}

void nes_set_audio_enabled(nes_t *nes, int enabled)
{
  nes->audio_enabled = enabled ? 1 : 0;
}

const signed short *nes_audio_render(nes_t *nes, unsigned int cpu_cycles, unsigned int *count)
{
  nes->bus.apu.buffer_index = 0;
  apu_clock(&nes->bus.apu, (int)cpu_cycles);
  if (count)
    *count = nes->bus.apu.buffer_index;
  return nes->bus.apu.sample_buffer;
}

const signed short *nes_get_audio(nes_t *nes, unsigned int *count)
{
  if (count)
    *count = nes->bus.apu.buffer_index;
  return nes->bus.apu.sample_buffer;
}

void nes_set_buttons(nes_t *nes, int player, unsigned char buttons)
{
  if (player == 0)
    nes->bus.ctrl1.buttons = buttons;
  else if (player == 1)
    nes->bus.ctrl2.buttons = buttons;
}

unsigned char nes_get_buttons(const nes_t *nes, int player)
{
  if (player == 0)
    return nes->bus.ctrl1.buttons;
  if (player == 1)
    return nes->bus.ctrl2.buttons;
  return 0;
}