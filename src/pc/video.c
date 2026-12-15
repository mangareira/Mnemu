#include <SDL.h>
#include <stdio.h>
#include <string.h>

#include "nes/nes.h"
#include "video.h"
#include "config.h"

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Texture *texture = NULL;

static unsigned int frame[NES_SCREEN_WIDTH * NES_SCREEN_HEIGHT];
static const unsigned int *palette = NULL;

int video_init(void)
{
  palette = nes_palette_rgb();
  video_clear();

  window = SDL_CreateWindow(WINDOW_TITLE,
                            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                            VIEW_W * WINDOW_SCALE, VIEW_H * WINDOW_SCALE,
                            SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
  if (!window)
  {
    printf("SDL_CreateWindow falhou: %s\n", SDL_GetError());
    return 0;
  }

  renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
  SDL_RenderSetLogicalSize(renderer, VIEW_W, VIEW_H);
  texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                              SDL_TEXTUREACCESS_STREAMING,
                              NES_SCREEN_WIDTH, NES_SCREEN_HEIGHT);
  return 1;
}

void video_clear(void)
{
  memset(frame, 0, sizeof(frame));
}

void video_on_band(const unsigned char *indices, unsigned int first_line, unsigned int lines)
{
  unsigned int *dst = &frame[first_line * NES_SCREEN_WIDTH];
  for (unsigned int i = 0; i < lines * NES_SCREEN_WIDTH; i++)
    dst[i] = PPU_PIXEL_ALPHA | palette[indices[i]];
}

void video_present(void)
{
  const SDL_Rect view = {VIEW_X, VIEW_Y, VIEW_W, VIEW_H};

  SDL_UpdateTexture(texture, NULL, frame, NES_SCREEN_WIDTH * (int)sizeof(frame[0]));
  SDL_RenderClear(renderer);
  SDL_RenderCopy(renderer, texture, &view, NULL);
  SDL_RenderPresent(renderer);
}

void video_shutdown(void)
{
  if (texture)
    SDL_DestroyTexture(texture);
  if (renderer)
    SDL_DestroyRenderer(renderer);
  if (window)
    SDL_DestroyWindow(window);
}
