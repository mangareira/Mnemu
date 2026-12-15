#include "apu.h"
#include "bus.h"
#include "nes_platform.h"
#include <string.h>

const unsigned char duty_table[4][8] = {
    {0, 1, 0, 0, 0, 0, 0, 0},
    {0, 1, 1, 0, 0, 0, 0, 0},
    {0, 1, 1, 1, 1, 0, 0, 0},
    {1, 0, 0, 1, 1, 1, 1, 1}};

const unsigned char length_table[APU_LENGTH_TABLE_SIZE] NES_HOT_DATA = {
    10, 254, 20, 2, 40, 4, 80, 6, 160, 8, 60, 10, 14, 12, 26, 14,
    12, 16, 24, 18, 48, 20, 96, 22, 192, 24, 72, 26, 16, 28, 32, 30};

const unsigned char triangle_sequence[APU_TRIANGLE_SEQUENCE_SIZE] NES_HOT_DATA = {
    15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0,
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};

const unsigned short noise_period_table[APU_NOISE_PERIOD_TABLE_SIZE] NES_HOT_DATA = {
    4, 8, 16, 32, 64, 96, 128, 160, 202, 254, 380, 508, 762, 1016, 2034, 4068};

const unsigned short dmc_rate_table[APU_DMC_RATE_TABLE_SIZE] NES_HOT_DATA = {
    428, 380, 340, 320, 286, 254, 226, 214,
    190, 160, 142, 128, 106, 84, 72, 54};

static volatile unsigned char mix_dirty = 1;
static float mix_current = 0.0f;

static float pulse_table[APU_PULSE_TABLE_SIZE];
static float tnd_table[APU_TND_TABLE_SIZE];

static void apu_build_mixer_tables(void)
{
  pulse_table[0] = 0.0f;
  for (int n = 1; n < APU_PULSE_TABLE_SIZE; n++)
    pulse_table[n] = APU_PULSE_TABLE_COEFF_1 / (APU_PULSE_TABLE_COEFF_2 / (float)n + MIXER_DENOMINATOR_OFFSET);

  tnd_table[0] = 0.0f;
  for (int n = 1; n < APU_TND_TABLE_SIZE; n++)
    tnd_table[n] = APU_TND_TABLE_COEFF_1 / (APU_TND_TABLE_COEFF_2 / (float)n + MIXER_DENOMINATOR_OFFSET);
}

typedef void (*apu_write_handler_t)(apu_t *apu, unsigned char data);

void apu_init(apu_t *apu)
{
  bus_t *bus = apu->bus;
  memset(apu, 0, sizeof(apu_t));
  apu->bus = bus;
  apu->noise.shift_register = APU_NOISE_LFSR_INITIAL;
  apu->dmc.timer_reload = dmc_rate_table[0];
  apu->dmc.silence = 1;
  apu->pulse1.sweep_ones_complement = 1;
  apu_build_mixer_tables();
  mix_dirty = 1;

  float dt = 1.0f / (float)APU_SAMPLE_RATE;
  float rc_hp1 = 1.0f / (2.0f * MATH_PI * FILTER_HP1_CUTOFF_HZ);
  float rc_hp2 = 1.0f / (2.0f * MATH_PI * FILTER_HP2_CUTOFF_HZ);
  float rc_lp = 1.0f / (2.0f * MATH_PI * FILTER_LP_CUTOFF_HZ);
  apu->hp1_k = rc_hp1 / (rc_hp1 + dt);
  apu->hp2_k = rc_hp2 / (rc_hp2 + dt);
  apu->lp_k = dt / (rc_lp + dt);
}

static void write_pulse_duty(pulse_channel_t *pulse, unsigned char data)
{
  pulse->duty.reg = data;

  if (pulse->duty.bits.constant_volume)
  {
    pulse->env_volume = pulse->duty.bits.volume;
  }
}

static void write_pulse_sweep(pulse_channel_t *pulse, unsigned char data)
{
  pulse->sweep.reg = data;
  pulse->sweep_reload = 1;
}

