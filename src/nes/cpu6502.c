#include <stdio.h>

#include "cpu6502.h"
#include "bus.h"
#include "memory.h"
#include "nes_platform.h"

#define EXECUTE(addrmode, instruction, base)   \
  do                                           \
  {                                            \
    unsigned char extra1 = addrmode(cpu);      \
    unsigned char extra2 = instruction(cpu);   \
    cpu->cycles += (base) + (extra1 & extra2); \
  } while (0)

const unsigned char instr_cycles[256] NES_HOT_DATA = {
    7, 6, 2, 8, 3, 3, 5, 5, 3, 2, 2, 2, 4, 4, 6, 6, 2, 5, 2, 8, 4, 4, 6, 6, 2, 4, 2, 7, 4,
    4, 7, 7, 6, 6, 2, 8, 3, 3, 5, 5, 4, 2, 2, 2, 4, 4, 6, 6, 2, 5, 2, 8, 4, 4, 6, 6, 2, 4,
    2, 7, 4, 4, 7, 7, 6, 6, 2, 8, 3, 3, 5, 5, 3, 2, 2, 2, 3, 4, 6, 6, 2, 5, 2, 8, 4, 4, 6,
    6, 2, 4, 2, 7, 4, 4, 7, 7, 6, 6, 2, 8, 3, 3, 5, 5, 4, 2, 2, 2, 5, 4, 6, 6, 2, 5, 2, 8,
    4, 4, 6, 6, 2, 4, 2, 7, 4, 4, 7, 7, 2, 6, 2, 6, 3, 3, 3, 3, 2, 2, 2, 2, 4, 4, 4, 4, 2,
    6, 2, 6, 4, 4, 4, 4, 2, 5, 2, 5, 5, 5, 5, 5, 2, 6, 2, 6, 3, 3, 3, 3, 2, 2, 2, 2, 4, 4,
    4, 4, 2, 5, 2, 5, 4, 4, 4, 4, 2, 4, 2, 4, 4, 4, 4, 4, 2, 6, 2, 8, 3, 3, 5, 5, 2, 2, 2,
    2, 4, 4, 6, 6, 2, 5, 2, 8, 4, 4, 6, 6, 2, 4, 2, 7, 4, 4, 7, 7, 2, 6, 2, 8, 3, 3, 5, 5,
    2, 2, 2, 2, 4, 4, 6, 6, 2, 5, 2, 8, 4, 4, 6, 6, 2, 4, 2, 7, 4, 4, 7, 7};

void cpu_connect_bus(cpu6502_t *cpu, bus_t *bus)
{
  cpu->bus = bus;
}

void cpu6502_init(cpu6502_t *cpu)
{
  cpu->acc = 0x00;
  cpu->reg_x = 0x00;
  cpu->reg_y = 0x00;
  cpu->pc = 0x00;
  cpu->sp = CPU6502_START_BOOT_SP;
  cpu->status = CPU6502_STATUS_INITIAL;
  cpu->OAM_DMA_pages = 0x00;
  cpu->cycle_balance = 0;
}

NES_HOT unsigned char cpu_read(cpu6502_t *cpu, unsigned short addr)
{
  return bus_read(cpu->bus, addr);
}

NES_HOT void cpu_write(cpu6502_t *cpu, unsigned short addr, unsigned char data)
{
  bus_write(cpu->bus, addr, data);
}

void cpu6502_reset(cpu6502_t *cpu)
{
  cpu->acc = 0x00;
  cpu->reg_x = 0x00;
  cpu->reg_y = 0x00;
  cpu->pc = (cpu_read(cpu, CPU6502_RESET_VECTOR_HIGH) << MEM_BYTE_SHIFT) | cpu_read(cpu, CPU6502_RESET_VECTOR);
   
  cpu->sp = CPU6502_START_BOOT_SP;
  cpu->status = CPU6502_STATUS_INITIAL;
  cpu->cycles = CPU6502_RESET_CYCLES;
  cpu->cycle_balance = 0;

  printf("[RESET] PC = 0x%04X\n", cpu->pc);
}

