#ifndef NES_H
#define NES_H

#include "bus.h"
#include "cartridge.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define NES_SCREEN_WIDTH SCREEN_WIDTH
#define NES_SCREEN_HEIGHT SCREEN_HEIGHT
#define NES_PALETTE_COLORS NES_PALETTE_SIZE
#define NES_FRAME_RATE_NTSC 60.0988
#define NES_FRAME_TIME_US 16639
#define NES_NUM_PLAYERS 2
#define NES_CPU_CYCLES_PER_FRAME 29781

#define NES_BUTTON_A 0x01
#define NES_BUTTON_B 0x02
#define NES_BUTTON_SELECT 0x04
#define NES_BUTTON_START 0x08
#define NES_BUTTON_UP 0x10
#define NES_BUTTON_DOWN 0x20
#define NES_BUTTON_LEFT 0x40
#define NES_BUTTON_RIGHT 0x80

  typedef void (*nes_video_callback_t)(const unsigned char *indices, unsigned int first_line,
                                       unsigned int lines);

  typedef struct nes
  {
    bus_t bus;
    cartridge_t *cart;
    int audio_enabled;
  } nes_t;

  void nes_init(nes_t *nes);
  int nes_load_rom(nes_t *nes, const char *path);
  int nes_load_rom_memory(nes_t *nes, const unsigned char *data, unsigned long size);
  void nes_unload_rom(nes_t *nes);
  void nes_reset(nes_t *nes);
  int nes_is_loaded(const nes_t *nes);

  void nes_run_frame(nes_t *nes);

  void nes_set_video_callback(nes_t *nes, nes_video_callback_t callback);
  const unsigned int *nes_palette_rgb(void);

  void nes_set_audio_enabled(nes_t *nes, int enabled);
  const signed short *nes_get_audio(nes_t *nes, unsigned int *count);

  const signed short *nes_audio_render(nes_t *nes, unsigned int cpu_cycles, unsigned int *count);

  void nes_set_buttons(nes_t *nes, int player, unsigned char buttons);
  unsigned char nes_get_buttons(const nes_t *nes, int player);

#ifdef __cplusplus
}
#endif

#endif
