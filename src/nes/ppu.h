#ifndef PPU_H
#define PPU_H

#include "mirror_mode.h"

#define NUM_SPRITES 64
#define PPU_NAMETABLE_SIZE 0x0800
#define PPU_PALETTE_SIZE 0x0020
#define PPU_BUFFER_SIZE (256 + 8 + 8)
#define PPU_NUM_NAMETABLE 4
#define PPU_NUM_PAGES 64
#define PPU_END_PAGE 0x3F
#define PPU_ADDR_MASK_16_BIT 0x3FFF
#define PAGE_SHIFT 8
#define PAGE_OFFSET_MASK 0xFF
#define PALETTE_MASK 0x001F
#define PALETTE_GRAY_MASK 0x30
#define PALETTE_COLOR_MASK 0x3F
#define PPU_NAMETABLE_START_PAGE 0x20
#define PPU_NAMETABLE_END_PAGE 0x3E
#define NAMETABLE_QUADRANT_SHIFT 2
#define NAMETABLE_QUADRANT_MASK 0x03
#define PHYS_NAMETABLE_SIZE 0x0400
#define LOGICAL_NAMETABLES 4
#define PPU_SCROLL_FINE_MASK 0x07
#define PPU_SCROLL_COARSE_SHIFT 3
#define PPU_ADDR_HIGH_SHIFT 8
#define PPU_ADDR_HIGH_MASK 0x3F
#define PPU_ADDR_LOW_KEEP_MASK 0x00FF
#define PPU_ADDR_HIGH_KEEP_MASK 0xFF00
#define PPU_REG_SELECT_MASK 0x0007
#define PPU_SPRITE0_FAKE_SCANLINE 32
#define PPU_STATUS_OPEN_BUS_MASK 0x1F
#define PPU_STATUS_FLAGS_MASK 0xE0
#define PPU_PALETTE_REGION_MASK 0x3F00
#define PPU_VRAM_STEP_ACROSS 0x01
#define PPU_VRAM_STEP_DOWN 0x20
#define SCREEN_WIDTH 256
#define SCREEN_HEIGHT 240
#define PPU_PIXEL_ALPHA 0xFF000000u
#define PPU_MASK_SHOW_BACKGROUND 0x08
#define PPU_MASK_SHOW_SPRITES 0x10
#define PPU_FINE_Y_MAX 7
#define PPU_COARSE_Y_MAX 29
#define NES_PALETTE_SIZE 64
#define NES_PALETTE_INDEX_MASK (NES_PALETTE_SIZE - 1)
#define PPU_SCANLINE_SIZE 256
#define SCANLINES_PER_BUFFER 8
#define PPU_BAND_SIZE (PPU_SCANLINE_SIZE * SCANLINES_PER_BUFFER)
#define PPU_BANDS_PER_FRAME (SCREEN_HEIGHT / SCANLINES_PER_BUFFER)
#define PPU_BAND_BYTES (PPU_BAND_SIZE * sizeof(unsigned char))
#define PPU_TILE_SIZE 8
#define PPU_TILE_SHIFT 3
#define PPU_TILE_BYTES_SHIFT 4
#define PPU_SCANLINE_TILES (SCREEN_WIDTH / PPU_TILE_SIZE + 1)
#define PPU_PATTERN_TABLE_LOW 0x0000
#define PPU_PATTERN_TABLE_HIGH 0x1000
#define PPU_NAMETABLE_ROW_MASK 0x03E0
#define PPU_ATTRIBUTE_BASE 0x03C0
#define PPU_ATTRIBUTE_ROW_MASK 0x1C
#define PPU_MAX_SPRITES_PER_SCANLINE 8
#define PPU_SPRITE_HEIGHT_SMALL 8
#define PPU_SPRITE_HEIGHT_LARGE 16
#define PPU_SPRITE_PALETTE_OFFSET 16
#define PPU_SPRITE_PALETTE_MASK 0x03
#define PPU_SPRITE_FLIP_HORIZONTAL 0x40
#define PPU_SPRITE_FLIP_VERTICAL 0x80
#define PPU_SPRITE_BEHIND_BACKGROUND 0x20
#define PPU_META_TRANSPARENT 0x80
#define PPU_META_SPRITE_DRAWN 0x40
#define PPU_COARSE_Y_ATTRIBUTE 31
#define PPU_LEFT_CLIP_PIXELS 8
#define SCANLINE_SIZE 256
#define PPU_TILE_BYTES (1 << PPU_TILE_BYTES_SHIFT)
#define PPU_TILE_LAST_ROW (PPU_TILE_SIZE - 1)
#define PPU_PALETTE_COLORS 4
#define PPU_PATTERN_TABLE_SHIFT 12
#define PPU_BITPLANE_HIGH_MASK 0xAA
#define PPU_BITPLANE_LOW_MASK 0x55
#define PPU_PATTERN_PIXEL_MASK 0x03
#define PPU_PATTERN_SHIFT_PLANE1_HIGH 8
#define PPU_PATTERN_SHIFT_PLANE1_LOW 1
#define PPU_PATTERN_SHIFT_PLANE0_HIGH 7
#define PPU_PALETTE_SHIFT 2
#define PPU_PALETTE_MIRROR_CHECK_MASK 0x13
#define PPU_PALETTE_MIRROR_CHECK_VALUE 0x10
#define PPU_PALETTE_MIRROR_OFFSET 0x10
#define PPU_NAMETABLE_SELECT_SHIFT 10
#define PPU_NAMETABLE_TILES_PER_ROW (PPU_SCANLINE_SIZE / PPU_TILE_SIZE)
#define PPU_ATTRIBUTE_COL_SHIFT 2
#define PPU_ATTRIBUTE_Y_SHIFT 1
#define PPU_ATTRIBUTE_QUADRANT_MASK 0x02
#define PPU_ATTRIBUTE_SHIFT_STEP 2
#define PPU_ATTRIBUTE_PALETTE_MASK 0x03
#define PPU_ATTRIBUTE_TILES_PER_BLOCK 4
#define PPU_ATTRIBUTE_BLOCK_MASK (PPU_ATTRIBUTE_TILES_PER_BLOCK - 1)
#define PPU_ATTRIBUTE_HALF_BLOCK_MASK (PPU_ATTRIBUTE_TILES_PER_BLOCK / 2 - 1)
#define PPU_HORIZONTAL_BITS_MASK 0x041F
#define PPU_META_OPAQUE 0x00
#define PPU_SPRITE_Y_OFFSET 1
#define PPU_SPRITE_ZERO_INDEX 0
#define PPU_SPRITE_TILE_INDEX_MASK 0x01
#define PPU_SPRITE_TILE_PAIR_MASK 0xFE
#define PPU_SPRITE_LARGE_FLIP_OFFSET 23
#define PPU_SPRITE_SMALL_FLIP_OFFSET 7

