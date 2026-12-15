#ifndef CPU_6502_H
#define CPU_6502_H

#define CPU6502_FLAG_C (1 << 0)
#define CPU6502_FLAG_Z (1 << 1)
#define CPU6502_FLAG_I (1 << 2)
#define CPU6502_FLAG_D (1 << 3)
#define CPU6502_FLAG_B (1 << 4)
#define CPU6502_FLAG_U (1 << 5)
#define CPU6502_FLAG_V (1 << 6)
#define CPU6502_FLAG_N (1 << 7)

#define CPU6502_START_BOOT_SP 0xFD

#define CPU6502_STACK_START_BASE 0x0100

 
#define CPU6502_NMI_VECTOR 0xFFFA
#define CPU6502_RESET_VECTOR 0xFFFC
#define CPU6502_RESET_VECTOR_HIGH 0xFFFD
#define CPU6502_IRQ_VECTOR 0xFFFE

 
#define CPU6502_STATUS_INITIAL (CPU6502_FLAG_U | CPU6502_FLAG_I)
#define CPU6502_RESET_CYCLES 7
#define CPU6502_CYCLE_113 113
#define CPU6502_CYCLE_114 114
#define CPU6502_CYCLE_2273 2273
#define CPU6502_OAM_DMA_CYCLES 512
#define CPU6502_FRAME_SCANLINES 240
#define CPU6502_NMI_VECTOR_LOW 0xFFFB
#define CPU6502_IRQ_VECTOR_HIGH 0xFFFF
#define CPU6502_BYTE_BOUNDARY 0x100
#define CPU6502_IRQ_CYCLES 7
#define CPU6502_NMI_CYCLES 8

typedef struct bus_t bus_t;

typedef struct cpu6502
{
  unsigned char acc;
  unsigned char reg_x;
  unsigned char reg_y;
  unsigned short pc;
  unsigned char sp;
  unsigned char status;
  unsigned short addr_abs;
  unsigned char fetched;
  unsigned int addr_implied;
  unsigned short addr_rel;

  struct bus_t *bus;

  unsigned int cycles;

  unsigned short OAM_DMA_pages;
  int cycle_balance;
} cpu6502_t;

void cpu_connect_bus(cpu6502_t *cpu, bus_t *bus);

void cpu6502_init(cpu6502_t *cpu);

unsigned char cpu_read(cpu6502_t *cpu, unsigned short addr);
void cpu_write(cpu6502_t *cpu, unsigned short addr, unsigned char data);

void cpu6502_reset(cpu6502_t *cpu);

void cpu6502_clock(cpu6502_t *cpu);
void cpu6502_clock_cycles(cpu6502_t *cpu, int n_cycles);
void cpu6502_clock_frame(cpu6502_t *cpu);

void cpu_OAM_DMA(cpu6502_t *cpu, unsigned char page);

unsigned char cpu6502_fetch(cpu6502_t *cpu);

 

