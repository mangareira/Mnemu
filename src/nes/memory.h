#ifndef MEMORY_H
#define MEMORY_H

#include "cpu6502.h"

#define MEM_BYTE_SHIFT 8
#define MEM_BYTE_MASK 0x00FF
#define MEM_BYTE_MAX 0xFF
#define PAGE_MASK 0xFF00

#define MEM_RELATIVE_SIGN_BIT 0x80

#define PAGE_CROSSED(addr1, addr2) ((((addr1) ^ (addr2)) & PAGE_MASK) != 0)

 
unsigned char absolute_addr(cpu6502_t *cpu);
unsigned char absolute_addr_x(cpu6502_t *cpu);
unsigned char absolute_addr_y(cpu6502_t *cpu);
unsigned char zero_page_addr(cpu6502_t *cpu);
unsigned char zero_page_addr_x(cpu6502_t *cpu);
unsigned char zero_page_addr_y(cpu6502_t *cpu);
unsigned char indirect(cpu6502_t *cpu);
unsigned char indexed_indirect_x(cpu6502_t *cpu);
unsigned char indexed_indirect_y(cpu6502_t *cpu);
unsigned char immediate(cpu6502_t *cpu);
unsigned char implied(cpu6502_t *cpu);
unsigned char relative(cpu6502_t *cpu);

#endif