#include <Arduino.h>

#include "nes.h"
#include "config.h"
#include "audio.h"
#include "display.h"
#include "frame_pacer.h"
#include "input.h"
#include "profiler.h"
#include "rom.h"

static nes_t nes;

static void halt(const char *msg)
{
  Serial.println(msg);
  for (;;)
    delay(1000);
}

void setup()
{
  Serial.setTxBufferSize(SERIAL_TX_BUFFER);
  Serial.begin(SERIAL_BAUD);

  input_init();
  display_init();

  nes_init(&nes);
  nes_set_video_callback(&nes, display_on_band);
  nes_set_audio_enabled(&nes, 0);
  if (!nes_load_rom_memory(&nes, rom_data(), rom_size()))
    halt("ROM invalida");

  audio_start(&nes);
  profiler_print_memory();
  frame_pacer_start();
}

void loop()
{
  nes_set_buttons(&nes, 0, input_read());

  const uint32_t t0 = micros();
  nes_run_frame(&nes);
  const uint32_t frame_us = micros() - t0;

  const bool late = frame_pacer_wait();
  profiler_end_frame(frame_us, late);
}