static void write_pulse_timer_low(pulse_channel_t *pulse, unsigned char data)
{
  pulse->timer_low = data;
  pulse->timer_reload = (pulse->timer_reload & APU_TIMER_HIGH_KEEP_MASK) | pulse->timer_low;
}

static void write_pulse_timer_high(pulse_channel_t *pulse, unsigned char data)
{
  pulse->timer_high.reg = data;
  pulse->timer_reload = (pulse->timer_reload & APU_TIMER_LOW_KEEP_MASK) | (pulse->timer_high.bits.timer_high << APU_TIMER_HIGH_SHIFT);
  pulse->seq_step = 0;
  pulse->env_start = 1;

  if (pulse->enable)
  {
    pulse->length_counter = length_table[pulse->timer_high.bits.length_counter_load];
  }
}

static void write_triangle_linear(triangle_channel_t *tri, unsigned char data)
{
  tri->linear.reg = data;
}

static void write_triangle_timer_low(triangle_channel_t *tri, unsigned char data)
{
  tri->timer_low = data;
  tri->timer_reload = (tri->timer_reload & APU_TIMER_HIGH_KEEP_MASK) | data;
}

static void write_triangle_timer_high(triangle_channel_t *tri, unsigned char data)
{
  tri->timer_high.reg = data;
  tri->timer_reload = (tri->timer_reload & APU_TIMER_LOW_KEEP_MASK) | (tri->timer_high.bits.timer_high << APU_TIMER_HIGH_SHIFT);
  tri->linear_reload_flag = 1;

  if (tri->enable)
  {
    tri->length_counter = length_table[tri->timer_high.bits.length_counter_load];
  }
}

static void write_noise_envelope(noise_channel_t *noise, unsigned char data)
{
  noise->envelope.reg = data;
  if (noise->envelope.bits.constant_volume)
  {
    noise->env_volume = noise->envelope.bits.volume;
  }
}

static void write_noise_period(noise_channel_t *noise, unsigned char data)
{
  noise->period.reg = data;
}

static void write_noise_length(noise_channel_t *noise, unsigned char data)
{
  noise->length_counter_load = (data >> 3) & APU_LENGTH_COUNTER_LOAD_MASK;
  if (noise->enable)
  {
    noise->length_counter = length_table[noise->length_counter_load];
  }
  noise->env_start = 1;
}

static void write_dmc_control(dmc_channel_t *dmc, unsigned char data)
{
  dmc->control.reg = data;
  dmc->timer_reload = dmc_rate_table[dmc->control.bits.rate_index];
  if (!dmc->control.bits.irq_enable)
  {
    dmc->irq_flag = 0;
  }
}

static void write_dmc_direct_load(dmc_channel_t *dmc, unsigned char data)
{
  dmc->direct_load = data;
  dmc->output_level = data & APU_DMC_DIRECT_LOAD_MASK;
}

static void write_dmc_address(dmc_channel_t *dmc, unsigned char data)
{
  dmc->sample_address = data;
}

static void write_dmc_length(dmc_channel_t *dmc, unsigned char data)
{
  dmc->sample_length = data;
}

static void dmc_restart(dmc_channel_t *dmc)
{
  dmc->current_address = APU_DMC_SAMPLE_START + (dmc->sample_address * APU_DMC_SAMPLE_ADDRESS_STEP);
  dmc->bytes_remaining = (dmc->sample_length * APU_DMC_SAMPLE_LENGTH_SCALE) + 1;
}

