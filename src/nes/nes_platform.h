// nes_platform.h
#ifndef NES_PLATFORM_H
#define NES_PLATFORM_H

#if defined(ESP_PLATFORM)
#include "esp_attr.h"
#define NES_HOT IRAM_ATTR      // funcao roda da RAM interna
#define NES_HOT_DATA DRAM_ATTR // tabela fica na RAM interna
#else
#define NES_HOT
#define NES_HOT_DATA
#endif

// [MUDANCA] medicao do nucleo 1 por partes (ligue com -DNES_CORE_PROFILE no
// build_flags do platformio.ini). Conta ciclos de clock da CPU do ESP32
// (registrador CCOUNT: 1 instrucao, quase nao atrapalha a medida).
#ifdef NES_CORE_PROFILE
#if defined(ESP_PLATFORM)
#include "esp_cpu.h"
#define NES_PROF_NOW() ((unsigned int)esp_cpu_get_cycle_count())
#else
#include <time.h>
static inline unsigned int nes_prof_now(void)
{
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (unsigned int)(t.tv_sec * 1000000000ull + t.tv_nsec); // no PC: nanossegundos
}
#define NES_PROF_NOW() nes_prof_now()
#endif

#ifdef __cplusplus
extern "C"
{
#endif
  extern unsigned int nes_prof_bg;      // ppu_render_background
  extern unsigned int nes_prof_sprites; // ppu_render_sprites
  extern unsigned int nes_prof_finish;  // ppu_increment_y + ppu_finish_scanline (inclui o callback de video)
#ifdef __cplusplus
}
#endif
#endif

#endif