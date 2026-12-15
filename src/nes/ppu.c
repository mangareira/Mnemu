#include "ppu.h"
#include "cartridge.h"
#include "bus.h"
#include "nes_platform.h"
#include <string.h>

#define READ_PALETTE(x)                                                                          \
  (ppu->palette_table[((x) & PALETTE_MASK) ^                                                     \
                      ((((x) & PPU_PALETTE_MIRROR_CHECK_MASK) == PPU_PALETTE_MIRROR_CHECK_VALUE) \
                           ? PPU_PALETTE_MIRROR_OFFSET                                           \
                           : 0x00)])

static const unsigned char palette_mirror[PPU_PALETTE_SIZE] NES_HOT_DATA = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x00, 0x11, 0x12, 0x13, 0x04, 0x15, 0x16, 0x17,
    0x08, 0x19, 0x1A, 0x1B, 0x0C, 0x1D, 0x1E, 0x1F};

static const unsigned char mirroring_table[4][4] = {
    [MIRROR_HORIZONTAL] = {0, 0, 1, 1},
    [MIRROR_VERTICAL] = {0, 1, 0, 1},
    [MIRROR_ONESCREEN_LO] = {0, 0, 0, 0},
    [MIRROR_ONESCREEN_HI] = {1, 1, 1, 1}};
static const unsigned char empty_tile[PPU_TILE_BYTES] = {0};

static const unsigned char pixel_shift[PPU_TILE_SIZE] NES_HOT_DATA = {14, 6, 12, 4, 10, 2, 8, 0};
static const unsigned char pixel_metadata[PPU_PALETTE_COLORS] NES_HOT_DATA = {
    PPU_META_TRANSPARENT, PPU_META_OPAQUE, PPU_META_OPAQUE, PPU_META_OPAQUE};

static const unsigned int nes_palette[NES_PALETTE_SIZE] NES_HOT_DATA = {
    0x7C7C7C, 0x0000FC, 0x0000BC, 0x4428BC, 0x940084, 0xA80020, 0xA81000, 0x881400,
    0x503000, 0x007800, 0x006800, 0x005800, 0x004058, 0x000000, 0x000000, 0x000000,
    0xBCBCBC, 0x0078F8, 0x0058F8, 0x6844FC, 0xD800CC, 0xE40058, 0xF83800, 0xE45C10,
    0xAC7C00, 0x00B800, 0x00A800, 0x00A844, 0x008888, 0x000000, 0x000000, 0x000000,
    0xF8F8F8, 0x3CBCFC, 0x6888FC, 0x9878F8, 0xF878F8, 0xF85898, 0xF87858, 0xFCA044,
    0xF8B800, 0xB8F818, 0x58D854, 0x58F898, 0x00E8D8, 0x787878, 0x000000, 0x000000,
    0xFCFCFC, 0xA4E4FC, 0xB8B8F8, 0xD8B8F8, 0xF8B8F8, 0xF8A4C0, 0xF0D0B0, 0xFCE0A8,
    0xF8D878, 0xD8F878, 0xB8F8B8, 0xB8F8D8, 0x00FCFC, 0xF8D8F8, 0x000000, 0x000000};

void ppu_init(ppu2C02_t *ppu)
{
  ppu->ppu_ctrl.reg = 0x00;
  ppu->ppu_mask.reg = 0x00;
  ppu->ppu_status.reg = 0x00;
  ppu->v.reg = 0x00;
  ppu->t.reg = 0x00;
  ppu->x = 0x00;
  ppu->w = 0x00;
  ppu->scanline_counter = 0;

  memset(ppu->sprite, 0, sizeof(ppu->sprite));
  memset(ppu->palette_table, 0, sizeof(ppu->palette_table));
  memset(ppu->nametable, 0, sizeof(ppu->nametable));
  memset(ppu->ptr_nametable, 0, sizeof(ppu->ptr_nametable));
  memset(ppu->scanline_buffer, 0, sizeof(ppu->scanline_buffer));
  memset(ppu->scanline_metadata, 0, sizeof(ppu->scanline_metadata));
  memset(ppu->band_buffer, 0, sizeof(ppu->band_buffer));
  ppu->ptr_sprite = (unsigned char *)ppu->sprite;
  ppu->ptr_buffer = ppu->scanline_buffer;
  ppu->ptr_scanline_meta = ppu->scanline_metadata;
  ppu->draw_callback = NULL;
}

