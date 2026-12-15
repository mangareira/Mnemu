#include "memory.h"

unsigned char absolute_addr(cpu6502_t *cpu)
{
  unsigned short low_byte = cpu_read(cpu, cpu->pc++);
  unsigned short high_byte = cpu_read(cpu, cpu->pc++);

  cpu->addr_abs = (high_byte << MEM_BYTE_SHIFT) | low_byte;
  return 0;
}

unsigned char absolute_addr_x(cpu6502_t *cpu)
{
  unsigned short low_byte = cpu_read(cpu, cpu->pc++);
  unsigned short high_byte = cpu_read(cpu, cpu->pc++);

  cpu->addr_abs = ((high_byte << MEM_BYTE_SHIFT) | low_byte) + cpu->reg_x;

  return PAGE_CROSSED(high_byte << MEM_BYTE_SHIFT, cpu->addr_abs);
}

unsigned char absolute_addr_y(cpu6502_t *cpu)
{
  unsigned short low_byte = cpu_read(cpu, cpu->pc++);
  unsigned short high_byte = cpu_read(cpu, cpu->pc++);

  cpu->addr_abs = ((high_byte << MEM_BYTE_SHIFT) | low_byte) + cpu->reg_y;

  return PAGE_CROSSED(high_byte << MEM_BYTE_SHIFT, cpu->addr_abs);
}

unsigned char zero_page_addr(cpu6502_t *cpu)
{
  cpu->addr_abs = cpu_read(cpu, cpu->pc++);
  return 0;
}

unsigned char zero_page_addr_x(cpu6502_t *cpu)
{
  cpu->addr_abs = (cpu_read(cpu, cpu->pc++) + cpu->reg_x) & MEM_BYTE_MASK;
  return 0;
}

unsigned char zero_page_addr_y(cpu6502_t *cpu)
{
  cpu->addr_abs = (cpu_read(cpu, cpu->pc++) + cpu->reg_y) & MEM_BYTE_MASK;
  return 0;
}

unsigned char indirect(cpu6502_t *cpu)
{
  unsigned char low_byte = cpu_read(cpu, cpu->pc++);
  unsigned char high_byte = cpu_read(cpu, cpu->pc++);
  unsigned short ptr = (high_byte << MEM_BYTE_SHIFT) | low_byte;

  if (low_byte == MEM_BYTE_MAX)
    cpu->addr_abs = (cpu_read(cpu, (ptr & PAGE_MASK)) << MEM_BYTE_SHIFT) | cpu_read(cpu, ptr);
  else
    cpu->addr_abs = (cpu_read(cpu, ptr + 1) << MEM_BYTE_SHIFT) | cpu_read(cpu, ptr);
  return 0;
}

unsigned char indexed_indirect_x(cpu6502_t *cpu)
{
  unsigned char zero_page_pointer = (cpu_read(cpu, cpu->pc++) + cpu->reg_x) & MEM_BYTE_MASK;

  unsigned char low_byte = cpu_read(cpu, zero_page_pointer);
  unsigned char high_byte = cpu_read(cpu, (zero_page_pointer + 1) & MEM_BYTE_MASK);

  cpu->addr_abs = (high_byte << MEM_BYTE_SHIFT) | low_byte;
  return 0;
}

unsigned char indexed_indirect_y(cpu6502_t *cpu)
{
  unsigned char base_addr_pointer = (cpu_read(cpu, cpu->pc++)) & MEM_BYTE_MASK;

  unsigned char low_byte = cpu_read(cpu, base_addr_pointer);
  unsigned char high_byte = cpu_read(cpu, (base_addr_pointer + 1) & MEM_BYTE_MASK);

  cpu->addr_abs = ((high_byte << MEM_BYTE_SHIFT) | low_byte) + cpu->reg_y;

  return PAGE_CROSSED(high_byte << MEM_BYTE_SHIFT, cpu->addr_abs);
}

unsigned char immediate(cpu6502_t *cpu)
{
  cpu->addr_abs = cpu->pc++;
  return 0;
}

unsigned char implied(cpu6502_t *cpu)
{
  cpu->fetched = cpu->acc;
  cpu->addr_implied = 1;
  return 0;
}

unsigned char relative(cpu6502_t *cpu)
{
  cpu->addr_rel = (signed char)cpu_read(cpu, cpu->pc++);
  if (cpu->addr_rel & MEM_RELATIVE_SIGN_BIT)
    cpu->addr_rel |= PAGE_MASK;

  return 0;
}