unsigned char instr_BRK(cpu6502_t *cpu);
unsigned char instr_ORA(cpu6502_t *cpu);
unsigned char instr_ASL(cpu6502_t *cpu);
unsigned char instr_PHP(cpu6502_t *cpu);
unsigned char instr_BPL(cpu6502_t *cpu);
unsigned char instr_CLC(cpu6502_t *cpu);
unsigned char instr_JSR(cpu6502_t *cpu);
unsigned char instr_AND(cpu6502_t *cpu);
unsigned char instr_BIT(cpu6502_t *cpu);
unsigned char instr_ROL(cpu6502_t *cpu);
unsigned char instr_PLP(cpu6502_t *cpu);
unsigned char instr_BMI(cpu6502_t *cpu);
unsigned char instr_SEC(cpu6502_t *cpu);
unsigned char instr_RTI(cpu6502_t *cpu);
unsigned char instr_EOR(cpu6502_t *cpu);
unsigned char instr_LSR(cpu6502_t *cpu);
unsigned char instr_PHA(cpu6502_t *cpu);
unsigned char instr_JMP(cpu6502_t *cpu);
unsigned char instr_BVC(cpu6502_t *cpu);
unsigned char instr_CLI(cpu6502_t *cpu);
unsigned char instr_RTS(cpu6502_t *cpu);
unsigned char instr_ADC(cpu6502_t *cpu);
unsigned char instr_ROR(cpu6502_t *cpu);
unsigned char instr_PLA(cpu6502_t *cpu);
unsigned char instr_BVS(cpu6502_t *cpu);
unsigned char instr_SEI(cpu6502_t *cpu);
unsigned char instr_STA(cpu6502_t *cpu);
unsigned char instr_STY(cpu6502_t *cpu);
unsigned char instr_STX(cpu6502_t *cpu);
unsigned char instr_DEY(cpu6502_t *cpu);
unsigned char instr_TXA(cpu6502_t *cpu);
unsigned char instr_BCC(cpu6502_t *cpu);
unsigned char instr_TYA(cpu6502_t *cpu);
unsigned char instr_TXS(cpu6502_t *cpu);
unsigned char instr_LDY(cpu6502_t *cpu);
unsigned char instr_LDX(cpu6502_t *cpu);
unsigned char instr_LDA(cpu6502_t *cpu);
unsigned char instr_TAY(cpu6502_t *cpu);
unsigned char instr_TAX(cpu6502_t *cpu);
unsigned char instr_BCS(cpu6502_t *cpu);
unsigned char instr_CLV(cpu6502_t *cpu);
unsigned char instr_TSX(cpu6502_t *cpu);
unsigned char instr_CPY(cpu6502_t *cpu);
unsigned char instr_CMP(cpu6502_t *cpu);
unsigned char instr_DEC(cpu6502_t *cpu);
unsigned char instr_INX(cpu6502_t *cpu);
unsigned char instr_INY(cpu6502_t *cpu);
unsigned char instr_DEX(cpu6502_t *cpu);
unsigned char instr_BNE(cpu6502_t *cpu);
unsigned char instr_CLD(cpu6502_t *cpu);
unsigned char instr_CPX(cpu6502_t *cpu);
unsigned char instr_SBC(cpu6502_t *cpu);
unsigned char instr_INC(cpu6502_t *cpu);
unsigned char instr_BEQ(cpu6502_t *cpu);
unsigned char instr_SED(cpu6502_t *cpu);

 

unsigned char instr_NOP(cpu6502_t *cpu);
unsigned char instr_LAX(cpu6502_t *cpu);
unsigned char instr_SAX(cpu6502_t *cpu);
unsigned char instr_SLO(cpu6502_t *cpu);
unsigned char instr_RLA(cpu6502_t *cpu);
unsigned char instr_SRE(cpu6502_t *cpu);
unsigned char instr_RRA(cpu6502_t *cpu);
unsigned char instr_DCP(cpu6502_t *cpu);
unsigned char instr_ISC(cpu6502_t *cpu);
unsigned char instr_ANC(cpu6502_t *cpu);
unsigned char instr_ALR(cpu6502_t *cpu);
unsigned char instr_ARR(cpu6502_t *cpu);
unsigned char instr_AXS(cpu6502_t *cpu);
unsigned char instr_XAA(cpu6502_t *cpu);
unsigned char instr_LAS(cpu6502_t *cpu);
unsigned char instr_SHA(cpu6502_t *cpu);
unsigned char instr_SHX(cpu6502_t *cpu);
unsigned char instr_SHY(cpu6502_t *cpu);
unsigned char instr_TAS(cpu6502_t *cpu);
unsigned char instr_KIL(cpu6502_t *cpu);

 
unsigned char set_ZN(unsigned char status, unsigned char result);
unsigned char set_FLAG(unsigned char status, unsigned char result, unsigned char flags);
unsigned char get_FLAG(unsigned char status, unsigned char flags);

void cpu6502_irq(cpu6502_t *cpu);
void cpu_nmi(cpu6502_t *cpu);

#endif