void ppu_reset(ppu2C02_t *ppu)
{
  ppu->ppu_ctrl.reg = 0x00;
  ppu->ppu_mask.reg = 0x00;
  ppu->ppu_status.reg = 0x00;
  ppu->v.reg = 0x00;
  ppu->t.reg = 0x00;
  ppu->x = 0x00;
  ppu->w = 0x00;
  ppu->OAM_addr = 0x00;
  ppu->OAM_data = 0x00;
  ppu->PPUDATA_buffer = 0x00;
}

void ppu_connect_bus(ppu2C02_t *ppu, bus_t *bus)
{
  ppu->bus = bus;
}

void ppu_connect_cartridge(ppu2C02_t *ppu, cartridge_t *cart)
{
  ppu->cart = cart;
}

unsigned char default_ppu_read_handler(ppu2C02_t *ppu, unsigned short addr)
{
  (void)ppu;
  (void)addr;
  return 0x00;
}
void default_ppu_write_handler(ppu2C02_t *ppu, unsigned short addr, unsigned char data)
{
  (void)ppu;
  (void)addr;
  (void)data;
}

unsigned char ppu_palette_read_handler(ppu2C02_t *ppu, unsigned short addr)
{
  addr = palette_mirror[addr & PALETTE_MASK];
  return ppu->palette_table[addr] & (ppu->ppu_mask.greyscale ? PALETTE_GRAY_MASK : PALETTE_COLOR_MASK);
}

void ppu_palette_write_handler(ppu2C02_t *ppu, unsigned short addr, unsigned char data)
{
  addr = palette_mirror[addr & PALETTE_MASK];
  ppu->palette_table[addr] = data & PALETTE_COLOR_MASK;
}

void ppu_build_page_tables(ppu2C02_t *ppu)
{
  for (int p = 0; p <= PPU_END_PAGE; p++)
  {
    ppu->ppu_read_pages[p] = 0;
    ppu->ppu_write_pages[p] = 0;
    ppu->ppu_read_handlers[p] = default_ppu_read_handler;
    ppu->ppu_write_handlers[p] = default_ppu_write_handler;
  }

  ppu_remap_nametable_pages(ppu);

  ppu->ppu_read_pages[PPU_END_PAGE] = 0;
  ppu->ppu_write_pages[PPU_END_PAGE] = 0;

  ppu->ppu_read_handlers[PPU_END_PAGE] = ppu_palette_read_handler;
  ppu->ppu_write_handlers[PPU_END_PAGE] = ppu_palette_write_handler;
}

void ppu_remap_nametable_pages(ppu2C02_t *ppu)
{
  for (int p = PPU_NAMETABLE_START_PAGE; p <= PPU_NAMETABLE_END_PAGE; p++)
  {
    ppu->ppu_read_pages[p] = ppu->ptr_nametable[((p >> NAMETABLE_QUADRANT_SHIFT) & NAMETABLE_QUADRANT_MASK)] + ((p & NAMETABLE_QUADRANT_MASK) * PAGE_SIZE);
    ppu->ppu_write_pages[p] = ppu->ptr_nametable[((p >> NAMETABLE_QUADRANT_SHIFT) & NAMETABLE_QUADRANT_MASK)] + ((p & NAMETABLE_QUADRANT_MASK) * PAGE_SIZE);
  }
}

void ppu_write(ppu2C02_t *ppu, unsigned short addr, unsigned char data)
{
  addr &= PPU_ADDR_MASK_16_BIT;
  unsigned char *page = ppu->ppu_write_pages[addr >> PAGE_SHIFT];
  if (page)
  {
    page[addr & PAGE_OFFSET_MASK] = data;
    return;
  }
  ppu->ppu_write_handlers[addr >> PAGE_SHIFT](ppu, addr, data);
}

unsigned char ppu_read(ppu2C02_t *ppu, unsigned short addr)
{
  addr &= PPU_ADDR_MASK_16_BIT;
  unsigned char *page = ppu->ppu_read_pages[addr >> PAGE_SHIFT];
  if (page)
  {
    return page[addr & PAGE_OFFSET_MASK];
  }
  return ppu->ppu_read_handlers[addr >> PAGE_SHIFT](ppu, addr);
}

