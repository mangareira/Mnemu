#include <SDL.h>
#include <stdio.h>

#include "audio.h"
#include "config.h"

static SDL_AudioDeviceID device = 0;
static short ring[AUDIO_RING_SAMPLES];
static volatile unsigned int ring_read = 0;
static volatile unsigned int ring_write = 0;
static volatile unsigned int ring_count = 0;
static int started = 0;

static void audio_callback(void *userdata, unsigned char *stream, int len)
{
  short *out = (short *)stream;
  const unsigned int requested = (unsigned int)(len / (int)sizeof(short));
  unsigned int written = 0;

  (void)userdata;

  while (written < requested && ring_count > 0)
  {
    out[written++] = ring[ring_read];
    ring_read = (ring_read + 1) & AUDIO_RING_MASK;
    ring_count--;
  }

  while (written < requested)
    out[written++] = 0;
}

int audio_init(void)
{
  SDL_AudioSpec want, have;

  SDL_zero(want);
  want.freq = AUDIO_SAMPLE_RATE;
  want.format = AUDIO_S16SYS;
  want.channels = 1;
  want.samples = AUDIO_CALLBACK_SAMPLES;
  want.callback = audio_callback;

  device = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
  if (device == 0)
  {
    printf("[AUDIO] SDL_OpenAudioDevice falhou: %s\n", SDL_GetError());
    return 0;
  }

  printf("[AUDIO] aberto: %d Hz, %d canal(is), %d amostras/callback\n",
         have.freq, have.channels, have.samples);
  return 1;
}

void audio_push(const signed short *samples, unsigned int count)
{
  if (device == 0 || count == 0)
    return;

  SDL_LockAudioDevice(device);
  for (unsigned int i = 0; i < count && ring_count < AUDIO_RING_SAMPLES; i++)
  {
    ring[ring_write] = samples[i];
    ring_write = (ring_write + 1) & AUDIO_RING_MASK;
    ring_count++;
  }
  SDL_UnlockAudioDevice(device);

  if (!started && ring_count >= AUDIO_START_SAMPLES)
  {
    SDL_PauseAudioDevice(device, 0);
    started = 1;
  }
}

void audio_sync(void)
{
  int waited = 0;
  while (ring_count > AUDIO_TARGET_SAMPLES && waited < AUDIO_MAX_WAIT_MS)
  {
    SDL_Delay(1);
    waited++;
  }
}