static void apu_write_status(apu_t *apu, unsigned char data)
{
  apu->pulse1.enable = (data & APU_STATUS_PULSE1_MASK) != 0;
  apu->pulse2.enable = (data & APU_STATUS_PULSE2_MASK) != 0;
  apu->triangle.enable = (data & APU_STATUS_TRIANGLE_MASK) != 0;
  apu->noise.enable = (data & APU_STATUS_NOISE_MASK) != 0;
  apu->dmc.enable = (data & APU_DMC_STATUS_MASK) != 0;

  if (!apu->pulse1.enable)
    apu->pulse1.length_counter = 0;
  if (!apu->pulse2.enable)
    apu->pulse2.length_counter = 0;
  if (!apu->triangle.enable)
    apu->triangle.length_counter = 0;
  if (!apu->noise.enable)
    apu->noise.length_counter = 0;
  if (!apu->dmc.enable)
    apu->dmc.bytes_remaining = 0;
  else if (apu->dmc.bytes_remaining == 0)
    dmc_restart(&apu->dmc);

  apu->dmc.irq_flag = 0;
}

static void apu_quarter_frame(apu_t *apu);
static void apu_half_frame(apu_t *apu);

void apu_cpu_write(apu_t *apu, unsigned short addr, unsigned char data)
{
  switch (addr)
  {
  case APU_ADDR_PULSE1_BASE:
    write_pulse_duty(&apu->pulse1, data);
    break;
  case APU_ADDR_PULSE1_SWEEP:
    write_pulse_sweep(&apu->pulse1, data);
    break;
  case APU_ADDR_PULSE1_TIMER_LOW:
    write_pulse_timer_low(&apu->pulse1, data);
    break;
  case APU_ADDR_PULSE1_TIMER_HIGH:
    write_pulse_timer_high(&apu->pulse1, data);
    break;

  case APU_ADDR_PULSE2_BASE:
    write_pulse_duty(&apu->pulse2, data);
    break;
  case APU_ADDR_PULSE2_SWEEP:
    write_pulse_sweep(&apu->pulse2, data);
    break;
  case APU_ADDR_PULSE2_TIMER_LOW:
    write_pulse_timer_low(&apu->pulse2, data);
    break;
  case APU_ADDR_PULSE2_TIMER_HIGH:
    write_pulse_timer_high(&apu->pulse2, data);
    break;

  case APU_ADDR_TRIANGLE_LINEAR:
    write_triangle_linear(&apu->triangle, data);
    break;
  case APU_ADDR_DMC_CONTROL:
    write_dmc_control(&apu->dmc, data);
    break;
  case APU_ADDR_DMC_DIRECT_LOAD:
    write_dmc_direct_load(&apu->dmc, data);
    break;
  case APU_ADDR_DMC_SAMPLE_ADDRESS:
    write_dmc_address(&apu->dmc, data);
    break;
  case APU_ADDR_DMC_SAMPLE_LENGTH:
    write_dmc_length(&apu->dmc, data);
    break;
  case APU_ADDR_TRIANGLE_TIMER_LOW:
    write_triangle_timer_low(&apu->triangle, data);
    break;
  case APU_ADDR_TRIANGLE_TIMER_HIGH:
    write_triangle_timer_high(&apu->triangle, data);
    break;

  case APU_ADDR_NOISE_ENVELOPE:
    write_noise_envelope(&apu->noise, data);
    break;
  case APU_ADDR_NOISE_PERIOD:
    write_noise_period(&apu->noise, data);
    break;
  case APU_ADDR_NOISE_LENGTH:
    write_noise_length(&apu->noise, data);
    break;

  case APU_ADDR_STATUS:
    apu_write_status(apu, data);
    break;

  case APU_ADDR_FRAME_COUNTER:

    apu->frame_mode = (data >> 7) & 1;
    apu->frame_cycle = 0;
    if (apu->frame_mode)
    {
      apu_quarter_frame(apu);
      apu_half_frame(apu);
    }
    break;
  }

  mix_dirty = 1;
}

static NES_HOT int pulse_sweep_target(const pulse_channel_t *pulse)
{
  int change = pulse->timer_reload >> pulse->sweep.bits.shift;
  if (pulse->sweep.bits.negate)
    return (int)pulse->timer_reload - change - (pulse->sweep_ones_complement ? 1 : 0);
  return (int)pulse->timer_reload + change;
}