NES_HOT unsigned char *ppu_read_ptr(ppu2C02_t *ppu, unsigned short addr)
{
  addr &= PPU_ADDR_MASK_16_BIT;
  unsigned char *p = ppu->ppu_read_pages[addr >> PAGE_SHIFT];
  if (p)
  {
    return p + (addr & PAGE_OFFSET_MASK);
  }
  return NULL;
}

const unsigned int *ppu_palette_rgb_table(void)
{
  return nes_palette;
}

NES_HOT void ppu_render_background(ppu2C02_t *ppu)
{
  if (!ppu->ppu_mask.enable_background)
  {
    unsigned char bg_color = ppu->palette_table[0];
    memset(ppu->scanline_buffer, bg_color, PPU_BUFFER_SIZE);
    memset(ppu->scanline_metadata, PPU_META_TRANSPARENT, PPU_BUFFER_SIZE);
    ppu->ptr_buffer = ppu->scanline_buffer + ppu->x;
    ppu->ptr_scanline_meta = ppu->scanline_metadata + ppu->x;
    return;
  }

  unsigned char x_tile, y_tile, tile_index, nametable_index, bg_color;
  unsigned char attribute_byte, attribute_shift, attribute;
  unsigned short offset, nametable_byte_base, attribute_byte_base;
  const unsigned char *ptr_pattern_tile;
  unsigned char *ptr_attribute;
  unsigned char *ptr_tile;

  bg_color = ppu->palette_table[0];

  unsigned char *out = ppu->scanline_buffer;
  unsigned char *meta = ppu->scanline_metadata;
  unsigned char tile_palette[PPU_PALETTE_COLORS];
  x_tile = ppu->v.coarse_x;
  y_tile = ppu->v.coarse_y;
  offset = (ppu->ppu_ctrl.background_pattern_tab_addr ? PPU_PATTERN_TABLE_HIGH : PPU_PATTERN_TABLE_LOW) + ppu->v.fine_y;
  nametable_index = (ppu->v.reg >> PPU_NAMETABLE_SELECT_SHIFT) & NAMETABLE_QUADRANT_MASK;

  nametable_byte_base = ppu->v.reg & PPU_NAMETABLE_ROW_MASK;
  ptr_tile = &ppu->ptr_nametable[nametable_index][nametable_byte_base + x_tile];

  attribute_byte_base = PPU_ATTRIBUTE_BASE + ((y_tile & PPU_ATTRIBUTE_ROW_MASK) << PPU_ATTRIBUTE_Y_SHIFT);
  ptr_attribute = &ppu->ptr_nametable[nametable_index][attribute_byte_base + (x_tile >> PPU_ATTRIBUTE_COL_SHIFT)];
  attribute_byte = *ptr_attribute++;
  attribute_shift = ((y_tile & PPU_ATTRIBUTE_QUADRANT_MASK) << PPU_ATTRIBUTE_Y_SHIFT) +
                    (x_tile & PPU_ATTRIBUTE_QUADRANT_MASK);
  attribute = ((attribute_byte >> attribute_shift) & PPU_ATTRIBUTE_PALETTE_MASK) << PPU_PALETTE_SHIFT;

  tile_palette[0] = bg_color;
  for (int t = 1; t < PPU_PALETTE_COLORS; t++)
    tile_palette[t] = READ_PALETTE(attribute + t);

  for (int tile = 0; tile < PPU_SCANLINE_TILES; tile++)
  {
    tile_index = *ptr_tile++;
    ptr_pattern_tile = ppu_read_ptr(ppu, offset + (tile_index << PPU_TILE_BYTES_SHIFT));
    if (!ptr_pattern_tile)
      ptr_pattern_tile = empty_tile;

    unsigned short pattern =
        ((ptr_pattern_tile[PPU_TILE_SIZE] & PPU_BITPLANE_HIGH_MASK) << PPU_PATTERN_SHIFT_PLANE1_HIGH) |
        ((ptr_pattern_tile[PPU_TILE_SIZE] & PPU_BITPLANE_LOW_MASK) << PPU_PATTERN_SHIFT_PLANE1_LOW) |
        ((ptr_pattern_tile[0] & PPU_BITPLANE_HIGH_MASK) << PPU_PATTERN_SHIFT_PLANE0_HIGH) |
        (ptr_pattern_tile[0] & PPU_BITPLANE_LOW_MASK);
    for (int i = 0; i < PPU_TILE_SIZE; i++)
    {
      unsigned char pixel = (pattern >> pixel_shift[i]) & PPU_PATTERN_PIXEL_MASK;
      *out++ = tile_palette[pixel];
      *meta++ = pixel_metadata[pixel];
    }

    x_tile++;
    if ((x_tile & PPU_ATTRIBUTE_HALF_BLOCK_MASK) == 0)
    {
      if ((x_tile & PPU_ATTRIBUTE_BLOCK_MASK) == 0)
      {
        if (x_tile == PPU_NAMETABLE_TILES_PER_ROW)
        {

          x_tile = 0;
          nametable_index ^= 1;

          ptr_tile = &ppu->ptr_nametable[nametable_index][nametable_byte_base];
          ptr_attribute = &ppu->ptr_nametable[nametable_index][attribute_byte_base];
        }

        attribute_byte = *ptr_attribute++;
      }

      attribute_shift ^= PPU_ATTRIBUTE_SHIFT_STEP;
      attribute = ((attribute_byte >> attribute_shift) & PPU_ATTRIBUTE_PALETTE_MASK) << PPU_PALETTE_SHIFT;
      for (int t = 1; t < PPU_PALETTE_COLORS; t++)
        tile_palette[t] = READ_PALETTE(attribute + t);
    }
  }
  ppu->ptr_scanline_meta = meta;
  ppu->ptr_buffer = ppu->scanline_buffer + ppu->x;
  if (!ppu->ppu_mask.show_background)
  {
    unsigned char *clip_buf = ppu->scanline_buffer + ppu->x;
    unsigned char *clip_meta = ppu->scanline_metadata + ppu->x;
    for (int i = 0; i < PPU_LEFT_CLIP_PIXELS; i++)
    {
      clip_buf[i] = bg_color;
      clip_meta[i] = PPU_META_TRANSPARENT;
    }
  }
}

