#include <Arduino.h>

#include "profiler.h"
#include "config.h"
#include "nes_platform.h"

profile_counters_t g_profile = {};

static unsigned long report_t0 = 0;
static int report_frames = 0;
static unsigned long late_frames = 0;
static unsigned long worst_frame = 0;

void profiler_print_memory(void)
{
  Serial.printf("RAM livre: %u  maior bloco: %u\n",
                ESP.getFreeHeap(), heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
}

static void print_core_profile(void)
{
#ifdef NES_CORE_PROFILE
  const float frames = (float)PROFILE_REPORT_FRAMES;
  const float cycles_per_ms = (float)ESP.getCpuFreqMHz() * 1000.0f * frames;
  const float band = g_profile.band / (1000.0f * frames);
  const float bg = nes_prof_bg / cycles_per_ms;
  const float spr = nes_prof_sprites / cycles_per_ms;
  const float fin = nes_prof_finish / cycles_per_ms - band;
  const float cpu = g_profile.frame / (1000.0f * frames) - band - bg - spr - fin;
  Serial.printf("   nucleo 1: CPU 6502 %.2f ms | PPU fundo %.2f ms | PPU sprites %.2f ms | PPU fim de linha %.2f ms\n",
                cpu, bg, spr, fin);
  nes_prof_bg = nes_prof_sprites = nes_prof_finish = 0;
#endif
}

void profiler_end_frame(unsigned long frame_us, char late)
{
  if (report_frames == 0 && report_t0 == 0)
    report_t0 = micros();

  g_profile.frame += frame_us;
  if (frame_us > worst_frame)
    worst_frame = frame_us;
  if (late)
    late_frames++;

  if (++report_frames < PROFILE_REPORT_FRAMES)
    return;

  const unsigned long now = micros();
  const float frames = (float)PROFILE_REPORT_FRAMES;
  const float fps = frames * 1.0e6f / (float)(now - report_t0);

#ifdef NES_PROFILE
  const float ms = 1000.0f * frames;
  Serial.printf("%.1f fps | quadro %.2f ms (pior %.2f, atrasados %u) | emulador %.2f ms | copia faixa %.2f ms | video (nucleo 0) %.2f ms (espera SPI %.2f) | APU (nucleo 0) %.2f ms\n",
                fps,
                g_profile.frame / ms, worst_frame / 1000.0f, (unsigned)late_frames,
                (g_profile.frame - g_profile.band) / ms, g_profile.band / ms,
                g_profile.video / ms, g_profile.dma_wait / ms, g_profile.audio / ms);
  print_core_profile();
#else
  Serial.printf("%.1f fps\n", fps);
#endif

  g_profile.frame = 0;
  g_profile.band = 0;
  g_profile.video = 0;
  g_profile.dma_wait = 0;
  g_profile.audio = 0;
  late_frames = 0;
  worst_frame = 0;
  report_frames = 0;
  report_t0 = now;
}