static NES_HOT int pulse_is_muted(const pulse_channel_t *pulse)
{
  return pulse->timer_reload < APU_PULSE_MIN_VALID_TIMER || pulse_sweep_target(pulse) > APU_PULSE_SWEEP_MAX;
}

static NES_HOT void clock_pulse_sweep(pulse_channel_t *pulse)
{
  int target = pulse_sweep_target(pulse);

  if (pulse->sweep_divider == 0 && pulse->sweep.bits.enable && pulse->sweep.bits.shift > 0 &&
      !pulse_is_muted(pulse))
    pulse->timer_reload = (unsigned short)target;

  if (pulse->sweep_divider == 0 || pulse->sweep_reload)
  {
    pulse->sweep_divider = pulse->sweep.bits.period;
    pulse->sweep_reload = 0;
  }
  else
  {
    pulse->sweep_divider--;
  }
}

static NES_HOT void clock_pulse_envelope(pulse_channel_t *pulse)
{
  if (pulse->env_start)
  {
    pulse->env_start = 0;
    pulse->env_decay = APU_ENVELOPE_MAX;
    pulse->env_divider = pulse->duty.bits.volume;
    if (!pulse->duty.bits.constant_volume)
      pulse->env_volume = APU_ENVELOPE_MAX;
  }
  else
  {
    if (pulse->env_divider == 0)
    {
      pulse->env_divider = pulse->duty.bits.volume;
      if (pulse->env_decay > 0)
      {
        pulse->env_decay--;
      }
      else if (pulse->duty.bits.length_halt)
      {
        pulse->env_decay = APU_ENVELOPE_MAX;
      }
      if (!pulse->duty.bits.constant_volume)
      {
        pulse->env_volume = pulse->env_decay;
      }
    }
    else
    {
      pulse->env_divider--;
    }
  }
}

static NES_HOT void clock_noise_envelope(noise_channel_t *noise)
{
  if (noise->env_start)
  {
    noise->env_start = 0;
    noise->env_decay = APU_ENVELOPE_MAX;
    noise->env_divider = noise->envelope.bits.volume;
    if (!noise->envelope.bits.constant_volume)
      noise->env_volume = APU_ENVELOPE_MAX;
  }
  else
  {
    if (noise->env_divider == 0)
    {
      noise->env_divider = noise->envelope.bits.volume;
      if (noise->env_decay > 0)
      {
        noise->env_decay--;
      }
      else if (noise->envelope.bits.length_halt)
      {
        noise->env_decay = APU_ENVELOPE_MAX;
      }
      if (!noise->envelope.bits.constant_volume)
      {
        noise->env_volume = noise->env_decay;
      }
    }
    else
    {
      noise->env_divider--;
    }
  }
}

static NES_HOT void dmc_clock(dmc_channel_t *dmc, bus_t *bus)
{

  if (!dmc->buffer_full && dmc->bytes_remaining > 0 && bus)
  {
    dmc->sample_buffer = bus_read(bus, dmc->current_address);
    dmc->buffer_full = 1;
    dmc->current_address = (dmc->current_address == APU_DMC_SAMPLE_END) ? APU_DMC_SAMPLE_END_WRAP : dmc->current_address + 1;
    dmc->bytes_remaining--;

    if (dmc->bytes_remaining == 0)
    {
      if (dmc->control.bits.loop)
        dmc_restart(dmc);
      else if (dmc->control.bits.irq_enable)
        dmc->irq_flag = 1;
    }
  }

  if (dmc->timer > 0)
  {
    dmc->timer--;
    return;
  }
  dmc->timer = dmc->timer_reload - 1;
  mix_dirty = 1;

  if (!dmc->silence)
  {
    if (dmc->shift_register & 1)
    {
      if (dmc->output_level <= APU_DMC_OUTPUT_MAX_THRESHOLD)
        dmc->output_level += APU_DMC_OUTPUT_STEP;
    }
    else if (dmc->output_level >= APU_DMC_OUTPUT_STEP)
    {
      dmc->output_level -= APU_DMC_OUTPUT_STEP;
    }
  }
  dmc->shift_register >>= 1;

  if (dmc->bits_remaining > 0)
    dmc->bits_remaining--;

  if (dmc->bits_remaining == 0)
  {
    dmc->bits_remaining = APU_DMC_BITS_INITIAL;
    if (dmc->buffer_full)
    {
      dmc->shift_register = dmc->sample_buffer;
      dmc->buffer_full = 0;
      dmc->silence = 0;
    }
    else
    {
      dmc->silence = 1;
    }
  }
}