typedef enum
{
  PPU_REG_PPUCTRL = 0x0000,    
  PPU_REG_PPUMASK = 0x0001,    
  PPU_REG_PPUSTATUS = 0x0002,  
  PPU_REG_OAMADDR = 0x0003,    
  PPU_REG_OAMDATA = 0x0004,    
  PPU_REG_PPUSCROLL = 0x0005,  
  PPU_REG_PPUADDR = 0x0006,    
  PPU_REG_PPUDATA = 0x0007     
} ppu_reg_t;

typedef struct bus_t bus_t;
typedef struct cartridge cartridge_t;

typedef union ctrl
{
  unsigned char reg;
  struct
  {
    unsigned char nametable_x : 1;
    unsigned char nametable_y : 1;
    unsigned char vram_addr_inc : 1;
    unsigned char sprite_pattern_tab_addr : 1;
    unsigned char background_pattern_tab_addr : 1;
    unsigned char sprite_size : 1;
    unsigned char ppu_master : 1;
    unsigned char vblank_NMI : 1;
  };
} ctrl_t;

typedef union mask
{
  unsigned char reg;
  struct
  {
    unsigned char greyscale : 1;
    unsigned char show_background : 1;
    unsigned char show_sprites : 1;
    unsigned char enable_background : 1;
    unsigned char enable_sprite : 1;
    unsigned char emphasize : 3;
  };
} mask_t;

