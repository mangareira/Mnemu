#include <Arduino.h>
#include "driver/i2s.h"

#include "audio.h"
#include "config.h"
#include "profiler.h"

static nes_t *audio_nes = NULL;
static unsigned short audio_out[AUDIO_MAX_SAMPLES * 2];

static void i2s_dac_init(void)
{
  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_DAC_BUILT_IN);
  cfg.sample_rate = AUDIO_SAMPLE_RATE;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_ONLY_RIGHT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_MSB;
  cfg.intr_alloc_flags = 0;
  cfg.dma_desc_num = AUDIO_DMA_BUF_COUNT;
  cfg.dma_frame_num = AUDIO_DMA_BUF_LEN;
  cfg.use_apll = false;
  cfg.tx_desc_auto_clear = true;

  i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);
  i2s_set_dac_mode(I2S_DAC_CHANNEL_RIGHT_EN);
}

static unsigned short to_dac(signed short sample)
{
  int v = (sample * AUDIO_VOLUME) >> 8;
  if (v > 127)
    v = 127;
  if (v < -128)
    v = -128;
  return (unsigned short)(((v + AUDIO_DAC_CENTER) & 0xFF) << 8);
}

static void audio_task(void *param)
{
  (void)param;
  i2s_dac_init();

  for (;;)
  {
    const uint32_t t0 = PROFILE_NOW();
    unsigned int count = 0;
    const signed short *samples = nes_audio_render(audio_nes, NES_CPU_CYCLES_PER_FRAME, &count);
    if (count > AUDIO_MAX_SAMPLES)
      count = AUDIO_MAX_SAMPLES;

    for (unsigned int i = 0; i < count; i++)
    {
      const unsigned short v = to_dac(samples[i]);
      audio_out[2 * i] = v;
      audio_out[2 * i + 1] = v;
    }
    PROFILE_ADD(g_profile.audio, PROFILE_NOW() - t0);

    size_t written;
    i2s_write(I2S_NUM_0, audio_out, count * 2 * sizeof(unsigned short), &written, portMAX_DELAY);
  }
}

void audio_start(nes_t *nes)
{
  audio_nes = nes;
  xTaskCreatePinnedToCore(audio_task, "audio", AUDIO_TASK_STACK, NULL,
                          AUDIO_TASK_PRIORITY, NULL, AUDIO_TASK_CORE);
}