static NES_HOT void apu_quarter_frame(apu_t *apu)
{
  mix_dirty = 1;
  clock_pulse_envelope(&apu->pulse1);
  clock_pulse_envelope(&apu->pulse2);
  clock_noise_envelope(&apu->noise);

  if (apu->triangle.linear_reload_flag)
    apu->triangle.linear_counter = apu->triangle.linear.bits.reload_value;
  else if (apu->triangle.linear_counter > 0)
    apu->triangle.linear_counter--;
  if (!apu->triangle.linear.bits.control)
    apu->triangle.linear_reload_flag = 0;
}

static NES_HOT void apu_half_frame(apu_t *apu)
{
  mix_dirty = 1;
  if (apu->pulse1.length_counter > 0 && !apu->pulse1.duty.bits.length_halt)
    apu->pulse1.length_counter--;
  if (apu->pulse2.length_counter > 0 && !apu->pulse2.duty.bits.length_halt)
    apu->pulse2.length_counter--;
  if (apu->triangle.length_counter > 0 && !apu->triangle.linear.bits.control)
    apu->triangle.length_counter--;
  if (apu->noise.length_counter > 0 && !apu->noise.envelope.bits.length_halt)
    apu->noise.length_counter--;

  clock_pulse_sweep(&apu->pulse1);
  clock_pulse_sweep(&apu->pulse2);
}

static NES_HOT void apu_frame_counter_tick(apu_t *apu)
{
  apu->frame_cycle++;
  switch (apu->frame_cycle)
  {
  case APU_FRAME_STEP_7457:
  case APU_FRAME_STEP_22371:
    apu_quarter_frame(apu);
    break;
  case APU_FRAME_STEP_14913:
    apu_quarter_frame(apu);
    apu_half_frame(apu);
    break;
  case APU_FRAME_STEP_29829:
    if (!apu->frame_mode)
    {
      apu_quarter_frame(apu);
      apu_half_frame(apu);
      apu->frame_cycle = 0;
    }
    break;
  case APU_FRAME_STEP_37281:
    apu_quarter_frame(apu);
    apu_half_frame(apu);
    apu->frame_cycle = 0;
    break;
  default:
    break;
  }
}

unsigned char apu_read_status(apu_t *apu)
{
  unsigned char data = 0;
  if (apu->pulse1.length_counter > 0)
    data |= APU_STATUS_PULSE1_MASK;
  if (apu->pulse2.length_counter > 0)
    data |= APU_STATUS_PULSE2_MASK;
  if (apu->triangle.length_counter > 0)
    data |= APU_STATUS_TRIANGLE_MASK;
  if (apu->noise.length_counter > 0)
    data |= APU_STATUS_NOISE_MASK;
  if (apu->dmc.bytes_remaining > 0)
    data |= APU_DMC_STATUS_MASK;
  if (apu->dmc.irq_flag)
    data |= APU_FRAME_IRQ_MASK;
  return data;
}

NES_HOT unsigned char apu_get_pulse_output(pulse_channel_t *pulse)
{
  if (pulse->length_counter == 0 || pulse_is_muted(pulse))
    return 0;

  if (duty_table[pulse->duty.bits.duty_cycle][pulse->seq_step])
  {

    return pulse->duty.bits.constant_volume ? pulse->duty.bits.volume : pulse->env_decay;
  }
  return 0;
}

NES_HOT unsigned char apu_get_triangle_output(triangle_channel_t *tri)
{

  if (tri->timer_reload < APU_TRIANGLE_MIN_TIMER)
    return APU_TRIANGLE_MUTED_OUTPUT;
  return triangle_sequence[tri->seq_step];
}

