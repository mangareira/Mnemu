#ifndef APU_H
#define APU_H

#include <math.h>

typedef struct bus_t bus_t;

 
#define APU_ADDR_PULSE1_BASE 0x4000
#define APU_ADDR_PULSE1_SWEEP 0x4001
#define APU_ADDR_PULSE1_TIMER_LOW 0x4002
#define APU_ADDR_PULSE1_TIMER_HIGH 0x4003
#define APU_ADDR_PULSE2_BASE 0x4004
#define APU_ADDR_PULSE2_SWEEP 0x4005
#define APU_ADDR_PULSE2_TIMER_LOW 0x4006
#define APU_ADDR_PULSE2_TIMER_HIGH 0x4007
#define APU_ADDR_TRIANGLE_LINEAR 0x4008
#define APU_ADDR_DMC_CONTROL 0x4010
#define APU_ADDR_DMC_DIRECT_LOAD 0x4011
#define APU_ADDR_DMC_SAMPLE_ADDRESS 0x4012
#define APU_ADDR_DMC_SAMPLE_LENGTH 0x4013
#define APU_ADDR_OAM_DMA 0x4014
#define APU_ADDR_STATUS 0x4015
#define APU_ADDR_FRAME_COUNTER 0x4017
#define APU_ADDR_TRIANGLE_TIMER_LOW 0x400A
#define APU_ADDR_TRIANGLE_TIMER_HIGH 0x400B
#define APU_ADDR_NOISE_ENVELOPE 0x400C
#define APU_ADDR_NOISE_PERIOD 0x400E
#define APU_ADDR_NOISE_LENGTH 0x400F
#define APU_FRAME_STEP_7457 7457
#define APU_FRAME_STEP_14913 14913
#define APU_FRAME_STEP_22371 22371
#define APU_FRAME_STEP_29829 29829
#define APU_FRAME_STEP_37281 37281
#define APU_NOISE_LFSR_INITIAL 1
#define APU_LENGTH_COUNTER_LOAD_MASK 0x1F
#define APU_LENGTH_TABLE_SIZE 32
#define APU_TRIANGLE_SEQUENCE_SIZE 32
#define APU_NOISE_PERIOD_TABLE_SIZE 16
#define APU_DMC_RATE_TABLE_SIZE 16
#define APU_DMC_DIRECT_LOAD_MASK 0x7F
#define APU_DMC_SAMPLE_START 0xC000
#define APU_DMC_SAMPLE_BYTES_PER_PAGE 64
#define APU_DMC_SAMPLE_LENGTH_SCALE 16
#define APU_DMC_SAMPLE_ADDRESS_STEP 64
#define APU_DMC_STATUS_MASK 0x10
#define APU_FRAME_IRQ_MASK 0x80
#define APU_PULSE_SEQUENCE_MASK 0x07
#define APU_TRIANGLE_SEQUENCE_MASK 0x1F
#define APU_TIMER_HIGH_KEEP_MASK 0x0700
#define APU_TIMER_LOW_KEEP_MASK 0x00FF
#define APU_TIMER_HIGH_SHIFT 8
#define APU_DMC_SAMPLE_END 0xFFFF
#define APU_DMC_SAMPLE_END_WRAP 0x8000
#define APU_PULSE_MIN_VALID_TIMER 8
#define APU_PULSE_SWEEP_MAX 0x7FF
#define APU_STATUS_PULSE1_MASK 0x01
#define APU_STATUS_PULSE2_MASK 0x02
#define APU_STATUS_TRIANGLE_MASK 0x04
#define APU_STATUS_NOISE_MASK 0x08
#define APU_ENVELOPE_MAX 15
#define APU_TRIANGLE_MUTED_OUTPUT 7
#define APU_TRIANGLE_MIN_TIMER 2
#define APU_DMC_OUTPUT_MAX_THRESHOLD 125
#define APU_DMC_OUTPUT_STEP 2
#define APU_DMC_MIN_OUTPUT 0
#define APU_DMC_BITS_INITIAL 8
#define APU_NOISE_SHORT_MODE_SHIFT 6
#define APU_NOISE_LONG_MODE_SHIFT 1
#define APU_NOISE_SHIFT_REGISTER_HIGH_BIT 14
#define APU_SAMPLE_RATE 44100
#define APU_SAMPLES_PER_FRAME 735