NES_HOT void ppu_render_sprites(ppu2C02_t *ppu)
{
  if (!ppu->ppu_mask.enable_sprite)
    return;

  OAM_t *ptr_sprite_OAM;
  unsigned char *buffer_offset;
  unsigned char *metadata_offset;
  unsigned char *ptr_tile;
  unsigned char sprite_x, sprite_y, sprite_size;
  unsigned char sprite_count = 0;

  unsigned char tile_index, bg_color, attribute_byte, attribute, palette_offset;

  unsigned char pixel[PPU_TILE_SIZE];
  unsigned char tile_palette[PPU_PALETTE_COLORS];

  unsigned short offset, tile_addr, pattern;
  signed short y_offset;

  bg_color = ppu->palette_table[0];
  tile_palette[0] = bg_color;

  ptr_sprite_OAM = ppu->sprite;
  offset = (ppu->ppu_ctrl.sprite_pattern_tab_addr ? PPU_PATTERN_TABLE_HIGH : PPU_PATTERN_TABLE_LOW);
  sprite_size = (ppu->ppu_ctrl.sprite_size ? PPU_SPRITE_HEIGHT_LARGE : PPU_SPRITE_HEIGHT_SMALL);

  buffer_offset = ppu->scanline_buffer + ppu->x;
  metadata_offset = ppu->scanline_metadata + ppu->x;
  for (int i = 0; i < NUM_SPRITES; i++, ptr_sprite_OAM++)
  {
    sprite_y = ptr_sprite_OAM->y + PPU_SPRITE_Y_OFFSET;

    if ((sprite_y > ppu->scanline) || (sprite_y <= (ppu->scanline - sprite_size)) || (sprite_y == 0) ||
        (sprite_y >= SCREEN_HEIGHT))
      continue;

    sprite_x = ptr_sprite_OAM->x;
    tile_index = ptr_sprite_OAM->tile_index;
    attribute_byte = ptr_sprite_OAM->attributies;
    attribute = ((attribute_byte & PPU_SPRITE_PALETTE_MASK) << PPU_PALETTE_SHIFT);

    unsigned char *buf = buffer_offset + sprite_x;
    unsigned char *meta = metadata_offset + sprite_x;
    ppu->ptr_scanline_meta = meta;

    tile_addr = (ppu->ppu_ctrl.sprite_size)
                    ? ((tile_index & PPU_SPRITE_TILE_INDEX_MASK) << PPU_PATTERN_TABLE_SHIFT) |
                          ((tile_index & PPU_SPRITE_TILE_PAIR_MASK) << PPU_TILE_BYTES_SHIFT)
                    : offset + (tile_index << PPU_TILE_BYTES_SHIFT);
    ptr_tile = ppu_read_ptr(ppu, tile_addr);

    y_offset = (signed short)(ppu->scanline - sprite_y);
    if (y_offset > PPU_TILE_LAST_ROW)
      y_offset += PPU_TILE_SIZE;
    if (attribute_byte & PPU_SPRITE_FLIP_VERTICAL)
    {
      y_offset -= (ppu->ppu_ctrl.sprite_size) ? PPU_SPRITE_LARGE_FLIP_OFFSET : PPU_SPRITE_SMALL_FLIP_OFFSET;
      ptr_tile -= y_offset;
    }
    else
      ptr_tile += y_offset;

    pattern = ((ptr_tile[PPU_TILE_SIZE] & PPU_BITPLANE_HIGH_MASK) << PPU_PATTERN_SHIFT_PLANE1_HIGH) |
              ((ptr_tile[PPU_TILE_SIZE] & PPU_BITPLANE_LOW_MASK) << PPU_PATTERN_SHIFT_PLANE1_LOW) |
              ((ptr_tile[0] & PPU_BITPLANE_HIGH_MASK) << PPU_PATTERN_SHIFT_PLANE0_HIGH) |
              (ptr_tile[0] & PPU_BITPLANE_LOW_MASK);
    if (pattern)
    {
      palette_offset = PPU_SPRITE_PALETTE_OFFSET + attribute;
      for (int t = 1; t < PPU_PALETTE_COLORS; t++)
        tile_palette[t] = READ_PALETTE(palette_offset + t);

      if (attribute_byte & PPU_SPRITE_FLIP_HORIZONTAL)
      {
        for (int j = 0; j < PPU_TILE_SIZE; j++)
          pixel[PPU_TILE_LAST_ROW - j] = (pattern >> pixel_shift[j]) & PPU_PATTERN_PIXEL_MASK;
      }
      else
      {
        for (int j = 0; j < PPU_TILE_SIZE; j++)
          pixel[j] = (pattern >> pixel_shift[j]) & PPU_PATTERN_PIXEL_MASK;
      }

      if (!ppu->ppu_mask.show_sprites)
      {
        for (int j = 0; j < PPU_TILE_SIZE && (sprite_x + j) < PPU_LEFT_CLIP_PIXELS; j++)
          pixel[j] = 0;
      }

      if (i == PPU_SPRITE_ZERO_INDEX && ppu->ppu_status.sprite_0 == 0)
      {
        for (int j = 0; j < PPU_TILE_SIZE; j++)
        {
          if (pixel[j] && ((meta[j] & PPU_META_TRANSPARENT) == 0))
          {
            ppu->ppu_status.sprite_0 = 1;
            break;
          }
        }
      }

      if (attribute_byte & PPU_SPRITE_BEHIND_BACKGROUND)
      {
        for (int j = 0; j < PPU_TILE_SIZE; j++)
        {
          if (pixel[j])
          {
            if (meta[j] & PPU_META_TRANSPARENT)
              buf[j] = tile_palette[pixel[j]];
            meta[j] |= PPU_META_SPRITE_DRAWN;
          }
        }
      }
      else
      {
        for (int j = 0; j < PPU_TILE_SIZE; j++)
        {
          if (pixel[j] && ((meta[j] & PPU_META_SPRITE_DRAWN) == 0))
          {
            buf[j] = tile_palette[pixel[j]];
            meta[j] |= PPU_META_SPRITE_DRAWN;
          }
        }
      }
    }

    if (++sprite_count == PPU_MAX_SPRITES_PER_SCANLINE)
    {
      ppu->ppu_status.sprite_overflow = 1;
      break;
    }
  }

  ppu->ptr_buffer = buffer_offset;
}

