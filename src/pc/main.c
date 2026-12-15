#include <SDL.h>
#include <stdio.h>

#include "nes/nes.h"
#include "config.h"
#include "audio.h"
#include "input.h"
#include "video.h"

static nes_t nes;

int main(int argc, char *argv[])
{
  const char *rom_path = (argc > 1) ? argv[1] : ROM_PATH;

  nes_init(&nes);
  nes_set_video_callback(&nes, video_on_band);
  if (!nes_load_rom(&nes, rom_path))
  {
    printf("ROM invalida: %s\n", rom_path);
    return 1;
  }

  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0)
  {
    printf("SDL_Init falhou: %s\n", SDL_GetError());
    return 1;
  }

  audio_init();
  if (!video_init())
  {
    SDL_Quit();
    return 1;
  }

  SDL_EventState(SDL_DROPFILE, SDL_ENABLE);

  while (input_poll(&nes, &rom_path))
  {
    nes_run_frame(&nes);

    unsigned int sample_count = 0;
    const signed short *samples = nes_get_audio(&nes, &sample_count);
    audio_push(samples, sample_count);

    video_present();
    audio_sync();
  }

  video_shutdown();
  SDL_Quit();
  nes_unload_rom(&nes);
  return 0;
}
