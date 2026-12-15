#include "cartridge.h"
#include "mappers/mapper_000.h"
#include "mappers/mapper_001.h"
#include "mappers/mapper_004.h"
#include "bus.h"

#include <stdlib.h>
#include <string.h>

// [MUDANCA] le o cabecalho e cria o mapper a partir da ROM na memoria.
// E o mesmo codigo que antes ficava no cartridge_init, trocando os fread por
// leituras do ponteiro.
static void cartridge_parse(cartridge_t *cart)
{
  struct cartridge_header header;

  if (!cart->rom_data || cart->rom_size < sizeof(header))
  {
    cart->is_valid = 0;
    return;
  }
  memcpy(&header, cart->rom_data, sizeof(header));

  if (memcmp(header.name, "NES\x1A", 4) != 0)
  {
    cart->is_valid = 0;
    return;
  }

  cart->mapper_id = (header.mapper2 & HIGH_NIBBLE) | (header.mapper1 >> 4);
  cart->hardware_mirror = (header.mapper1 & TEST_LSB) ? MIRROR_VERTICAL : MIRROR_HORIZONTAL;
  cart->mirror = cart->hardware_mirror;
  cart->number_prg_banks = header.prg_rom_chunks;
  cart->number_chr_banks = header.chr_rom_chunks;
  cart->prg_base = sizeof(header) + ((header.mapper1 & HAS_TRAINER) ? OFFSET_TRAINER : 0);
  cart->chr_base = cart->prg_base + (cart->number_prg_banks * PRG_BANK_SIZE);

  // [MUDANCA] confere se o arquivo tem mesmo todo o PRG/CHR que o cabecalho diz
  if ((unsigned long)cart->chr_base + (unsigned long)cart->number_chr_banks * CHR_BANK_SIZE > cart->rom_size)
  {
    printf("[CART] ROM menor do que o cabecalho diz\n");
    cart->is_valid = 0;
    return;
  }

  cartridge_create_mapper(cart);

  if (!cart->mapper.state)
  {
    cart->is_valid = 0;
    printf("[CART] falha ao carregar dados da ROM\n");
    return;
  }

  printf("[CART] mapper %d inicializado (PRG=%d CHR=%d)\n",
         cart->mapper_id, cart->number_prg_banks, cart->number_chr_banks);
}

// [MUDANCA] ROM que ja esta na memoria (ESP32: embutida no firmware, na flash)
cartridge_t *cartridge_init_memory(const unsigned char *data, unsigned long size)
{
  cartridge_t *cart = calloc(1, sizeof(cartridge_t));
  if (!cart)
    return NULL;

  cart->is_valid = 1;
  cart->mirror = MIRROR_HORIZONTAL;
  cart->rom_data = data;
  cart->rom_size = size;
  cart->rom_owned = 0;

  cartridge_parse(cart);
  return cart;
}

// [MUDANCA] ROM em arquivo (PC): le o arquivo inteiro uma vez so
cartridge_t *cartridge_init(const char *filename)
{
  cartridge_t *cart = calloc(1, sizeof(cartridge_t));
  if (!cart)
    return NULL;

  cart->is_valid = 1;
  cart->mirror = MIRROR_HORIZONTAL;

  FILE *f = fopen(filename, "rb");
  if (!f)
  {
    cart->is_valid = 0;
    return cart;
  }

  fseek(f, 0, SEEK_END);
  long size = ftell(f);
  fseek(f, 0, SEEK_SET);

  unsigned char *data = (size > 0) ? (unsigned char *)malloc((size_t)size) : NULL;
  if (!data || fread(data, 1, (size_t)size, f) != (size_t)size)
  {
    free(data);
    fclose(f);
    cart->is_valid = 0;
    return cart;
  }
  fclose(f);

  cart->rom_data = data;
  cart->rom_size = (unsigned long)size;
  cart->rom_owned = 1;

  cartridge_parse(cart);
  return cart;
}

void cartridge_reset(cartridge_t *cart)
{
  switch (cart->mapper_id)
  {
  case 0:
    reset_mapper_000(&cart->mapper);
    break;
  case 1:
    reset_mapper_001(&cart->mapper);
    break;
  case 4:
    reset_mapper_004(&cart->mapper);
    break;

  default:
    printf("[CART] mapper %d não suportado\n", cart->mapper_id);
    cart->is_valid = 0;
    break;
  }
}