void ppu_transfer_scroll(ppu2C02_t *ppu)
{
  if (!(ppu->ppu_mask.reg & (PPU_MASK_SHOW_BACKGROUND | PPU_MASK_SHOW_SPRITES)))
    return;
  ppu->v.reg = (ppu->scanline == 0)
                   ? ppu->t.reg
                   : (ppu->v.reg & ~PPU_HORIZONTAL_BITS_MASK) | (ppu->t.reg & PPU_HORIZONTAL_BITS_MASK);
}

void ppu_increment_y(ppu2C02_t *ppu)
{
  if (!(ppu->ppu_mask.enable_background || ppu->ppu_mask.enable_sprite))
    return;

  if (ppu->v.fine_y < PPU_FINE_Y_MAX)
  {
    ppu->v.fine_y++;
    return;
  }
  ppu->v.fine_y = 0;
  if (ppu->v.coarse_y == PPU_COARSE_Y_MAX)
  {
    ppu->v.coarse_y = 0;
    ppu->v.nametable_y = ~ppu->v.nametable_y;
  }
  else if (ppu->v.coarse_y == PPU_COARSE_Y_ATTRIBUTE)
  {
    ppu->v.coarse_y = 0;
  }
  else
  {
    ppu->v.coarse_y++;
  }
}