#define PULSE_MIX_COEFF_1 95.88f
#define PULSE_MIX_COEFF_2 8128.0f
#define TND_MIX_COEFF_1 159.79f
#define MIXER_DENOMINATOR_OFFSET 100.0f

#define TRIANGLE_MIX_WEIGHT 8227.0f
#define NOISE_MIX_WEIGHT 12241.0f
#define DMC_MIX_WEIGHT 22638.0f

#define CPU_CLOCK_HZ 1789773
#define MATH_PI 3.14159265f
#define FILTER_HP1_CUTOFF_HZ 90.0f
#define FILTER_HP2_CUTOFF_HZ 440.0f
#define FILTER_LP_CUTOFF_HZ 14000.0f

#define AUDIO_GAIN 30000.0f
#define SAMPLE_CLIP_MAX 32767.0f
#define SAMPLE_CLIP_MIN (-32768.0f)

#define APU_PULSE_TABLE_SIZE 31
#define APU_TND_TABLE_SIZE 203
#define APU_PULSE_TABLE_COEFF_1 95.52f
#define APU_PULSE_TABLE_COEFF_2 8128.0f
#define APU_TND_TABLE_COEFF_1 163.67f
#define APU_TND_TABLE_COEFF_2 24329.0f
#define APU_TND_TRIANGLE_WEIGHT 3
#define APU_TND_NOISE_WEIGHT 2
typedef enum
{
  APU_REG_PULSE1_DUTY = 0x00,
  APU_REG_PULSE1_SWEEP = 0x01,
  APU_REG_PULSE1_TIMER_LOW = 0x02,
  APU_REG_PULSE1_TIMER_HIGH = 0x03,

  APU_REG_PULSE2_DUTY = 0x04,
  APU_REG_PULSE2_SWEEP = 0x05,
  APU_REG_PULSE2_TIMER_LOW = 0x06,
  APU_REG_PULSE2_TIMER_HIGH = 0x07,

  APU_REG_TRIANGLE_LINEAR = 0x08,      
  APU_REG_TRIANGLE_TIMER_LOW = 0x0A,   
  APU_REG_TRIANGLE_TIMER_HIGH = 0x0B,  

  APU_REG_NOISE_ENVELOPE = 0x0C,  
  APU_REG_NOISE_PERIOD = 0x0E,    
  APU_REG_NOISE_LENGTH = 0x0F,    

  APU_REG_STATUS = 0x15,
  APU_REG_FRAME = 0x17
} apu_reg_t;

typedef union pulse_duty
{
  unsigned char reg;
  struct
  {
    unsigned char volume : 4;           
    unsigned char constant_volume : 1;  
    unsigned char length_halt : 1;      
    unsigned char duty_cycle : 2;       
  } bits;
} pulse_duty_t;

 
typedef union pulse_sweep
{
  unsigned char reg;
  struct
  {
    unsigned char shift : 3;   
    unsigned char negate : 1;  
    unsigned char period : 3;  
    unsigned char enable : 1;  
  } bits;
} pulse_sweep_t;

 
typedef union pulse_timer_high
{
  unsigned char reg;
  struct
  {
    unsigned char timer_high : 3;           
    unsigned char length_counter_load : 5;  
  } bits;
} pulse_timer_high_t;