void cartridge_map_pages(cartridge_t *cart, bus_t *bus)
{
  switch (cart->mapper_id)
  {
  case 0:
    mapper_000_map_pages(&cart->mapper, bus);
    break;
  case 1:
    mapper_001_map_pages(&cart->mapper, bus);
    break;
  case 4:
    mapper_004_map_pages(&cart->mapper, bus);
    break;
  default:
    break;
  }
}

void cartridge_map_ppu_pages(cartridge_t *cart, ppu2C02_t *ppu)
{
  switch (cart->mapper_id)
  {
  case 0:
    mapper_000_map_ppu_pages(&cart->mapper, ppu);
    break;
  case 1:
    mapper_001_map_ppu_pages(&cart->mapper, ppu);
    break;
  case 4:
    mapper_004_map_ppu_pages(&cart->mapper, ppu);
    break;
  default:
    break;
  }
}

void cartridge_ppu_scanline(cartridge_t *cart)
{
  switch (cart->mapper_id)
  {
  case 4:
    mapper_004_scanline(&cart->mapper);
    break;
  default:
    break;
  }
}

void cartridge_set_mirror_mode(cartridge_t *cart, mirror_t mirror)
{
  bus_set_ppu_mirror(cart->bus, mirror);
}

mirror_t cartridge_get_mirror_mode(cartridge_t *cart)
{
  return bus_get_ppu_mirror(cart->bus);
}

int cartridge_is_valid(cartridge_t *cart)
{
  return cart->is_valid;
}

void cartridge_create_mapper(cartridge_t *cart)
{
  switch (cart->mapper_id)
  {
  case 0:
    cart->mapper = create_mapper_000(cart->number_prg_banks, cart->number_chr_banks, cart);
    break;
  case 1:
    cart->mapper = create_mapper_001(cart->number_prg_banks, cart->number_chr_banks, cart);
    break;
  case 4:
    cart->mapper = create_mapper_004(cart->number_prg_banks, cart->number_chr_banks, cart);
    break;

  default:
    printf("[CART] mapper %d não suportado\n", cart->mapper_id);
    cart->is_valid = 0;
    break;
  }
}

// [MUDANCA] copia um trecho da ROM (antes: fseek + fread). Usado pelo mapper 000
// e pela CHR RAM do mapper 001. O que passar do fim da ROM nao e copiado,
// igual ao fread no fim do arquivo.
static void cartridge_copy(cartridge_t *cart, unsigned char *bank, unsigned long size, unsigned long pos)
{
  if (pos >= cart->rom_size)
    return;
  if (size > cart->rom_size - pos)
    size = cart->rom_size - pos;
  memcpy(bank, cart->rom_data + pos, size);
}

void cartridge_load_prg_bank(cartridge_t *cart, unsigned char *bank, unsigned short size, unsigned int offset)
{
  cartridge_copy(cart, bank, size, (unsigned long)cart->prg_base + offset);
}

void cartridge_load_chr_bank(cartridge_t *cart, unsigned char *bank, unsigned short size, unsigned int offset)
{
  cartridge_copy(cart, bank, size, (unsigned long)cart->chr_base + offset);
}

// [MUDANCA] ponteiro direto para um banco dentro da ROM. O ponteiro e so
// para leitura (no ESP32 e a flash): os mappers so o colocam em read_pages.
unsigned char *cartridge_prg_ptr(cartridge_t *cart, unsigned long offset, unsigned long size)
{
  const unsigned long prg_size = (unsigned long)cart->number_prg_banks * PRG_BANK_SIZE;
  if (prg_size == 0 || offset + size > prg_size)
    return NULL;
  return (unsigned char *)(cart->rom_data + cart->prg_base + offset);
}

unsigned char *cartridge_chr_ptr(cartridge_t *cart, unsigned long offset, unsigned long size)
{
  const unsigned long chr_size = (unsigned long)cart->number_chr_banks * CHR_BANK_SIZE;
  if (chr_size == 0 || offset + size > chr_size)
    return NULL; // sem CHR ROM (jogo com CHR RAM): o mapper usa o cache antigo
  return (unsigned char *)(cart->rom_data + cart->chr_base + offset);
}

void cartridge_irq(cartridge_t *cart)
{
  bus_irq(cart->bus);
}

void cartridge_destroy(cartridge_t *cart)
{
  if (!cart)
    return;

  // [MUDANCA] so libera a ROM se ela veio de malloc (no ESP32 ela esta na flash)
  if (cart->rom_owned && cart->rom_data)
  {
    free((void *)cart->rom_data);
  }
  cart->rom_data = NULL;

  if (cart->mapper.state)
  {

    free(cart->mapper.state);

    cart->mapper.state = NULL;
  }

  free(cart);
}