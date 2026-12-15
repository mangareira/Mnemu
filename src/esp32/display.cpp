#include <Arduino.h>
#include <TFT_eSPI.h>

#include "display.h"
#include "config.h"
#include "nes.h"
#include "profiler.h"

struct video_slot_t
{
  unsigned char indices[VIEW_W * SCANLINES_PER_BUFFER];
  unsigned short first;
  unsigned short lines;
};

static TFT_eSPI tft;
static unsigned short palette565[NES_PALETTE_COLORS];
static unsigned short dma_buffer[VIDEO_DMA_BUFFERS][VIEW_W * SCANLINES_PER_BUFFER];
static int dma_index = 0;

static video_slot_t video_slots[VIDEO_SLOTS];
static QueueHandle_t free_slots;
static QueueHandle_t ready_slots;
static volatile bool display_ready = false;

static void build_palette565(void)
{
  const unsigned int *rgb = nes_palette_rgb();
  for (int i = 0; i < NES_PALETTE_COLORS; i++)
  {
    const unsigned long c = rgb[i];
    const unsigned short v = ((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F);
    palette565[i] = (unsigned short)((v >> 8) | (v << 8));
  }
}

static void convert_slot(const video_slot_t *slot, unsigned short *out)
{
  const unsigned int count = (unsigned int)slot->lines * VIEW_W;
  for (unsigned int i = 0; i < count; i++)
    out[i] = palette565[slot->indices[i]];
}

static void push_band(unsigned short *pixels, unsigned int first, unsigned int lines)
{
  const unsigned long t_wait = PROFILE_NOW();
  tft.dmaWait();
  PROFILE_ADD(g_profile.dma_wait, PROFILE_NOW() - t_wait);

  tft.setAddrWindow(VIEW_LCD_X, VIEW_LCD_Y + first, VIEW_W, lines);
  tft.pushPixelsDMA(pixels, VIEW_W * lines);
}

static void display_task(void *param)
{
  (void)param;

  tft.init();
  tft.setRotation(LCD_ROTATION);
  tft.fillScreen(TFT_BLACK);
  tft.initDMA();
  tft.startWrite();
  display_ready = true;

  for (;;)
  {
    unsigned char slot_id;
    xQueueReceive(ready_slots, &slot_id, portMAX_DELAY);

    const unsigned long t0 = PROFILE_NOW();
    const video_slot_t *slot = &video_slots[slot_id];
    const unsigned int first = slot->first;
    const unsigned int lines = slot->lines;
    unsigned short *out = dma_buffer[dma_index];

    convert_slot(slot, out);
    xQueueSend(free_slots, &slot_id, portMAX_DELAY);
    push_band(out, first, lines);
    dma_index = (dma_index + 1) % VIDEO_DMA_BUFFERS;

    PROFILE_ADD(g_profile.video, PROFILE_NOW() - t0);
  }
}

void display_init(void)
{
  build_palette565();

  free_slots = xQueueCreate(VIDEO_SLOTS, sizeof(unsigned char));
  ready_slots = xQueueCreate(VIDEO_SLOTS, sizeof(unsigned char));
  for (unsigned char i = 0; i < VIDEO_SLOTS; i++)
    xQueueSend(free_slots, &i, 0);

  xTaskCreatePinnedToCore(display_task, "video", VIDEO_TASK_STACK, NULL,
                          VIDEO_TASK_PRIORITY, NULL, VIDEO_TASK_CORE);
  while (!display_ready)
    delay(1);
}

void IRAM_ATTR display_on_band(const unsigned char *indices, unsigned int first_line, unsigned int lines)
{
  const unsigned long t0 = PROFILE_NOW();
  unsigned char slot_id = 0;
  video_slot_t *slot = NULL;
  unsigned int out_lines = 0;

  for (unsigned int l = 0; l < lines; l++)
  {
    const unsigned int y = first_line + l;
    if (y < VIEW_Y0 || y >= VIEW_Y0 + VIEW_H)
      continue;

    if (slot == NULL)
    {
      xQueueReceive(free_slots, &slot_id, portMAX_DELAY);
      slot = &video_slots[slot_id];
      slot->first = (unsigned short)(y - VIEW_Y0);
    }

    memcpy(slot->indices + out_lines * VIEW_W,
           indices + l * PPU_SCANLINE_SIZE + VIEW_X0, VIEW_W);
    out_lines++;
  }

  if (slot != NULL)
  {
    slot->lines = (unsigned short)out_lines;
    xQueueSend(ready_slots, &slot_id, portMAX_DELAY);
  }

  PROFILE_ADD(g_profile.band, PROFILE_NOW() - t0);
}