NES_HOT void ppu_finish_scanline(ppu2C02_t *ppu)
{
  if (ppu->ppu_mask.enable_background || ppu->ppu_mask.enable_sprite)
  {
    cartridge_ppu_scanline(ppu->cart);
  }

  unsigned char *dst = &ppu->band_buffer[ppu->scanline_counter * PPU_SCANLINE_SIZE];

  memcpy(dst, ppu->ptr_buffer, PPU_SCANLINE_SIZE);

  if (++ppu->scanline_counter >= SCANLINES_PER_BUFFER)
  {
    if (ppu->draw_callback)
      ppu->draw_callback(ppu->band_buffer, ppu->scanline + 1 - SCANLINES_PER_BUFFER, SCANLINES_PER_BUFFER);
    ppu->scanline_counter = 0;
  }
}

void ppu_cpu_write(ppu2C02_t *ppu, unsigned short addr, unsigned char data)
{
  switch (addr & PPU_REG_SELECT_MASK)
  {
  case PPU_REG_PPUCTRL:
    ppu->ppu_ctrl.reg = data;
    ppu->t.nametable_x = ppu->ppu_ctrl.nametable_x;
    ppu->t.nametable_y = ppu->ppu_ctrl.nametable_y;
    break;

  case PPU_REG_PPUMASK:
    ppu->ppu_mask.reg = data;
    break;
  case PPU_REG_OAMADDR:
    ppu->OAM_addr = data;
    break;
  case PPU_REG_OAMDATA:
    ppu->ptr_sprite[ppu->OAM_addr++] = data;
    break;
  case PPU_REG_PPUSCROLL:
    if (!ppu->w)
    {
      ppu->x = data & PPU_SCROLL_FINE_MASK;
      ppu->t.coarse_x = data >> PPU_SCROLL_COARSE_SHIFT;
    }
    else
    {
      ppu->t.fine_y = data & PPU_SCROLL_FINE_MASK;
      ppu->t.coarse_y = data >> PPU_SCROLL_COARSE_SHIFT;
    };
    ppu->w = !ppu->w;
    break;

  case PPU_REG_PPUADDR:
    if (!ppu->w)
    {
      ppu->t.reg = (ppu->t.reg & PPU_ADDR_LOW_KEEP_MASK) | ((unsigned short)(data & PPU_ADDR_HIGH_MASK) << PPU_ADDR_HIGH_SHIFT);
    }
    else
    {
      ppu->t.reg = (ppu->t.reg & PPU_ADDR_HIGH_KEEP_MASK) | data;
      ppu->v.reg = ppu->t.reg;
    }
    ppu->w = !ppu->w;
    break;
  case PPU_REG_PPUDATA:
    ppu_write(ppu, ppu->v.reg, data);
    ppu->v.reg += (ppu->ppu_ctrl.vram_addr_inc ? PPU_VRAM_STEP_DOWN : PPU_VRAM_STEP_ACROSS);
    break;
  default:
    break;
  }
}