NES_HOT unsigned char apu_get_noise_output(noise_channel_t *noise)
{
  if (noise->length_counter == 0 || (noise->shift_register & 1) != 0)
  {
    return 0;
  }
  return noise->envelope.bits.constant_volume ? noise->envelope.bits.volume : noise->env_decay;
}

static inline unsigned int timer_advance(unsigned short *timer, unsigned int reload, unsigned int c)
{
  unsigned int t = *timer;
  if (c <= t)
  {
    *timer = (unsigned short)(t - c);
    return 0;
  }
  c -= t + 1;
  unsigned int period = reload + 1;
  unsigned int extra = c / period;
  c -= extra * period;
  *timer = (unsigned short)(reload - c);
  return 1 + extra;
}

static inline unsigned char pulse_volume(const pulse_channel_t *pulse)
{
  return pulse->duty.bits.constant_volume ? pulse->duty.bits.volume : pulse->env_decay;
}

static inline unsigned char noise_volume(const noise_channel_t *noise)
{
  return noise->envelope.bits.constant_volume ? noise->envelope.bits.volume : noise->env_decay;
}

static inline void noise_shift(noise_channel_t *noise)
{
  unsigned short bit = (noise->shift_register & 1) ^
                       ((noise->shift_register >> (noise->period.bits.mode ? APU_NOISE_SHORT_MODE_SHIFT : APU_NOISE_LONG_MODE_SHIFT)) & 1);
  noise->shift_register >>= 1;
  noise->shift_register |= (bit << APU_NOISE_SHIFT_REGISTER_HIGH_BIT);
}

