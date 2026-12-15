 
#ifndef NES_PLATFORM_H
#define NES_PLATFORM_H

#if defined(ESP_PLATFORM)
#include "esp_attr.h"
#define NES_HOT IRAM_ATTR       
#define NES_HOT_DATA DRAM_ATTR  
#else
#define NES_HOT
#define NES_HOT_DATA
#endif

 
 
 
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
  return (unsigned int)(t.tv_sec * 1000000000ull + t.tv_nsec);  
}
#define NES_PROF_NOW() nes_prof_now()
#endif

#ifdef __cplusplus
extern "C"
{
#endif
  extern unsigned int nes_prof_bg;       
  extern unsigned int nes_prof_sprites;  
  extern unsigned int nes_prof_finish;   
#ifdef __cplusplus
}
#endif
#endif

#endif