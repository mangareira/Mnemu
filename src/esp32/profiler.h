#ifndef ESP32_PROFILER_H
#define ESP32_PROFILER_H

#ifdef NES_PROFILE
#define PROFILE_ADD(counter, value) ((counter) += (value))
#define PROFILE_NOW() micros()
#else
#define PROFILE_ADD(counter, value) ((void)(value))
#define PROFILE_NOW() 0u
#endif

struct profile_counters_t
{
  volatile unsigned int frame;
  volatile unsigned int band;
  volatile unsigned int video;
  volatile unsigned int dma_wait;
  volatile unsigned int audio;
};

extern profile_counters_t g_profile;

void profiler_print_memory(void);
void profiler_end_frame(unsigned long frame_us, char late);

#endif