NES_HOT void apu_clock(apu_t *apu, int cpu_cycles)
{
  static unsigned char apu_cycle_accumulator = 0;

  int i = 0;
  while (i < cpu_cycles)
  {

    int k = cpu_cycles - i;

    const int pulse1_quiet = (apu->pulse1.length_counter == 0 || pulse_is_muted(&apu->pulse1) ||
                              pulse_volume(&apu->pulse1) == 0);
    const int pulse2_quiet = (apu->pulse2.length_counter == 0 || pulse_is_muted(&apu->pulse2) ||
                              pulse_volume(&apu->pulse2) == 0);
    const int tri_active = (apu->triangle.length_counter > 0 && apu->triangle.linear_counter > 0);
    const int tri_quiet = !tri_active || apu->triangle.timer_reload < APU_TRIANGLE_MIN_TIMER;
    const unsigned char noise_vol = noise_volume(&apu->noise);
    const int noise_quiet = (apu->noise.length_counter == 0 || noise_vol == 0);
    const int dmc_quiet = apu->dmc.silence && !apu->dmc.buffer_full && apu->dmc.bytes_remaining == 0;

    if (!apu->dmc.buffer_full && apu->dmc.bytes_remaining > 0)
      k = 0;
    if (!dmc_quiet && k > apu->dmc.timer)
      k = apu->dmc.timer;

    if (!tri_quiet && k > apu->triangle.timer)
      k = apu->triangle.timer;

    if (!pulse1_quiet)
    {
      int max_k = 2 * apu->pulse1.timer + (apu_cycle_accumulator == 1 ? 0 : 1);
      if (k > max_k)
        k = max_k;
    }
    if (!pulse2_quiet)
    {
      int max_k = 2 * apu->pulse2.timer + (apu_cycle_accumulator == 1 ? 0 : 1);
      if (k > max_k)
        k = max_k;
    }

    {
      unsigned int fc = apu->frame_cycle;
      unsigned int next;
      if (fc < APU_FRAME_STEP_7457)
        next = APU_FRAME_STEP_7457;
      else if (fc < APU_FRAME_STEP_14913)
        next = APU_FRAME_STEP_14913;
      else if (fc < APU_FRAME_STEP_22371)
        next = APU_FRAME_STEP_22371;
      else if (!apu->frame_mode && fc < APU_FRAME_STEP_29829)
        next = APU_FRAME_STEP_29829;
      else
        next = APU_FRAME_STEP_37281;
      int until = (next > fc) ? (int)(next - fc) - 1 : 0;
      if (k > until)
        k = until;
    }

    {
      int until = (int)((CPU_CLOCK_HZ - 1 - apu->pulse_hz) / APU_SAMPLE_RATE);
      if (k > until)
        k = until;
    }

    if (mix_dirty)
      k = 0;

    if (k > 0)
    {
      unsigned int pulse_ticks = (apu_cycle_accumulator == 1) ? (unsigned int)(k + 1) / 2 : (unsigned int)k / 2;
      unsigned int ev;

      ev = timer_advance(&apu->pulse1.timer, apu->pulse1.timer_reload, pulse_ticks);
      apu->pulse1.seq_step = (apu->pulse1.seq_step + ev) & APU_PULSE_SEQUENCE_MASK;
      ev = timer_advance(&apu->pulse2.timer, apu->pulse2.timer_reload, pulse_ticks);
      apu->pulse2.seq_step = (apu->pulse2.seq_step + ev) & APU_PULSE_SEQUENCE_MASK;

      ev = timer_advance(&apu->triangle.timer, apu->triangle.timer_reload, (unsigned int)k);
      if (tri_active)
        apu->triangle.seq_step = (apu->triangle.seq_step + ev) & APU_TRIANGLE_SEQUENCE_MASK;

      float mix_add;
      if (noise_quiet || (unsigned int)k <= apu->noise.timer)
      {
        ev = timer_advance(&apu->noise.timer, noise_period_table[apu->noise.period.bits.period], (unsigned int)k);
        while (ev--)
          noise_shift(&apu->noise);
        mix_add = mix_current * (float)k;
      }
      else
      {
        const unsigned int pulse_index = apu_get_pulse_output(&apu->pulse1) + apu_get_pulse_output(&apu->pulse2);
        const unsigned int tnd_base = APU_TND_TRIANGLE_WEIGHT * apu_get_triangle_output(&apu->triangle) +
                                      apu->dmc.output_level;
        const float mix_off = pulse_table[pulse_index] + tnd_table[tnd_base];
        const float mix_on = pulse_table[pulse_index] + tnd_table[tnd_base + APU_TND_NOISE_WEIGHT * noise_vol];
        const unsigned int reload = noise_period_table[apu->noise.period.bits.period];

        unsigned int left = (unsigned int)k;
        unsigned int seg = apu->noise.timer;
        int on = !(apu->noise.shift_register & 1);
        unsigned int on_cycles = on ? seg : 0;
        left -= seg;
        while (left > 0)
        {
          noise_shift(&apu->noise);
          on = !(apu->noise.shift_register & 1);
          seg = (left < reload + 1) ? left : reload + 1;
          if (on)
            on_cycles += seg;
          left -= seg;
          apu->noise.timer = (unsigned short)(reload - (seg - 1));
        }
        mix_add = mix_off * (float)((unsigned int)k - on_cycles) + mix_on * (float)on_cycles;
        mix_current = on ? mix_on : mix_off;
      }

      ev = timer_advance(&apu->dmc.timer, (unsigned short)(apu->dmc.timer_reload - 1), (unsigned int)k);
      while (ev--)
      {
        apu->dmc.shift_register >>= 1;
        if (apu->dmc.bits_remaining > 0)
          apu->dmc.bits_remaining--;
        if (apu->dmc.bits_remaining == 0)
        {
          apu->dmc.bits_remaining = APU_DMC_BITS_INITIAL;
          apu->dmc.silence = 1;
        }
      }

      apu_cycle_accumulator ^= (k & 1);
      apu->frame_cycle += k;
      apu->mix_sum += mix_add;
      apu->mix_count += k;
      apu->pulse_hz += (unsigned long)APU_SAMPLE_RATE * k;
      i += k;
      continue;
    }

    dmc_clock(&apu->dmc, apu->bus);

    apu_cycle_accumulator ^= 1;
    if (apu_cycle_accumulator == 0)
    {
      if (apu->pulse1.timer > 0)
      {
        apu->pulse1.timer--;
      }
      else
      {
        apu->pulse1.timer = apu->pulse1.timer_reload;
        apu->pulse1.seq_step = (apu->pulse1.seq_step + 1) & APU_PULSE_SEQUENCE_MASK;
        mix_dirty = 1;
      }

      if (apu->pulse2.timer > 0)
      {
        apu->pulse2.timer--;
      }
      else
      {
        apu->pulse2.timer = apu->pulse2.timer_reload;
        apu->pulse2.seq_step = (apu->pulse2.seq_step + 1) & APU_PULSE_SEQUENCE_MASK;
        mix_dirty = 1;
      }
    }

    if (apu->triangle.timer > 0)
      apu->triangle.timer--;
    else
    {
      apu->triangle.timer = apu->triangle.timer_reload;
      if (apu->triangle.length_counter > 0 && apu->triangle.linear_counter > 0)
      {
        apu->triangle.seq_step = (apu->triangle.seq_step + 1) & APU_TRIANGLE_SEQUENCE_MASK;
        mix_dirty = 1;
      }
    }

    if (apu->noise.timer > 0)
    {
      apu->noise.timer--;
    }
    else
    {
      apu->noise.timer = noise_period_table[apu->noise.period.bits.period];
      unsigned short bit = (apu->noise.shift_register & 1) ^
                           ((apu->noise.shift_register >> (apu->noise.period.bits.mode ? APU_NOISE_SHORT_MODE_SHIFT : APU_NOISE_LONG_MODE_SHIFT)) & 1);
      apu->noise.shift_register >>= 1;
      apu->noise.shift_register |= (bit << APU_NOISE_SHIFT_REGISTER_HIGH_BIT);
      mix_dirty = 1;
    }

    apu_frame_counter_tick(apu);

    if (mix_dirty)
    {
      mix_dirty = 0;
      unsigned char out1 = apu_get_pulse_output(&apu->pulse1);
      unsigned char out2 = apu_get_pulse_output(&apu->pulse2);
      unsigned char out_tri = apu_get_triangle_output(&apu->triangle);
      unsigned char out_noise = apu_get_noise_output(&apu->noise);

      mix_current = pulse_table[out1 + out2] +
                    tnd_table[APU_TND_TRIANGLE_WEIGHT * out_tri + APU_TND_NOISE_WEIGHT * out_noise +
                              apu->dmc.output_level];
    }
    float mixed = mix_current;

    apu->mix_sum += mixed;
    apu->mix_count++;

    apu->pulse_hz += APU_SAMPLE_RATE;
    if (apu->pulse_hz >= CPU_CLOCK_HZ)
    {
      apu->pulse_hz -= CPU_CLOCK_HZ;

      if (apu->buffer_index < APU_SAMPLES_PER_FRAME)
      {
        float x = apu->mix_sum / (float)apu->mix_count;

        float y1 = apu->hp1_k * (apu->hp1_out + x - apu->hp1_in);
        apu->hp1_in = x;
        apu->hp1_out = y1;
        float y2 = apu->hp2_k * (apu->hp2_out + y1 - apu->hp2_in);
        apu->hp2_in = y1;
        apu->hp2_out = y2;
        apu->lp_out += apu->lp_k * (y2 - apu->lp_out);

        float scaled = apu->lp_out * AUDIO_GAIN;
        if (scaled > SAMPLE_CLIP_MAX)
          scaled = SAMPLE_CLIP_MAX;
        if (scaled < SAMPLE_CLIP_MIN)
          scaled = SAMPLE_CLIP_MIN;

        apu->sample_buffer[apu->buffer_index++] = (signed short)scaled;
      }
      apu->mix_sum = 0.0f;
      apu->mix_count = 0;
    }
    i++;
  }
}