typedef union triangle_linear
{
  unsigned char reg;
  struct
  {
    unsigned char reload_value : 7;  
    unsigned char control : 1;       
  } bits;
} triangle_linear_t;

 
typedef union triangle_timer_high
{
  unsigned char reg;
  struct
  {
    unsigned char timer_high : 3;           
    unsigned char length_counter_load : 5;  
  } bits;
} triangle_timer_high_t;

 
typedef union noise_envelope
{
  unsigned char reg;
  struct
  {
    unsigned char volume : 4;
    unsigned char constant_volume : 1;
    unsigned char length_halt : 1;
    unsigned char unused : 2;
  } bits;
} noise_envelope_t;

 
typedef union noise_period
{
  unsigned char reg;
  struct
  {
    unsigned char period : 4;  
    unsigned char unused : 3;
    unsigned char mode : 1;  
  } bits;
} noise_period_t;

typedef union dmc_control
{
  unsigned char reg;
  struct
  {
    unsigned char rate_index : 4;  
    unsigned char unused : 2;      
    unsigned char loop : 1;        
    unsigned char irq_enable : 1;  
  } bits;
} dmc_control_t;

typedef struct
{
  dmc_control_t control;         
  unsigned char direct_load;     
  unsigned char sample_address;  
  unsigned char sample_length;   

   
  unsigned short current_address;  
  unsigned short bytes_remaining;  
  unsigned char sample_buffer;     
  unsigned char buffer_full;       
  unsigned char shift_register;    
  unsigned char bits_remaining;    
  unsigned char silence;           
  unsigned char output_level;      
  unsigned short timer;            
  unsigned short timer_reload;     
  unsigned char irq_flag;          
  unsigned char enable;            
} dmc_channel_t;

 
typedef struct
{
  noise_envelope_t envelope;
  noise_period_t period;
  unsigned char length_counter_load;  

  unsigned short timer;
  unsigned short shift_register;  

  unsigned char env_volume;
  unsigned char env_decay;
  unsigned char env_divider;
  unsigned char env_start;

  unsigned char length_counter;
  unsigned char enable;
} noise_channel_t;

 
typedef struct
{
  triangle_linear_t linear;          
  unsigned char timer_low;           
  triangle_timer_high_t timer_high;  

  unsigned short timer;
  unsigned short timer_reload;
  unsigned char seq_step;

  unsigned char linear_counter;
  unsigned char linear_reload_flag;

  unsigned char length_counter;
  unsigned char enable;
} triangle_channel_t;

typedef struct
{
  pulse_duty_t duty;
  pulse_sweep_t sweep;
  unsigned char timer_low;
  pulse_timer_high_t timer_high;

  unsigned short timer;
  unsigned short timer_reload;
  unsigned char seq_step;

  unsigned char env_volume;
  unsigned char env_decay;
  unsigned char env_divider;
  unsigned char env_start;

  unsigned char length_counter;

  unsigned char sweep_reload;
  unsigned char sweep_divider;
  unsigned char sweep_ones_complement;  

  unsigned char output;
  unsigned char enable;
} pulse_channel_t;

typedef struct
{

  pulse_channel_t pulse1;
  pulse_channel_t pulse2;
  triangle_channel_t triangle;
  noise_channel_t noise;
  dmc_channel_t dmc;
  bus_t *bus;

  unsigned int frame_cycle;  
  unsigned char frame_mode;  

  unsigned long pulse_hz;
   
  float hp1_k, hp1_in, hp1_out;
  float hp2_k, hp2_in, hp2_out;
  float lp_k, lp_out;
  float mix_sum;  
  unsigned int mix_count;
  signed short sample_buffer[APU_SAMPLES_PER_FRAME];
  unsigned short buffer_index;

} apu_t;

void apu_init(apu_t *apu);
void apu_cpu_write(apu_t *apu, unsigned short addr, unsigned char data);
void apu_clock(apu_t *apu, int cpu_cycles);
unsigned char apu_read_status(apu_t *apu);  
unsigned char apu_get_pulse_output(pulse_channel_t *pulse);
unsigned char apu_get_triangle_output(triangle_channel_t *tri);
unsigned char apu_get_noise_output(noise_channel_t *noise);

#endif  