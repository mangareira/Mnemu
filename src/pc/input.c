#include <SDL.h>
#include <stdio.h>

#include "input.h"
#include "video.h"

static unsigned char key_to_button(SDL_Keycode key)
{
  switch (key)
  {
  case SDLK_x:
    return NES_BUTTON_A;
  case SDLK_z:
    return NES_BUTTON_B;
  case SDLK_RSHIFT:
    return NES_BUTTON_SELECT;
  case SDLK_RETURN:
    return NES_BUTTON_START;
  case SDLK_UP:
    return NES_BUTTON_UP;
  case SDLK_DOWN:
    return NES_BUTTON_DOWN;
  case SDLK_LEFT:
    return NES_BUTTON_LEFT;
  case SDLK_RIGHT:
    return NES_BUTTON_RIGHT;
  default:
    return 0;
  }
}

static void handle_key(nes_t *nes, const SDL_KeyboardEvent *key, bool pressed)
{
  const unsigned char mask = key_to_button(key->keysym.sym);

  if (mask)
  {
    unsigned char buttons = nes_get_buttons(nes, 0);
    buttons = pressed ? (unsigned char)(buttons | mask) : (unsigned char)(buttons & ~mask);
    nes_set_buttons(nes, 0, buttons);
  }
  else if (pressed && key->keysym.sym == SDLK_F1)
  {
    nes_reset(nes);
  }
}

static void handle_drop(nes_t *nes, char *file, const char **rom_path)
{
  if (nes_load_rom(nes, file))
  {
    printf("Jogo: %s\n", file);
    video_clear();
    *rom_path = SDL_strdup(file);
  }
  else
  {
    printf("ROM invalida: %s\n", file);
    nes_load_rom(nes, *rom_path);
  }
  SDL_free(file);
}

bool input_poll(nes_t *nes, const char **rom_path)
{
  SDL_Event event;

  while (SDL_PollEvent(&event))
  {
    switch (event.type)
    {
    case SDL_QUIT:
      return false;
    case SDL_DROPFILE:
      handle_drop(nes, event.drop.file, rom_path);
      break;
    case SDL_KEYDOWN:
    case SDL_KEYUP:
      if (!event.key.repeat)
        handle_key(nes, &event.key, event.type == SDL_KEYDOWN);
      break;
    default:
      break;
    }
  }
  return true;
}