typedef union status
{
  unsigned char reg;
  struct
  {
    unsigned char ppu_open_bus : 5;
    unsigned char sprite_overflow : 1;
    unsigned char sprite_0 : 1;
    unsigned char vblank : 1;
  };
} status_t;

typedef union internal_reg
{
  unsigned short reg;
  struct
  {
    unsigned short coarse_x : 5;
    unsigned short coarse_y : 5;
    unsigned short nametable_x : 1;
    unsigned short nametable_y : 1;
    unsigned short fine_y : 3;
    unsigned short not_use : 1;
  };
} internal_reg_t;

typedef struct OAM
{
  unsigned char y;
  unsigned char tile_index;
  unsigned char attributies;
  unsigned char x;
} OAM_t;

typedef struct ppu2C02
{
  ctrl_t ppu_ctrl;
  mask_t ppu_mask;
  status_t ppu_status;

  unsigned char OAM_addr;
  unsigned char OAM_data;
  internal_reg_t t;
  internal_reg_t v;
  unsigned char x;
  unsigned char w;

  OAM_t sprite[NUM_SPRITES];
  unsigned char palette_table[PPU_PALETTE_SIZE];
  unsigned char nametable[PPU_NAMETABLE_SIZE];
  unsigned char *ptr_nametable[PPU_NUM_NAMETABLE];
  unsigned char palette_mirror[32];

  unsigned char *ppu_read_pages[PPU_NUM_PAGES];
  unsigned char *ppu_write_pages[PPU_NUM_PAGES];

  unsigned char (*ppu_read_handlers[PPU_NUM_PAGES])(struct ppu2C02 *, unsigned short);
  void (*ppu_write_handlers[PPU_NUM_PAGES])(struct ppu2C02 *, unsigned short, unsigned char);

  unsigned char PPUDATA_buffer;

  unsigned short scanline;
  unsigned char scanline_counter;
  unsigned char scanline_buffer[256 + 8 + 8];
  unsigned char scanline_metadata[256 + 8 + 8];
  unsigned char band_buffer[PPU_BAND_SIZE];  
  void (*draw_callback)(const unsigned char *indices, unsigned int first_line, unsigned int lines);

  unsigned char *ptr_buffer;
  unsigned char *ptr_scanline_meta;
  unsigned char *ptr_sprite;

  struct bus_t *bus;
  struct cartridge *cart;
} ppu2C02_t;

void ppu_init(ppu2C02_t *ppu);
void ppu_reset(ppu2C02_t *ppu);

void ppu_connect_bus(ppu2C02_t *ppu, bus_t *bus);
void ppu_connect_cartridge(ppu2C02_t *ppu, cartridge_t *cart);

void ppu_build_page_tables(ppu2C02_t *ppu);
void ppu_remap_nametable_pages(ppu2C02_t *ppu);

void ppu_write(ppu2C02_t *ppu, unsigned short addr, unsigned char data);
unsigned char ppu_read(ppu2C02_t *ppu, unsigned short addr);
unsigned char *ppu_read_ptr(ppu2C02_t *ppu, unsigned short addr);

const unsigned int *ppu_palette_rgb_table(void);

void ppu_render_background(ppu2C02_t *ppu);
void ppu_render_sprites(ppu2C02_t *ppu);
void ppu_transfer_scroll(ppu2C02_t *ppu);
void ppu_increment_y(ppu2C02_t *ppu);
void ppu_finish_scanline(ppu2C02_t *ppu);

void ppu_cpu_write(ppu2C02_t *ppu, unsigned short addr, unsigned char data);
unsigned char ppu_cpu_read(ppu2C02_t *ppu, unsigned short addr);

void ppu_render_scanline(ppu2C02_t *ppu, unsigned short scanline);

void ppu_set_vblank(ppu2C02_t *ppu);
void ppu_clear_vblank(ppu2C02_t *ppu);

void ppu_set_mirror(ppu2C02_t *ppu, mirror_t mirror);
mirror_t ppu_get_mirror(ppu2C02_t *ppu);

#endif  