NES_HOT void cpu6502_clock(cpu6502_t *cpu)
{

  unsigned char opcode = cpu_read(cpu, cpu->pc++);
  switch (opcode)
  {
  case 0x00:
  {  
    EXECUTE(immediate, instr_BRK, instr_cycles[opcode]);
    break;
  }
  case 0x01:
  {  
    EXECUTE(indexed_indirect_x, instr_ORA, instr_cycles[opcode]);
    break;
  }
  case 0x02:
  {  
    EXECUTE(implied, instr_KIL, instr_cycles[opcode]);
    break;
  }
  case 0x03:
  {  
    EXECUTE(indexed_indirect_x, instr_SLO, instr_cycles[opcode]);
    break;
  }
  case 0x04:
  {  
    EXECUTE(zero_page_addr, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x05:
  {  
    EXECUTE(zero_page_addr, instr_ORA, instr_cycles[opcode]);
    break;
  }
  case 0x06:
  {  
    EXECUTE(zero_page_addr, instr_ASL, instr_cycles[opcode]);
    break;
  }
  case 0x07:
  {  
    EXECUTE(zero_page_addr, instr_SLO, instr_cycles[opcode]);
    break;
  }
  case 0x08:
  {  
    EXECUTE(implied, instr_PHP, instr_cycles[opcode]);
    break;
  }
  case 0x09:
  {  
    EXECUTE(immediate, instr_ORA, instr_cycles[opcode]);
    break;
  }
  case 0x0A:
  {  
    EXECUTE(implied, instr_ASL, instr_cycles[opcode]);
    break;
  }
  case 0x0B:
  {  
    EXECUTE(immediate, instr_ANC, instr_cycles[opcode]);
    break;
  }
  case 0x0C:
  {  
    EXECUTE(absolute_addr, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x0D:
  {  
    EXECUTE(absolute_addr, instr_ORA, instr_cycles[opcode]);
    break;
  }
  case 0x0E:
  {  
    EXECUTE(absolute_addr, instr_ASL, instr_cycles[opcode]);
    break;
  }
  case 0x0F:
  {  
    EXECUTE(absolute_addr, instr_SLO, instr_cycles[opcode]);
    break;
  }
  case 0x10:
  {  
    EXECUTE(relative, instr_BPL, instr_cycles[opcode]);
    break;
  }
  case 0x11:
  {  
    EXECUTE(indexed_indirect_y, instr_ORA, instr_cycles[opcode]);
    break;
  }
  case 0x12:
  {  
    EXECUTE(implied, instr_KIL, instr_cycles[opcode]);
    break;
  }
  case 0x13:
  {  
    EXECUTE(indexed_indirect_y, instr_SLO, instr_cycles[opcode]);
    break;
  }
  case 0x14:
  {  
    EXECUTE(zero_page_addr_x, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x15:
  {  
    EXECUTE(zero_page_addr_x, instr_ORA, instr_cycles[opcode]);
    break;
  }
  case 0x16:
  {  
    EXECUTE(zero_page_addr_x, instr_ASL, instr_cycles[opcode]);
    break;
  }
  case 0x17:
  {  
    EXECUTE(zero_page_addr_x, instr_SLO, instr_cycles[opcode]);
    break;
  }
  case 0x18:
  {  
    EXECUTE(implied, instr_CLC, instr_cycles[opcode]);
    break;
  }
  case 0x19:
  {  
    EXECUTE(absolute_addr_y, instr_ORA, instr_cycles[opcode]);
    break;
  }
  case 0x1A:
  {  
    EXECUTE(implied, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x1B:
  {  
    EXECUTE(absolute_addr_y, instr_SLO, instr_cycles[opcode]);
    break;
  }
  case 0x1C:
  {  
    EXECUTE(absolute_addr_x, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x1D:
  {  
    EXECUTE(absolute_addr_x, instr_ORA, instr_cycles[opcode]);
    break;
  }
  case 0x1E:
  {  
    EXECUTE(absolute_addr_x, instr_ASL, instr_cycles[opcode]);
    break;
  }
  case 0x1F:
  {  
    EXECUTE(absolute_addr_x, instr_SLO, instr_cycles[opcode]);
    break;
  }
  case 0x20:
  {  
    EXECUTE(absolute_addr, instr_JSR, instr_cycles[opcode]);
    break;
  }
  case 0x21:
  {  
    EXECUTE(indexed_indirect_x, instr_AND, instr_cycles[opcode]);
    break;
  }
  case 0x22:
  {  
    EXECUTE(implied, instr_KIL, instr_cycles[opcode]);
    break;
  }
  case 0x23:
  {  
    EXECUTE(indexed_indirect_x, instr_RLA, instr_cycles[opcode]);
    break;
  }
  case 0x24:
  {  
    EXECUTE(zero_page_addr, instr_BIT, instr_cycles[opcode]);
    break;
  }
  case 0x25:
  {  
    EXECUTE(zero_page_addr, instr_AND, instr_cycles[opcode]);
    break;
  }
  case 0x26:
  {  
    EXECUTE(zero_page_addr, instr_ROL, instr_cycles[opcode]);
    break;
  }
  case 0x27:
  {  
    EXECUTE(zero_page_addr, instr_RLA, instr_cycles[opcode]);
    break;
  }
  case 0x28:
  {  
    EXECUTE(implied, instr_PLP, instr_cycles[opcode]);
    break;
  }
  case 0x29:
  {  
    EXECUTE(immediate, instr_AND, instr_cycles[opcode]);
    break;
  }
  case 0x2A:
  {  
    EXECUTE(implied, instr_ROL, instr_cycles[opcode]);
    break;
  }
  case 0x2B:
  {  
    EXECUTE(immediate, instr_ANC, instr_cycles[opcode]);
    break;
  }
  case 0x2C:
  {  
    EXECUTE(absolute_addr, instr_BIT, instr_cycles[opcode]);
    break;
  }
  case 0x2D:
  {  
    EXECUTE(absolute_addr, instr_AND, instr_cycles[opcode]);
    break;
  }
  case 0x2E:
  {  
    EXECUTE(absolute_addr, instr_ROL, instr_cycles[opcode]);
    break;
  }
  case 0x2F:
  {  
    EXECUTE(absolute_addr, instr_RLA, instr_cycles[opcode]);
    break;
  }
  case 0x30:
  {  
    EXECUTE(relative, instr_BMI, instr_cycles[opcode]);
    break;
  }
  case 0x31:
  {  
    EXECUTE(indexed_indirect_y, instr_AND, instr_cycles[opcode]);
    break;
  }
  case 0x32:
  {  
    EXECUTE(implied, instr_KIL, instr_cycles[opcode]);
    break;
  }
  case 0x33:
  {  
    EXECUTE(indexed_indirect_y, instr_RLA, instr_cycles[opcode]);
    break;
  }
  case 0x34:
  {  
    EXECUTE(zero_page_addr_x, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x35:
  {  
    EXECUTE(zero_page_addr_x, instr_AND, instr_cycles[opcode]);
    break;
  }
  case 0x36:
  {  
    EXECUTE(zero_page_addr_x, instr_ROL, instr_cycles[opcode]);
    break;
  }
  case 0x37:
  {  
    EXECUTE(zero_page_addr_x, instr_RLA, instr_cycles[opcode]);
    break;
  }
  case 0x38:
  {  
    EXECUTE(implied, instr_SEC, instr_cycles[opcode]);
    break;
  }
  case 0x39:
  {  
    EXECUTE(absolute_addr_y, instr_AND, instr_cycles[opcode]);
    break;
  }
  case 0x3A:
  {  
    EXECUTE(implied, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x3B:
  {  
    EXECUTE(absolute_addr_y, instr_RLA, instr_cycles[opcode]);
    break;
  }
  case 0x3C:
  {  
    EXECUTE(absolute_addr_x, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x3D:
  {  
    EXECUTE(absolute_addr_x, instr_AND, instr_cycles[opcode]);
    break;
  }
  case 0x3E:
  {  
    EXECUTE(absolute_addr_x, instr_ROL, instr_cycles[opcode]);
    break;
  }
  case 0x3F:
  {  
    EXECUTE(absolute_addr_x, instr_RLA, instr_cycles[opcode]);
    break;
  }
  case 0x40:
  {  
    EXECUTE(implied, instr_RTI, instr_cycles[opcode]);
    break;
  }
  case 0x41:
  {  
    EXECUTE(indexed_indirect_x, instr_EOR, instr_cycles[opcode]);
    break;
  }
  case 0x42:
  {  
    EXECUTE(implied, instr_KIL, instr_cycles[opcode]);
    break;
  }
  case 0x43:
  {  
    EXECUTE(indexed_indirect_x, instr_SRE, instr_cycles[opcode]);
    break;
  }
  case 0x44:
  {  
    EXECUTE(zero_page_addr, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x45:
  {  
    EXECUTE(zero_page_addr, instr_EOR, instr_cycles[opcode]);
    break;
  }
  case 0x46:
  {  
    EXECUTE(zero_page_addr, instr_LSR, instr_cycles[opcode]);
    break;
  }
  case 0x47:
  {  
    EXECUTE(zero_page_addr, instr_SRE, instr_cycles[opcode]);
    break;
  }
  case 0x48:
  {  
    EXECUTE(implied, instr_PHA, instr_cycles[opcode]);
    break;
  }
  case 0x49:
  {  
    EXECUTE(immediate, instr_EOR, instr_cycles[opcode]);
    break;
  }
  case 0x4A:
  {  
    EXECUTE(implied, instr_LSR, instr_cycles[opcode]);
    break;
  }
  case 0x4B:
  {  
    EXECUTE(immediate, instr_ALR, instr_cycles[opcode]);
    break;
  }
  case 0x4C:
  {  
    EXECUTE(absolute_addr, instr_JMP, instr_cycles[opcode]);
    break;
  }
  case 0x4D:
  {  
    EXECUTE(absolute_addr, instr_EOR, instr_cycles[opcode]);
    break;
  }
  case 0x4E:
  {  
    EXECUTE(absolute_addr, instr_LSR, instr_cycles[opcode]);
    break;
  }
  case 0x4F:
  {  
    EXECUTE(absolute_addr, instr_SRE, instr_cycles[opcode]);
    break;
  }
  case 0x50:
  {  
    EXECUTE(relative, instr_BVC, instr_cycles[opcode]);
    break;
  }
  case 0x51:
  {  
    EXECUTE(indexed_indirect_y, instr_EOR, instr_cycles[opcode]);
    break;
  }
  case 0x52:
  {  
    EXECUTE(implied, instr_KIL, instr_cycles[opcode]);
    break;
  }
  case 0x53:
  {  
    EXECUTE(indexed_indirect_y, instr_SRE, instr_cycles[opcode]);
    break;
  }
  case 0x54:
  {  
    EXECUTE(zero_page_addr_x, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x55:
  {  
    EXECUTE(zero_page_addr_x, instr_EOR, instr_cycles[opcode]);
    break;
  }
  case 0x56:
  {  
    EXECUTE(zero_page_addr_x, instr_LSR, instr_cycles[opcode]);
    break;
  }
  case 0x57:
  {  
    EXECUTE(zero_page_addr_x, instr_SRE, instr_cycles[opcode]);
    break;
  }
  case 0x58:
  {  
    EXECUTE(implied, instr_CLI, instr_cycles[opcode]);
    break;
  }
  case 0x59:
  {  
    EXECUTE(absolute_addr_y, instr_EOR, instr_cycles[opcode]);
    break;
  }
  case 0x5A:
  {  
    EXECUTE(implied, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x5B:
  {  
    EXECUTE(absolute_addr_y, instr_SRE, instr_cycles[opcode]);
    break;
  }
  case 0x5C:
  {  
    EXECUTE(absolute_addr_x, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x5D:
  {  
    EXECUTE(absolute_addr_x, instr_EOR, instr_cycles[opcode]);
    break;
  }
  case 0x5E:
  {  
    EXECUTE(absolute_addr_x, instr_LSR, instr_cycles[opcode]);
    break;
  }
  case 0x5F:
  {  
    EXECUTE(absolute_addr_x, instr_SRE, instr_cycles[opcode]);
    break;
  }
  case 0x60:
  {  
    EXECUTE(implied, instr_RTS, instr_cycles[opcode]);
    break;
  }
  case 0x61:
  {  
    EXECUTE(indexed_indirect_x, instr_ADC, instr_cycles[opcode]);
    break;
  }
  case 0x62:
  {  
    EXECUTE(implied, instr_KIL, instr_cycles[opcode]);
    break;
  }
  case 0x63:
  {  
    EXECUTE(indexed_indirect_x, instr_RRA, instr_cycles[opcode]);
    break;
  }
  case 0x64:
  {  
    EXECUTE(zero_page_addr, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x65:
  {  
    EXECUTE(zero_page_addr, instr_ADC, instr_cycles[opcode]);
    break;
  }
  case 0x66:
  {  
    EXECUTE(zero_page_addr, instr_ROR, instr_cycles[opcode]);
    break;
  }
  case 0x67:
  {  
    EXECUTE(zero_page_addr, instr_RRA, instr_cycles[opcode]);
    break;
  }
  case 0x68:
  {  
    EXECUTE(implied, instr_PLA, instr_cycles[opcode]);
    break;
  }
  case 0x69:
  {  
    EXECUTE(immediate, instr_ADC, instr_cycles[opcode]);
    break;
  }
  case 0x6A:
  {  
    EXECUTE(implied, instr_ROR, instr_cycles[opcode]);
    break;
  }
  case 0x6B:
  {  
    EXECUTE(immediate, instr_ARR, instr_cycles[opcode]);
    break;
  }
  case 0x6C:
  {  
    EXECUTE(indirect, instr_JMP, instr_cycles[opcode]);
    break;
  }
  case 0x6D:
  {  
    EXECUTE(absolute_addr, instr_ADC, instr_cycles[opcode]);
    break;
  }
  case 0x6E:
  {  
    EXECUTE(absolute_addr, instr_ROR, instr_cycles[opcode]);
    break;
  }
  case 0x6F:
  {  
    EXECUTE(absolute_addr, instr_RRA, instr_cycles[opcode]);
    break;
  }
  case 0x70:
  {  
    EXECUTE(relative, instr_BVS, instr_cycles[opcode]);
    break;
  }
  case 0x71:
  {  
    EXECUTE(indexed_indirect_y, instr_ADC, instr_cycles[opcode]);
    break;
  }
  case 0x72:
  {  
    EXECUTE(implied, instr_KIL, instr_cycles[opcode]);
    break;
  }
  case 0x73:
  {  
    EXECUTE(indexed_indirect_y, instr_RRA, instr_cycles[opcode]);
    break;
  }
  case 0x74:
  {  
    EXECUTE(zero_page_addr_x, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x75:
  {  
    EXECUTE(zero_page_addr_x, instr_ADC, instr_cycles[opcode]);
    break;
  }
  case 0x76:
  {  
    EXECUTE(zero_page_addr_x, instr_ROR, instr_cycles[opcode]);
    break;
  }
  case 0x77:
  {  
    EXECUTE(zero_page_addr_x, instr_RRA, instr_cycles[opcode]);
    break;
  }
  case 0x78:
  {  
    EXECUTE(implied, instr_SEI, instr_cycles[opcode]);
    break;
  }
  case 0x79:
  {  
    EXECUTE(absolute_addr_y, instr_ADC, instr_cycles[opcode]);
    break;
  }
  case 0x7A:
  {  
    EXECUTE(implied, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x7B:
  {  
    EXECUTE(absolute_addr_y, instr_RRA, instr_cycles[opcode]);
    break;
  }
  case 0x7C:
  {  
    EXECUTE(absolute_addr_x, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x7D:
  {  
    EXECUTE(absolute_addr_x, instr_ADC, instr_cycles[opcode]);
    break;
  }
  case 0x7E:
  {  
    EXECUTE(absolute_addr_x, instr_ROR, instr_cycles[opcode]);
    break;
  }
  case 0x7F:
  {  
    EXECUTE(absolute_addr_x, instr_RRA, instr_cycles[opcode]);
    break;
  }
  case 0x80:
  {  
    EXECUTE(immediate, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x81:
  {  
    EXECUTE(indexed_indirect_x, instr_STA, instr_cycles[opcode]);
    break;
  }
  case 0x82:
  {  
    EXECUTE(immediate, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x83:
  {  
    EXECUTE(indexed_indirect_x, instr_SAX, instr_cycles[opcode]);
    break;
  }
  case 0x84:
  {  
    EXECUTE(zero_page_addr, instr_STY, instr_cycles[opcode]);
    break;
  }
  case 0x85:
  {  
    EXECUTE(zero_page_addr, instr_STA, instr_cycles[opcode]);
    break;
  }
  case 0x86:
  {  
    EXECUTE(zero_page_addr, instr_STX, instr_cycles[opcode]);
    break;
  }
  case 0x87:
  {  
    EXECUTE(zero_page_addr, instr_SAX, instr_cycles[opcode]);
    break;
  }
  case 0x88:
  {  
    EXECUTE(implied, instr_DEY, instr_cycles[opcode]);
    break;
  }
  case 0x89:
  {  
    EXECUTE(immediate, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0x8A:
  {  
    EXECUTE(implied, instr_TXA, instr_cycles[opcode]);
    break;
  }
  case 0x8B:
  {  
    EXECUTE(immediate, instr_XAA, instr_cycles[opcode]);
    break;
  }
  case 0x8C:
  {  
    EXECUTE(absolute_addr, instr_STY, instr_cycles[opcode]);
    break;
  }
  case 0x8D:
  {  
    EXECUTE(absolute_addr, instr_STA, instr_cycles[opcode]);
    break;
  }
  case 0x8E:
  {  
    EXECUTE(absolute_addr, instr_STX, instr_cycles[opcode]);
    break;
  }
  case 0x8F:
  {  
    EXECUTE(absolute_addr, instr_SAX, instr_cycles[opcode]);
    break;
  }
  case 0x90:
  {  
    EXECUTE(relative, instr_BCC, instr_cycles[opcode]);
    break;
  }
  case 0x91:
  {  
    EXECUTE(indexed_indirect_y, instr_STA, instr_cycles[opcode]);
    break;
  }
  case 0x92:
  {  
    EXECUTE(implied, instr_KIL, instr_cycles[opcode]);
    break;
  }
  case 0x93:
  {  
    EXECUTE(indexed_indirect_y, instr_SHA, instr_cycles[opcode]);
    break;
  }
  case 0x94:
  {  
    EXECUTE(zero_page_addr_x, instr_STY, instr_cycles[opcode]);
    break;
  }
  case 0x95:
  {  
    EXECUTE(zero_page_addr_x, instr_STA, instr_cycles[opcode]);
    break;
  }
  case 0x96:
  {  
    EXECUTE(zero_page_addr_y, instr_STX, instr_cycles[opcode]);
    break;
  }
  case 0x97:
  {  
    EXECUTE(zero_page_addr_y, instr_SAX, instr_cycles[opcode]);
    break;
  }
  case 0x98:
  {  
    EXECUTE(implied, instr_TYA, instr_cycles[opcode]);
    break;
  }
  case 0x99:
  {  
    EXECUTE(absolute_addr_y, instr_STA, instr_cycles[opcode]);
    break;
  }
  case 0x9A:
  {  
    EXECUTE(implied, instr_TXS, instr_cycles[opcode]);
    break;
  }
  case 0x9B:
  {  
    EXECUTE(absolute_addr_y, instr_TAS, instr_cycles[opcode]);
    break;
  }
  case 0x9C:
  {  
    EXECUTE(absolute_addr_x, instr_SHY, instr_cycles[opcode]);
    break;
  }
  case 0x9D:
  {  
    EXECUTE(absolute_addr_x, instr_STA, instr_cycles[opcode]);
    break;
  }
  case 0x9E:
  {  
    EXECUTE(absolute_addr_y, instr_SHX, instr_cycles[opcode]);
    break;
  }
  case 0x9F:
  {  
    EXECUTE(absolute_addr_y, instr_SHA, instr_cycles[opcode]);
    break;
  }
  case 0xA0:
  {  
    EXECUTE(immediate, instr_LDY, instr_cycles[opcode]);
    break;
  }
  case 0xA1:
  {  
    EXECUTE(indexed_indirect_x, instr_LDA, instr_cycles[opcode]);
    break;
  }
  case 0xA2:
  {  
    EXECUTE(immediate, instr_LDX, instr_cycles[opcode]);
    break;
  }
  case 0xA3:
  {  
    EXECUTE(indexed_indirect_x, instr_LAX, instr_cycles[opcode]);
    break;
  }
  case 0xA4:
  {  
    EXECUTE(zero_page_addr, instr_LDY, instr_cycles[opcode]);
    break;
  }
  case 0xA5:
  {  
    EXECUTE(zero_page_addr, instr_LDA, instr_cycles[opcode]);
    break;
  }
  case 0xA6:
  {  
    EXECUTE(zero_page_addr, instr_LDX, instr_cycles[opcode]);
    break;
  }
  case 0xA7:
  {  
    EXECUTE(zero_page_addr, instr_LAX, instr_cycles[opcode]);
    break;
  }
  case 0xA8:
  {  
    EXECUTE(implied, instr_TAY, instr_cycles[opcode]);
    break;
  }
  case 0xA9:
  {  
    EXECUTE(immediate, instr_LDA, instr_cycles[opcode]);
    break;
  }
  case 0xAA:
  {  
    EXECUTE(implied, instr_TAX, instr_cycles[opcode]);
    break;
  }
  case 0xAB:
  {  
    EXECUTE(immediate, instr_LAX, instr_cycles[opcode]);
    break;
  }
  case 0xAC:
  {  
    EXECUTE(absolute_addr, instr_LDY, instr_cycles[opcode]);
    break;
  }
  case 0xAD:
  {  
    EXECUTE(absolute_addr, instr_LDA, instr_cycles[opcode]);
    break;
  }
  case 0xAE:
  {  
    EXECUTE(absolute_addr, instr_LDX, instr_cycles[opcode]);
    break;
  }
  case 0xAF:
  {  
    EXECUTE(absolute_addr, instr_LAX, instr_cycles[opcode]);
    break;
  }
  case 0xB0:
  {  
    EXECUTE(relative, instr_BCS, instr_cycles[opcode]);
    break;
  }
  case 0xB1:
  {  
    EXECUTE(indexed_indirect_y, instr_LDA, instr_cycles[opcode]);
    break;
  }
  case 0xB2:
  {  
    EXECUTE(implied, instr_KIL, instr_cycles[opcode]);
    break;
  }
  case 0xB3:
  {  
    EXECUTE(indexed_indirect_y, instr_LAX, instr_cycles[opcode]);
    break;
  }
  case 0xB4:
  {  
    EXECUTE(zero_page_addr_x, instr_LDY, instr_cycles[opcode]);
    break;
  }
  case 0xB5:
  {  
    EXECUTE(zero_page_addr_x, instr_LDA, instr_cycles[opcode]);
    break;
  }
  case 0xB6:
  {  
    EXECUTE(zero_page_addr_y, instr_LDX, instr_cycles[opcode]);
    break;
  }
  case 0xB7:
  {  
    EXECUTE(zero_page_addr_y, instr_LAX, instr_cycles[opcode]);
    break;
  }
  case 0xB8:
  {  
    EXECUTE(implied, instr_CLV, instr_cycles[opcode]);
    break;
  }
  case 0xB9:
  {  
    EXECUTE(absolute_addr_y, instr_LDA, instr_cycles[opcode]);
    break;
  }
  case 0xBA:
  {  
    EXECUTE(implied, instr_TSX, instr_cycles[opcode]);
    break;
  }
  case 0xBB:
  {  
    EXECUTE(absolute_addr_y, instr_LAS, instr_cycles[opcode]);
    break;
  }
  case 0xBC:
  {  
    EXECUTE(absolute_addr_x, instr_LDY, instr_cycles[opcode]);
    break;
  }
  case 0xBD:
  {  
    EXECUTE(absolute_addr_x, instr_LDA, instr_cycles[opcode]);
    break;
  }
  case 0xBE:
  {  
    EXECUTE(absolute_addr_y, instr_LDX, instr_cycles[opcode]);
    break;
  }
  case 0xBF:
  {  
    EXECUTE(absolute_addr_y, instr_LAX, instr_cycles[opcode]);
    break;
  }
  case 0xC0:
  {  
    EXECUTE(immediate, instr_CPY, instr_cycles[opcode]);
    break;
  }
  case 0xC1:
  {  
    EXECUTE(indexed_indirect_x, instr_CMP, instr_cycles[opcode]);
    break;
  }
  case 0xC2:
  {  
    EXECUTE(immediate, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0xC3:
  {  
    EXECUTE(indexed_indirect_x, instr_DCP, instr_cycles[opcode]);
    break;
  }
  case 0xC4:
  {  
    EXECUTE(zero_page_addr, instr_CPY, instr_cycles[opcode]);
    break;
  }
  case 0xC5:
  {  
    EXECUTE(zero_page_addr, instr_CMP, instr_cycles[opcode]);
    break;
  }
  case 0xC6:
  {  
    EXECUTE(zero_page_addr, instr_DEC, instr_cycles[opcode]);
    break;
  }
  case 0xC7:
  {  
    EXECUTE(zero_page_addr, instr_DCP, instr_cycles[opcode]);
    break;
  }
  case 0xC8:
  {  
    EXECUTE(implied, instr_INY, instr_cycles[opcode]);
    break;
  }
  case 0xC9:
  {  
    EXECUTE(immediate, instr_CMP, instr_cycles[opcode]);
    break;
  }
  case 0xCA:
  {  
    EXECUTE(implied, instr_DEX, instr_cycles[opcode]);
    break;
  }
  case 0xCB:
  {  
    EXECUTE(immediate, instr_AXS, instr_cycles[opcode]);
    break;
  }
  case 0xCC:
  {  
    EXECUTE(absolute_addr, instr_CPY, instr_cycles[opcode]);
    break;
  }
  case 0xCD:
  {  
    EXECUTE(absolute_addr, instr_CMP, instr_cycles[opcode]);
    break;
  }
  case 0xCE:
  {  
    EXECUTE(absolute_addr, instr_DEC, instr_cycles[opcode]);
    break;
  }
  case 0xCF:
  {  
    EXECUTE(absolute_addr, instr_DCP, instr_cycles[opcode]);
    break;
  }
  case 0xD0:
  {  
    EXECUTE(relative, instr_BNE, instr_cycles[opcode]);
    break;
  }
  case 0xD1:
  {  
    EXECUTE(indexed_indirect_y, instr_CMP, instr_cycles[opcode]);
    break;
  }
  case 0xD2:
  {  
    EXECUTE(implied, instr_KIL, instr_cycles[opcode]);
    break;
  }
  case 0xD3:
  {  
    EXECUTE(indexed_indirect_y, instr_DCP, instr_cycles[opcode]);
    break;
  }
  case 0xD4:
  {  
    EXECUTE(zero_page_addr_x, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0xD5:
  {  
    EXECUTE(zero_page_addr_x, instr_CMP, instr_cycles[opcode]);
    break;
  }
  case 0xD6:
  {  
    EXECUTE(zero_page_addr_x, instr_DEC, instr_cycles[opcode]);
    break;
  }
  case 0xD7:
  {  
    EXECUTE(zero_page_addr_x, instr_DCP, instr_cycles[opcode]);
    break;
  }
  case 0xD8:
  {  
    EXECUTE(implied, instr_CLD, instr_cycles[opcode]);
    break;
  }
  case 0xD9:
  {  
    EXECUTE(absolute_addr_y, instr_CMP, instr_cycles[opcode]);
    break;
  }
  case 0xDA:
  {  
    EXECUTE(implied, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0xDB:
  {  
    EXECUTE(absolute_addr_y, instr_DCP, instr_cycles[opcode]);
    break;
  }
  case 0xDC:
  {  
    EXECUTE(absolute_addr_x, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0xDD:
  {  
    EXECUTE(absolute_addr_x, instr_CMP, instr_cycles[opcode]);
    break;
  }
  case 0xDE:
  {  
    EXECUTE(absolute_addr_x, instr_DEC, instr_cycles[opcode]);
    break;
  }
  case 0xDF:
  {  
    EXECUTE(absolute_addr_x, instr_DCP, instr_cycles[opcode]);
    break;
  }
  case 0xE0:
  {  
    EXECUTE(immediate, instr_CPX, instr_cycles[opcode]);
    break;
  }
  case 0xE1:
  {  
    EXECUTE(indexed_indirect_x, instr_SBC, instr_cycles[opcode]);
    break;
  }
  case 0xE2:
  {  
    EXECUTE(immediate, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0xE3:
  {  
    EXECUTE(indexed_indirect_x, instr_ISC, instr_cycles[opcode]);
    break;
  }
  case 0xE4:
  {  
    EXECUTE(zero_page_addr, instr_CPX, instr_cycles[opcode]);
    break;
  }
  case 0xE5:
  {  
    EXECUTE(zero_page_addr, instr_SBC, instr_cycles[opcode]);
    break;
  }
  case 0xE6:
  {  
    EXECUTE(zero_page_addr, instr_INC, instr_cycles[opcode]);
    break;
  }
  case 0xE7:
  {  
    EXECUTE(zero_page_addr, instr_ISC, instr_cycles[opcode]);
    break;
  }
  case 0xE8:
  {  
    EXECUTE(implied, instr_INX, instr_cycles[opcode]);
    break;
  }
  case 0xE9:
  {  
    EXECUTE(immediate, instr_SBC, instr_cycles[opcode]);
    break;
  }
  case 0xEA:
  {  
    EXECUTE(implied, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0xEB:
  {  
    EXECUTE(immediate, instr_SBC, instr_cycles[opcode]);
    break;
  }
  case 0xEC:
  {  
    EXECUTE(absolute_addr, instr_CPX, instr_cycles[opcode]);
    break;
  }
  case 0xED:
  {  
    EXECUTE(absolute_addr, instr_SBC, instr_cycles[opcode]);
    break;
  }
  case 0xEE:
  {  
    EXECUTE(absolute_addr, instr_INC, instr_cycles[opcode]);
    break;
  }
  case 0xEF:
  {  
    EXECUTE(absolute_addr, instr_ISC, instr_cycles[opcode]);
    break;
  }
  case 0xF0:
  {  
    EXECUTE(relative, instr_BEQ, instr_cycles[opcode]);
    break;
  }
  case 0xF1:
  {  
    EXECUTE(indexed_indirect_y, instr_SBC, instr_cycles[opcode]);
    break;
  }
  case 0xF2:
  {  
    EXECUTE(implied, instr_KIL, instr_cycles[opcode]);
    break;
  }
  case 0xF3:
  {  
    EXECUTE(indexed_indirect_y, instr_ISC, instr_cycles[opcode]);
    break;
  }
  case 0xF4:
  {  
    EXECUTE(zero_page_addr_x, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0xF5:
  {  
    EXECUTE(zero_page_addr_x, instr_SBC, instr_cycles[opcode]);
    break;
  }
  case 0xF6:
  {  
    EXECUTE(zero_page_addr_x, instr_INC, instr_cycles[opcode]);
    break;
  }
  case 0xF7:
  {  
    EXECUTE(zero_page_addr_x, instr_ISC, instr_cycles[opcode]);
    break;
  }
  case 0xF8:
  {  
    EXECUTE(implied, instr_SED, instr_cycles[opcode]);
    break;
  }
  case 0xF9:
  {  
    EXECUTE(absolute_addr_y, instr_SBC, instr_cycles[opcode]);
    break;
  }
  case 0xFA:
  {  
    EXECUTE(implied, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0xFB:
  {  
    EXECUTE(absolute_addr_y, instr_ISC, instr_cycles[opcode]);
    break;
  }
  case 0xFC:
  {  
    EXECUTE(absolute_addr_x, instr_NOP, instr_cycles[opcode]);
    break;
  }
  case 0xFD:
  {  
    EXECUTE(absolute_addr_x, instr_SBC, instr_cycles[opcode]);
    break;
  }
  case 0xFE:
  {  
    EXECUTE(absolute_addr_x, instr_INC, instr_cycles[opcode]);
    break;
  }
  case 0xFF:
  {  
    EXECUTE(absolute_addr_x, instr_ISC, instr_cycles[opcode]);
    break;
  }
  default:
    printf("[CPU] opcode desconhecido: 0x%02X em PC=0x%04X\n", opcode, cpu->pc - 1);
    break;
  }

  cpu->addr_implied = 0;
}

NES_HOT void cpu6502_clock_cycles(cpu6502_t *cpu, int n_cycles)
{
  int stalled = 0;

   
   
   
  n_cycles += cpu->cycle_balance;

  while (n_cycles > 0)
  {
    unsigned int start_cycles = cpu->cycles;
    unsigned int pc_before = cpu->pc;
    cpu6502_clock(cpu);
    unsigned int delta = cpu->cycles - start_cycles;
    n_cycles -= delta;

     
    stalled = (delta == 0 && cpu->pc == pc_before) ? stalled + 1 : 0;
    if (stalled > 1000)
    {
      printf("[CPU] ERRO: clock_cycles travado (PC=%04X, opcode=%02X)\n",
             cpu->pc, bus_read(cpu->bus, cpu->pc));
      n_cycles = 0;
      break;
    }
  }

  cpu->cycle_balance = n_cycles;  
}

NES_HOT void cpu6502_clock_frame(cpu6502_t *cpu)
{
  bus_t *bus = cpu->bus;

  for (int ppu_scanline = 0; ppu_scanline < CPU6502_FRAME_SCANLINES; ppu_scanline += 3)
  {
    cpu6502_clock_cycles(cpu, CPU6502_CYCLE_113);
    ppu_render_scanline(&bus->ppu, ppu_scanline);

    cpu6502_clock_cycles(cpu, CPU6502_CYCLE_114);
    ppu_render_scanline(&bus->ppu, ppu_scanline + 1);

    cpu6502_clock_cycles(cpu, CPU6502_CYCLE_114);
    ppu_render_scanline(&bus->ppu, ppu_scanline + 2);
  }

  cpu6502_clock_cycles(cpu, CPU6502_CYCLE_113);

  ppu_set_vblank(&bus->ppu);
  cpu6502_clock_cycles(cpu, CPU6502_CYCLE_2273);

  ppu_clear_vblank(&bus->ppu);
  cpu6502_clock_cycles(cpu, CPU6502_CYCLE_113);
}

void cpu_OAM_DMA(cpu6502_t *cpu, unsigned char page)
{
  cpu->OAM_DMA_pages = page << 8;
  for (int i = 0; i < PAGE_SIZE; i++)
  {
    cpu->bus->ppu.ptr_sprite[i] = bus_read(cpu->bus, (cpu->OAM_DMA_pages) | i);
  }

  cpu->cycles += CPU6502_OAM_DMA_CYCLES;
}

unsigned char cpu6502_fetch(cpu6502_t *cpu)
{
  if (cpu->addr_implied == 0)
    cpu->fetched = cpu_read(cpu, cpu->addr_abs);
  return cpu->fetched;
}

unsigned char instr_BRK(cpu6502_t *cpu)
{
  cpu_write(cpu, CPU6502_STACK_START_BASE | cpu->sp, (cpu->pc >> MEM_BYTE_SHIFT) & MEM_BYTE_MASK);
  cpu_write(cpu, CPU6502_STACK_START_BASE | (cpu->sp - 1), cpu->pc & MEM_BYTE_MASK);
  cpu_write(cpu, CPU6502_STACK_START_BASE | (cpu->sp - 2), cpu->status | CPU6502_FLAG_B | CPU6502_FLAG_U);

  cpu->sp -= 3;
  cpu->status |= CPU6502_FLAG_I;

  cpu->pc = (cpu_read(cpu, CPU6502_IRQ_VECTOR_HIGH) << MEM_BYTE_SHIFT) | cpu_read(cpu, CPU6502_IRQ_VECTOR);

  return 0;
}

unsigned char instr_ORA(cpu6502_t *cpu)
{
  cpu->acc |= cpu_read(cpu, cpu->addr_abs);
  cpu->status = set_ZN(cpu->status, cpu->acc);
  return 1;
}

unsigned char instr_ASL(cpu6502_t *cpu)
{
  cpu6502_fetch(cpu);
  unsigned char value = cpu->fetched;
  unsigned char result = value << 1;
  cpu->status = set_FLAG(cpu->status, (value & CPU6502_FLAG_N) != 0, CPU6502_FLAG_C);
  cpu->status = set_ZN(cpu->status, result);
  if (cpu->addr_implied)
    cpu->acc = result;
  else
    cpu_write(cpu, cpu->addr_abs, result);
  return 0;
}

unsigned char instr_PHP(cpu6502_t *cpu)
{
  cpu->status |= CPU6502_FLAG_U;
  cpu_write(cpu, CPU6502_STACK_START_BASE + cpu->sp, cpu->status | CPU6502_FLAG_B);
  cpu->sp--;
  return 0;
}

unsigned char instr_BPL(cpu6502_t *cpu)
{
  if (get_FLAG(cpu->status, CPU6502_FLAG_N) == 0)
  {
    cpu->cycles++;
    unsigned short base = cpu->pc;
    cpu->pc += cpu->addr_rel;

    cpu->cycles += PAGE_CROSSED(cpu->pc, base);
  }
  return 0;
}

unsigned char instr_CLC(cpu6502_t *cpu)
{
  cpu->status &= ~CPU6502_FLAG_C;
  return 0;
}

unsigned char instr_JSR(cpu6502_t *cpu)
{
  cpu->pc--;
  cpu_write(cpu, CPU6502_STACK_START_BASE + cpu->sp, (cpu->pc >> MEM_BYTE_SHIFT) & MEM_BYTE_MASK);
  cpu->sp--;
  cpu_write(cpu, CPU6502_STACK_START_BASE + cpu->sp, cpu->pc & MEM_BYTE_MASK);
  cpu->sp--;
  cpu->pc = cpu->addr_abs;
  return 0;
}

unsigned char instr_AND(cpu6502_t *cpu)
{
  cpu->acc &= cpu_read(cpu, cpu->addr_abs);
  cpu->status = set_ZN(cpu->status, cpu->acc);
  return 1;
}

unsigned char instr_BIT(cpu6502_t *cpu)
{
  unsigned char zp = cpu_read(cpu, cpu->addr_abs);
  unsigned char result = cpu->acc & zp;
  cpu->status = set_FLAG(cpu->status, result == 0, CPU6502_FLAG_Z);
  cpu->status = set_FLAG(cpu->status, zp & CPU6502_FLAG_N, CPU6502_FLAG_N);
  cpu->status = set_FLAG(cpu->status, zp & CPU6502_FLAG_V, CPU6502_FLAG_V);
  return 0;
}

unsigned char instr_ROL(cpu6502_t *cpu)
{
  cpu->fetched = cpu6502_fetch(cpu);
  unsigned char value = cpu->fetched << 1 | get_FLAG(cpu->status, CPU6502_FLAG_C);
  unsigned char bit_7 = get_FLAG(cpu->fetched, CPU6502_FLAG_N);
  cpu->status = set_FLAG(cpu->status, bit_7, CPU6502_FLAG_C);
  cpu->status = set_ZN(cpu->status, value);
  if (cpu->addr_implied)
    cpu->acc = value;
  else
    cpu_write(cpu, cpu->addr_abs, value);
  return 0;
}

unsigned char instr_PLP(cpu6502_t *cpu)
{
  cpu->sp++;
  cpu->status = cpu_read(cpu, CPU6502_STACK_START_BASE + cpu->sp);
  cpu->status &= ~CPU6502_FLAG_B;
  cpu->status |= CPU6502_FLAG_U;
  return 0;
}

unsigned char instr_BMI(cpu6502_t *cpu)
{
  if (get_FLAG(cpu->status, CPU6502_FLAG_N) == 1)
  {
    cpu->cycles++;
    unsigned short base = cpu->pc;
    cpu->pc += cpu->addr_rel;

    cpu->cycles += PAGE_CROSSED(cpu->pc, base);
  }
  return 0;
}

unsigned char instr_SEC(cpu6502_t *cpu)
{
  cpu->status |= CPU6502_FLAG_C;
  return 0;
}

unsigned char instr_RTI(cpu6502_t *cpu)
{
  cpu->status = cpu_read(cpu, CPU6502_STACK_START_BASE + (cpu->sp + 1));
  cpu->status &= ~CPU6502_FLAG_B;
  cpu->status |= CPU6502_FLAG_U;
  cpu->pc = cpu_read(cpu, CPU6502_STACK_START_BASE + (cpu->sp + 2));
  cpu->pc |= cpu_read(cpu, CPU6502_STACK_START_BASE + (cpu->sp + 3)) << 8;

  cpu->sp += 3;

  return 0;
}

unsigned char instr_EOR(cpu6502_t *cpu)
{
  cpu->acc ^= cpu_read(cpu, cpu->addr_abs);
  cpu->status = set_ZN(cpu->status, cpu->acc);
  return 1;
}

unsigned char instr_LSR(cpu6502_t *cpu)
{
  cpu6502_fetch(cpu);
  cpu->status = set_FLAG(cpu->status, get_FLAG(cpu->fetched, CPU6502_FLAG_C), CPU6502_FLAG_C);
  unsigned char value = cpu->fetched >> 1;
  cpu->status = set_ZN(cpu->status, value);
  if (cpu->addr_implied)
    cpu->acc = value;
  else
    cpu_write(cpu, cpu->addr_abs, value);
  return 0;
}

unsigned char instr_PHA(cpu6502_t *cpu)
{
  cpu->status |= CPU6502_FLAG_U;
  cpu_write(cpu, CPU6502_STACK_START_BASE + cpu->sp, cpu->acc);
  cpu->sp--;
  return 0;
}

unsigned char instr_JMP(cpu6502_t *cpu)
{
  cpu->pc = cpu->addr_abs;
  return 0;
}

unsigned char instr_BVC(cpu6502_t *cpu)
{
  if (get_FLAG(cpu->status, CPU6502_FLAG_V) == 0)
  {
    cpu->cycles++;
    unsigned short base = cpu->pc;
    cpu->pc += cpu->addr_rel;

    cpu->cycles += PAGE_CROSSED(cpu->pc, base);
  }
  return 0;
}

unsigned char instr_CLI(cpu6502_t *cpu)
{
  cpu->status &= ~CPU6502_FLAG_I;
  return 0;
}

unsigned char instr_RTS(cpu6502_t *cpu)
{
  unsigned char low_byte = cpu_read(cpu, CPU6502_STACK_START_BASE + cpu->sp + 1);
  unsigned char high_byte = cpu_read(cpu, CPU6502_STACK_START_BASE + cpu->sp + 2);

  cpu->sp += 2;

  cpu->pc = (high_byte << 8) | low_byte;
  cpu->pc++;
  return 0;
}

unsigned char instr_ADC(cpu6502_t *cpu)
{
  unsigned char value = cpu_read(cpu, cpu->addr_abs);
  unsigned short result = cpu->acc + value + get_FLAG(cpu->status, CPU6502_FLAG_C);

  cpu->status = set_FLAG(cpu->status, (result > MEM_BYTE_MAX), CPU6502_FLAG_C);
  cpu->status = set_FLAG(cpu->status, (((result ^ cpu->acc) & (result ^ value) & CPU6502_FLAG_N) != 0), CPU6502_FLAG_V);

  cpu->acc = result;
  cpu->status = set_ZN(cpu->status, cpu->acc);

  return 1;
}

unsigned char instr_ROR(cpu6502_t *cpu)
{
  cpu->fetched = cpu6502_fetch(cpu);
  unsigned char value = (get_FLAG(cpu->status, CPU6502_FLAG_C) << 7) | (cpu->fetched >> 1);
  unsigned char bit_0 = get_FLAG(cpu->fetched, CPU6502_FLAG_C);
  cpu->status = set_FLAG(cpu->status, bit_0, CPU6502_FLAG_C);
  cpu->status = set_ZN(cpu->status, value);
  if (cpu->addr_implied)
    cpu->acc = value;
  else
    cpu_write(cpu, cpu->addr_abs, value);
  return 0;
}

unsigned char instr_PLA(cpu6502_t *cpu)
{
  cpu->sp++;
  cpu->acc = cpu_read(cpu, CPU6502_STACK_START_BASE + cpu->sp);

  cpu->status = set_ZN(cpu->status, cpu->acc);
  return 0;
}

unsigned char instr_BVS(cpu6502_t *cpu)
{
  if (get_FLAG(cpu->status, CPU6502_FLAG_V) == 1)
  {
    cpu->cycles++;
    unsigned short base = cpu->pc;
    cpu->pc += cpu->addr_rel;

    cpu->cycles += PAGE_CROSSED(cpu->pc, base);
  }
  return 0;
}

unsigned char instr_SEI(cpu6502_t *cpu)
{
  cpu->status |= CPU6502_FLAG_I;
  return 0;
}

unsigned char instr_STA(cpu6502_t *cpu)
{
  cpu_write(cpu, cpu->addr_abs, cpu->acc);
  return 0;
}
unsigned char instr_STY(cpu6502_t *cpu)
{
  cpu_write(cpu, cpu->addr_abs, cpu->reg_y);
  return 0;
}

unsigned char instr_STX(cpu6502_t *cpu)
{
  cpu_write(cpu, cpu->addr_abs, cpu->reg_x);
  return 0;
}

unsigned char instr_DEY(cpu6502_t *cpu)
{
  cpu->reg_y -= 1;
  cpu->status = set_ZN(cpu->status, cpu->reg_y);
  return 0;
}

unsigned char instr_TXA(cpu6502_t *cpu)
{
  cpu->acc = cpu->reg_x;
  cpu->status = set_ZN(cpu->status, cpu->acc);
  return 0;
}

unsigned char instr_BCC(cpu6502_t *cpu)
{
  if (get_FLAG(cpu->status, CPU6502_FLAG_C) == 0)
  {
    cpu->cycles++;
    unsigned short base = cpu->pc;
    cpu->pc += cpu->addr_rel;

    cpu->cycles += PAGE_CROSSED(cpu->pc, base);
  }
  return 0;
}

unsigned char instr_TYA(cpu6502_t *cpu)
{
  cpu->acc = cpu->reg_y;
  cpu->status = set_ZN(cpu->status, cpu->acc);
  return 0;
}

unsigned char instr_TXS(cpu6502_t *cpu)
{
  cpu->sp = cpu->reg_x;
  return 0;
}

unsigned char instr_LDY(cpu6502_t *cpu)
{
  cpu->reg_y = cpu_read(cpu, cpu->addr_abs);
  cpu->status = set_ZN(cpu->status, cpu->reg_y);
  return 1;
}

unsigned char instr_LDX(cpu6502_t *cpu)
{
  cpu->reg_x = cpu_read(cpu, cpu->addr_abs);
  cpu->status = set_ZN(cpu->status, cpu->reg_x);
  return 1;
}

unsigned char instr_LDA(cpu6502_t *cpu)
{
  cpu->acc = cpu_read(cpu, cpu->addr_abs);
  cpu->status = set_ZN(cpu->status, cpu->acc);
  return 1;
}

unsigned char instr_TAY(cpu6502_t *cpu)
{
  cpu->reg_y = cpu->acc;
  cpu->status = set_ZN(cpu->status, cpu->reg_y);
  return 0;
}

unsigned char instr_TAX(cpu6502_t *cpu)
{
  cpu->reg_x = cpu->acc;
  cpu->status = set_ZN(cpu->status, cpu->reg_x);
  return 0;
}

unsigned char instr_BCS(cpu6502_t *cpu)
{
  if (get_FLAG(cpu->status, CPU6502_FLAG_C) == 1)
  {
    cpu->cycles++;
    unsigned short base = cpu->pc;
    cpu->pc += cpu->addr_rel;

    cpu->cycles += PAGE_CROSSED(cpu->pc, base);
  }
  return 0;
}

unsigned char instr_CLV(cpu6502_t *cpu)
{
  cpu->status &= ~CPU6502_FLAG_V;
  return 0;
}

unsigned char instr_TSX(cpu6502_t *cpu)
{
  cpu->reg_x = cpu->sp;
  cpu->status = set_ZN(cpu->status, cpu->reg_x);
  return 0;
}

unsigned char instr_CPY(cpu6502_t *cpu)
{
  unsigned char byte = cpu_read(cpu, cpu->addr_abs);
  unsigned short result = (unsigned short)cpu->reg_y - (unsigned short)byte;
  cpu->status = set_FLAG(cpu->status, cpu->reg_y >= byte, CPU6502_FLAG_C);
  cpu->status = set_ZN(cpu->status, result);
  return 0;
}

unsigned char instr_CMP(cpu6502_t *cpu)
{
  unsigned char byte = cpu_read(cpu, cpu->addr_abs);
  unsigned short result = (unsigned short)cpu->acc - (unsigned short)byte;
  cpu->status = set_FLAG(cpu->status, cpu->acc >= byte, CPU6502_FLAG_C);
  cpu->status = set_ZN(cpu->status, result);
  return 1;
}

unsigned char instr_DEC(cpu6502_t *cpu)
{
  unsigned char result = cpu_read(cpu, cpu->addr_abs) - 1;
  cpu_write(cpu, cpu->addr_abs, result);
  cpu->status = set_ZN(cpu->status, result);
  return 0;
}

unsigned char instr_INX(cpu6502_t *cpu)
{
  cpu->reg_x += 1;
  cpu->status = set_ZN(cpu->status, cpu->reg_x);
  return 0;
}

unsigned char instr_INY(cpu6502_t *cpu)
{
  cpu->reg_y += 1;
  cpu->status = set_ZN(cpu->status, cpu->reg_y);

  return 0;
}

unsigned char instr_DEX(cpu6502_t *cpu)
{
  cpu->reg_x -= 1;
  cpu->status = set_ZN(cpu->status, cpu->reg_x);

  return 0;
}

unsigned char instr_BNE(cpu6502_t *cpu)
{
  if (get_FLAG(cpu->status, CPU6502_FLAG_Z) == 0)
  {
    cpu->cycles++;
    unsigned short base = cpu->pc;
    cpu->pc += cpu->addr_rel;

    cpu->cycles += PAGE_CROSSED(cpu->pc, base);
  }
  return 0;
}

unsigned char instr_CLD(cpu6502_t *cpu)
{
  cpu->status &= ~CPU6502_FLAG_D;
  return 0;
}

unsigned char instr_CPX(cpu6502_t *cpu)
{
  unsigned char byte = cpu_read(cpu, cpu->addr_abs);
  unsigned short result = (unsigned short)cpu->reg_x - (unsigned short)byte;
  cpu->status = set_FLAG(cpu->status, cpu->reg_x >= byte, CPU6502_FLAG_C);
  cpu->status = set_ZN(cpu->status, result);

  return 0;
}

unsigned char instr_SBC(cpu6502_t *cpu)
{
  unsigned char value = cpu_read(cpu, cpu->addr_abs);
  unsigned short result = cpu->acc + (unsigned short)(~value & MEM_BYTE_MASK) + get_FLAG(cpu->status, CPU6502_FLAG_C);
  cpu->status = set_FLAG(cpu->status, result >= CPU6502_BYTE_BOUNDARY, CPU6502_FLAG_C);
  cpu->status = set_FLAG(cpu->status, (cpu->acc ^ value) & (cpu->acc ^ (result & MEM_BYTE_MASK)) & CPU6502_FLAG_N, CPU6502_FLAG_V);
  cpu->acc = result & MEM_BYTE_MASK;

  cpu->status = set_ZN(cpu->status, cpu->acc);
  return 1;
}

unsigned char instr_INC(cpu6502_t *cpu)
{
  unsigned char result = cpu_read(cpu, cpu->addr_abs) + 1;
  cpu_write(cpu, cpu->addr_abs, result);
  cpu->status = set_ZN(cpu->status, result);
  return 0;
}

unsigned char instr_BEQ(cpu6502_t *cpu)
{
  if (get_FLAG(cpu->status, CPU6502_FLAG_Z) == 1)
  {
    cpu->cycles++;
    unsigned short base = cpu->pc;
    cpu->pc += cpu->addr_rel;

    cpu->cycles += PAGE_CROSSED(cpu->pc, base);
  }
  return 0;
}

unsigned char instr_SED(cpu6502_t *cpu)
{
  cpu->status |= CPU6502_FLAG_D;
  return 0;
}

unsigned char instr_NOP(cpu6502_t *cpu)
{
  (void)cpu;
  return 1;
}

 
unsigned char instr_LAX(cpu6502_t *cpu)
{
  unsigned char value = cpu_read(cpu, cpu->addr_abs);
  cpu->acc = value;
  cpu->reg_x = value;
  cpu->status = set_ZN(cpu->status, value);
  return 1;
}

unsigned char instr_SAX(cpu6502_t *cpu)
{
  cpu_write(cpu, cpu->addr_abs, cpu->acc & cpu->reg_x);
  return 0;
}

unsigned char instr_SLO(cpu6502_t *cpu)
{
  unsigned char value = cpu_read(cpu, cpu->addr_abs);
  unsigned char shifted = value << 1;
  cpu->status = set_FLAG(cpu->status, (value & CPU6502_FLAG_N) != 0, CPU6502_FLAG_C);
  cpu_write(cpu, cpu->addr_abs, shifted);
  cpu->acc |= shifted;
  cpu->status = set_ZN(cpu->status, cpu->acc);
  return 0;
}

unsigned char instr_RLA(cpu6502_t *cpu)
{
  unsigned char value = cpu_read(cpu, cpu->addr_abs);
  unsigned char rotated = (value << 1) | get_FLAG(cpu->status, CPU6502_FLAG_C);
  cpu->status = set_FLAG(cpu->status, (value & CPU6502_FLAG_N) != 0, CPU6502_FLAG_C);
  cpu_write(cpu, cpu->addr_abs, rotated);
  cpu->acc &= rotated;
  cpu->status = set_ZN(cpu->status, cpu->acc);
  return 0;
}

unsigned char instr_SRE(cpu6502_t *cpu)
{
  unsigned char value = cpu_read(cpu, cpu->addr_abs);
  unsigned char shifted = value >> 1;
  cpu->status = set_FLAG(cpu->status, value & CPU6502_FLAG_C, CPU6502_FLAG_C);
  cpu_write(cpu, cpu->addr_abs, shifted);
  cpu->acc ^= shifted;
  cpu->status = set_ZN(cpu->status, cpu->acc);
  return 0;
}

unsigned char instr_RRA(cpu6502_t *cpu)
{
  unsigned char value = cpu_read(cpu, cpu->addr_abs);
  unsigned char rotated = (get_FLAG(cpu->status, CPU6502_FLAG_C) << 7) | (value >> 1);
  cpu->status = set_FLAG(cpu->status, value & CPU6502_FLAG_C, CPU6502_FLAG_C);
  cpu_write(cpu, cpu->addr_abs, rotated);

  unsigned short result = cpu->acc + rotated + get_FLAG(cpu->status, CPU6502_FLAG_C);
  cpu->status = set_FLAG(cpu->status, result > MEM_BYTE_MAX, CPU6502_FLAG_C);
  cpu->status = set_FLAG(cpu->status,
                         ((cpu->acc ^ result) & (rotated ^ result) & CPU6502_FLAG_N) != 0,
                         CPU6502_FLAG_V);
  cpu->acc = result & MEM_BYTE_MASK;
  cpu->status = set_ZN(cpu->status, cpu->acc);
  return 0;
}

unsigned char instr_DCP(cpu6502_t *cpu)
{
  unsigned char value = cpu_read(cpu, cpu->addr_abs) - 1;
  cpu_write(cpu, cpu->addr_abs, value);
  unsigned short result = (unsigned short)cpu->acc - (unsigned short)value;
  cpu->status = set_FLAG(cpu->status, cpu->acc >= value, CPU6502_FLAG_C);
  cpu->status = set_ZN(cpu->status, result);
  return 0;
}

unsigned char instr_ISC(cpu6502_t *cpu)
{
  unsigned char value = cpu_read(cpu, cpu->addr_abs) + 1;
  cpu_write(cpu, cpu->addr_abs, value);

  unsigned short result = cpu->acc + (unsigned short)(~value & MEM_BYTE_MASK) + get_FLAG(cpu->status, CPU6502_FLAG_C);
  cpu->status = set_FLAG(cpu->status, result >= CPU6502_BYTE_BOUNDARY, CPU6502_FLAG_C);
  cpu->status = set_FLAG(cpu->status,
                         (cpu->acc ^ value) & (cpu->acc ^ (result & MEM_BYTE_MASK)) & CPU6502_FLAG_N,
                         CPU6502_FLAG_V);
  cpu->acc = result & MEM_BYTE_MASK;
  cpu->status = set_ZN(cpu->status, cpu->acc);
  return 0;
}

unsigned char instr_ANC(cpu6502_t *cpu)
{
  cpu->acc &= cpu_read(cpu, cpu->addr_abs);
  cpu->status = set_ZN(cpu->status, cpu->acc);
  cpu->status = set_FLAG(cpu->status, (cpu->acc >> 7) & 1, CPU6502_FLAG_C);
  return 0;
}

unsigned char instr_ALR(cpu6502_t *cpu)
{
  cpu->acc &= cpu_read(cpu, cpu->addr_abs);
  cpu->status = set_FLAG(cpu->status, cpu->acc & CPU6502_FLAG_C, CPU6502_FLAG_C);
  cpu->acc >>= 1;
  cpu->status = set_ZN(cpu->status, cpu->acc);
  return 0;
}

unsigned char instr_ARR(cpu6502_t *cpu)
{
  cpu->acc &= cpu_read(cpu, cpu->addr_abs);
  cpu->acc = (get_FLAG(cpu->status, CPU6502_FLAG_C) << 7) | (cpu->acc >> 1);
  cpu->status = set_ZN(cpu->status, cpu->acc);
  cpu->status = set_FLAG(cpu->status, (cpu->acc >> 6) & 1, CPU6502_FLAG_C);
  cpu->status = set_FLAG(cpu->status,
                         ((cpu->acc >> 6) ^ (cpu->acc >> 5)) & 1,
                         CPU6502_FLAG_V);
  return 0;
}

unsigned char instr_AXS(cpu6502_t *cpu)
{
  unsigned char value = cpu_read(cpu, cpu->addr_abs);
  unsigned char ax = cpu->acc & cpu->reg_x;
  unsigned short result = (unsigned short)ax - (unsigned short)value;
  cpu->status = set_FLAG(cpu->status, ax >= value, CPU6502_FLAG_C);
  cpu->reg_x = result & MEM_BYTE_MASK;
  cpu->status = set_ZN(cpu->status, cpu->reg_x);
  return 0;
}

unsigned char instr_XAA(cpu6502_t *cpu)
{
  cpu->acc = (cpu->acc | 0xEE) & cpu->reg_x & cpu_read(cpu, cpu->addr_abs);
  cpu->status = set_ZN(cpu->status, cpu->acc);
  return 0;
}

unsigned char instr_LAS(cpu6502_t *cpu)
{
  unsigned char value = cpu_read(cpu, cpu->addr_abs) & cpu->sp;
  cpu->acc = value;
  cpu->reg_x = value;
  cpu->sp = value;
  cpu->status = set_ZN(cpu->status, value);
  return 1;
}

unsigned char instr_SHA(cpu6502_t *cpu)
{
  unsigned short addr = cpu->addr_abs;
  unsigned char high = (cpu->addr_abs >> MEM_BYTE_SHIFT) + 1;

  if ((cpu->addr_abs & MEM_BYTE_MASK) < cpu->reg_y)
  {
     
    addr = (cpu->addr_abs & PAGE_MASK) | ((cpu->addr_abs - cpu->reg_y) & MEM_BYTE_MASK);
  }

  cpu_write(cpu, addr, cpu->acc & cpu->reg_x & high);
  return 0;
}

unsigned char instr_SHX(cpu6502_t *cpu)
{
  unsigned short addr = cpu->addr_abs;
  unsigned char high = (cpu->addr_abs >> MEM_BYTE_SHIFT) + 1;

  if ((cpu->addr_abs & MEM_BYTE_MASK) < cpu->reg_y)
  {
    addr = (cpu->addr_abs & PAGE_MASK) | ((cpu->addr_abs - cpu->reg_y) & MEM_BYTE_MASK);
  }

  cpu_write(cpu, addr, cpu->reg_x & high);
  return 0;
}

unsigned char instr_SHY(cpu6502_t *cpu)
{
  unsigned short addr = cpu->addr_abs;
  unsigned char high = (cpu->addr_abs >> MEM_BYTE_SHIFT) + 1;

  if ((cpu->addr_abs & MEM_BYTE_MASK) < cpu->reg_x)
  {
    addr = (cpu->addr_abs & PAGE_MASK) | ((cpu->addr_abs - cpu->reg_x) & MEM_BYTE_MASK);
  }

  cpu_write(cpu, addr, cpu->reg_y & high);
  return 0;
}

unsigned char instr_TAS(cpu6502_t *cpu)
{
  unsigned char value = cpu->acc & cpu->reg_x;
  cpu->sp = value;

  unsigned short addr = cpu->addr_abs;
  unsigned char high = (cpu->addr_abs >> MEM_BYTE_SHIFT) + 1;

  if ((cpu->addr_abs & MEM_BYTE_MASK) < cpu->reg_y)
  {
    addr = (cpu->addr_abs & PAGE_MASK) | ((cpu->addr_abs - cpu->reg_y) & MEM_BYTE_MASK);
  }

  cpu_write(cpu, addr, value & high);
  return 0;
}

unsigned char instr_KIL(cpu6502_t *cpu)
{
  (void)cpu;
  return 0;
}

unsigned char set_ZN(unsigned char status, unsigned char result)
{
  return ((status & ~(CPU6502_FLAG_Z | CPU6502_FLAG_N))) |
         (result == 0 ? CPU6502_FLAG_Z : 0) |
         (result & CPU6502_FLAG_N);
}

unsigned char set_FLAG(unsigned char status, unsigned char result, unsigned char flags)
{
  return status = (result) ? (status | flags) : (status & ~(flags));
}

unsigned char get_FLAG(unsigned char status, unsigned char flags)
{
  return ((status & (flags)) != 0);
}

void cpu6502_irq(cpu6502_t *cpu)
{
  if (cpu->status & CPU6502_FLAG_I)
    return;

  cpu_write(cpu, CPU6502_STACK_START_BASE | cpu->sp, (cpu->pc >> MEM_BYTE_SHIFT) & MEM_BYTE_MASK);
  cpu->sp--;
  cpu_write(cpu, CPU6502_STACK_START_BASE | cpu->sp, cpu->pc & MEM_BYTE_MASK);
  cpu->sp--;
  cpu_write(cpu, CPU6502_STACK_START_BASE | cpu->sp, (cpu->status & ~CPU6502_FLAG_B) | CPU6502_FLAG_U);
  cpu->sp--;

  cpu->status |= CPU6502_FLAG_I;

  cpu->pc = (cpu_read(cpu, CPU6502_IRQ_VECTOR_HIGH) << MEM_BYTE_SHIFT) | cpu_read(cpu, CPU6502_IRQ_VECTOR);

  cpu->cycles += CPU6502_IRQ_CYCLES;
}

void cpu_nmi(cpu6502_t *cpu)
{
  cpu_write(cpu, CPU6502_STACK_START_BASE | cpu->sp, (cpu->pc >> MEM_BYTE_SHIFT) & MEM_BYTE_MASK);
  cpu->sp--;
  cpu_write(cpu, CPU6502_STACK_START_BASE | cpu->sp, cpu->pc & MEM_BYTE_MASK);
  cpu->sp--;
  cpu_write(cpu, CPU6502_STACK_START_BASE | cpu->sp, (cpu->status & ~CPU6502_FLAG_B) | CPU6502_FLAG_U);
  cpu->sp--;

  cpu->status |= CPU6502_FLAG_I;

  unsigned char low_byte = cpu_read(cpu, CPU6502_NMI_VECTOR);
  unsigned char high_byte = cpu_read(cpu, CPU6502_NMI_VECTOR_LOW);

  cpu->pc = (high_byte << MEM_BYTE_SHIFT) | low_byte;

  cpu->cycles += CPU6502_NMI_CYCLES;
}