unsigned char ppu_cpu_read(ppu2C02_t *ppu, unsigned short addr)
{
  unsigned char data = 0x00;
  switch (addr & PPU_REG_SELECT_MASK)
  {
  case PPU_REG_PPUSTATUS:
    data = (ppu->ppu_status.reg & PPU_STATUS_FLAGS_MASK);
    ppu->ppu_status.vblank = 0;
    ppu->w = 0;
    break;
  case PPU_REG_OAMDATA:
    data = ppu->ptr_sprite[ppu->OAM_addr];
    break;
  case PPU_REG_PPUDATA:
    data = ppu->PPUDATA_buffer;
    ppu->PPUDATA_buffer = ppu_read(ppu, ppu->v.reg);
    if ((ppu->v.reg & PPU_PALETTE_REGION_MASK) == PPU_PALETTE_REGION_MASK)
    {
      data = ppu->PPUDATA_buffer;
    }
    ppu->v.reg += (ppu->ppu_ctrl.vram_addr_inc ? PPU_VRAM_STEP_DOWN : PPU_VRAM_STEP_ACROSS);
    break;
  default:
    break;
  }
  return data;
}

#ifdef NES_CORE_PROFILE
unsigned int nes_prof_bg = 0;
unsigned int nes_prof_sprites = 0;
unsigned int nes_prof_finish = 0;
#endif

NES_HOT void ppu_render_scanline(ppu2C02_t *ppu, unsigned short scanline)
{
#ifdef NES_CORE_PROFILE
  unsigned int t0 = NES_PROF_NOW(); // [MUDANCA] medicao
#endif
  ppu->scanline = scanline;
  ppu_transfer_scroll(ppu);
  ppu_render_background(ppu);
#ifdef NES_CORE_PROFILE
  unsigned int t1 = NES_PROF_NOW(); // [MUDANCA] medicao
  nes_prof_bg += t1 - t0;
#endif
  ppu_render_sprites(ppu);
#ifdef NES_CORE_PROFILE
  unsigned int t2 = NES_PROF_NOW(); // [MUDANCA] medicao
  nes_prof_sprites += t2 - t1;
#endif
  ppu_increment_y(ppu);
  ppu_finish_scanline(ppu);
#ifdef NES_CORE_PROFILE
  nes_prof_finish += NES_PROF_NOW() - t2; // [MUDANCA] medicao
#endif
}

void ppu_set_vblank(ppu2C02_t *ppu)
{
  ppu->ppu_status.vblank = 1;
  if (ppu->ppu_ctrl.vblank_NMI && ppu->bus)
  {
    bus_nmi(ppu->bus);
  }
}

void ppu_clear_vblank(ppu2C02_t *ppu)
{
  ppu->ppu_status.vblank = 0;
  ppu->ppu_status.sprite_overflow = 0;
  ppu->ppu_status.sprite_0 = 0;
}

void ppu_set_mirror(ppu2C02_t *ppu, mirror_t mirror)
{
  unsigned char *physical_banks[2] = {
      &ppu->nametable[PPU_PATTERN_TABLE_LOW],
      &ppu->nametable[PHYS_NAMETABLE_SIZE]};

  for (int p = 0; p < LOGICAL_NAMETABLES; p++)
  {
    ppu->ptr_nametable[p] = physical_banks[mirroring_table[mirror][p]];
  }

  ppu_remap_nametable_pages(ppu);
}

mirror_t ppu_get_mirror(ppu2C02_t *ppu)
{
  unsigned char *base_lo = &ppu->nametable[PPU_PATTERN_TABLE_LOW];
  unsigned char *base_hi = &ppu->nametable[PHYS_NAMETABLE_SIZE];

  if (ppu->ptr_nametable[0] == base_lo && ppu->ptr_nametable[1] == base_lo &&
      ppu->ptr_nametable[2] == base_hi && ppu->ptr_nametable[3] == base_hi)
    return MIRROR_HORIZONTAL;

  if (ppu->ptr_nametable[0] == base_lo && ppu->ptr_nametable[1] == base_hi &&
      ppu->ptr_nametable[2] == base_lo && ppu->ptr_nametable[3] == base_hi)
    return MIRROR_VERTICAL;

  if (ppu->ptr_nametable[0] == base_lo && ppu->ptr_nametable[1] == base_lo &&
      ppu->ptr_nametable[2] == base_lo && ppu->ptr_nametable[3] == base_lo)
    return MIRROR_ONESCREEN_LO;

  if (ppu->ptr_nametable[0] == base_hi && ppu->ptr_nametable[1] == base_hi &&
      ppu->ptr_nametable[2] == base_hi && ppu->ptr_nametable[3] == base_hi)
    return MIRROR_ONESCREEN_HI;

  return MIRROR_HORIZONTAL;
}