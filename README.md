# Mnemu

**Mnemu** (*Mnemo* + *emu*) is a collection of retro video game console emulators written in **C**. The name comes from **Mnemosyne**, the Greek goddess of memory: the goal is to preserve the memory of the consoles that shaped a generation and bring them back to life, both on PC and on small hardware like the ESP32.

The first core is **Mnemu NES**, which emulates the **Nintendo Entertainment System**. It runs on two platforms:

- **PC (Windows)**: SDL2 window, keyboard input and sound.
- **ESP32**: handheld console with an ST7789 display, physical buttons and sound through the built-in DAC, running at **60 fps with audio**.

Both platforms are built from the same **PlatformIO (pioarduino)** project. The emulator core (`src/nes`) is shared; only each platform's frontend is different.

> This project uses **[Anemoia-ESP32](https://github.com/Shim06/Anemoia-ESP32)** by **Shim06**, an NES emulator for the ESP32 written in C++, as its main reference. Mnemu is an independent implementation in **C** that studied Anemoia for architecture and ESP32 optimization ideas.

---

## Consoles

| Core | Console | Status |
|---|---|---|
| **Mnemu NES** | Nintendo Entertainment System | working (PC and ESP32) |
| Mnemu GB | Game Boy / Game Boy Color | planned |

## Mnemu NES features

- **6502 CPU**, executed per instruction, with per-scanline cycle timing.
- **Scanline-based PPU**:
  - background and sprites with sprite 0 hit;
  - left 8-pixel clipping (PPUMASK);
  - output in **8-line bands** of palette indices, so the screen can be sent piece by piece.
- **5-channel APU**: 2 pulse, triangle, noise and DMC.
  - non-linear mixer (NESdev lookup tables);
  - TV filters: 90 Hz and 440 Hz high-pass, 14 kHz low-pass;
  - "cycle skipping": advances at once through the cycles where the sound doesn't change.
- **Mappers**:
  - `000` (NROM)
  - `001` (MMC1)
  - `004` (MMC3, with scanline IRQ)
- **ROM read straight from memory**: on the ESP32 the ROM lives in flash, embedded in the firmware. Bank switching is just a pointer change, with no copying and no file reads.
- **ESP32 dual-core split**:
  - **core 1:** CPU + PPU;
  - **core 0:** audio (APU + I2S) and display (RGB565 conversion + SPI with DMA).

---

## Project structure

```
mnemu/
├── platformio.ini            # both targets: esp32dev and pc
├── scripts/
│   ├── lto.py                # enables LTO when linking the ESP32 build
│   └── pc_tools.py           # links SDL2 statically on PC and adds the "Play" task
├── data/                     # ROMs (.nes) — not included in the repository
└── src/
    ├── nes/                  # Mnemu NES core (shared by PC and ESP32)
    │   ├── cpu6502.c/.h, ppu.c/.h, apu.c/.h
    │   ├── bus.c/.h, memory.c/.h, controller.c/.h
    │   ├── cartridge.c/.h, mapper.c/.h
    │   ├── nes.c/.h          # emulator API (what the frontends use)
    │   ├── nes_platform.h    # ESP32 macros (IRAM) and core profiling
    │   └── mappers/          # mapper_000, mapper_001, mapper_004
    ├── pc/                   # PC frontend (SDL2)
    │   ├── config.h          # default ROM, window, audio
    │   ├── main.c
    │   ├── video.c/.h        # window and texture
    │   ├── audio.c/.h        # SDL audio buffer
    │   └── input.c/.h        # keyboard and ROM drag-and-drop
    └── esp32/                # ESP32 frontend (Arduino)
        ├── config.h          # display, tasks, audio, button pins, ROM
        ├── main.cpp
        ├── display.cpp/.h    # TFT_eSPI + DMA on core 0
        ├── audio.cpp/.h      # APU + I2S + DAC on core 0
        ├── input.cpp/.h      # buttons
        ├── rom.cpp/.h        # ROM embedded in the firmware
        ├── frame_pacer.cpp/.h  # locks to 60 fps
        └── profiler.cpp/.h   # timings on the serial monitor
```

The frontends only use the `nes.h` API:

```c
nes_init(&nes);
nes_set_video_callback(&nes, on_band);        // receives 8-line bands
nes_load_rom(&nes, "data/game.nes");          // PC: from a file
nes_load_rom_memory(&nes, rom, rom_size);     // ESP32: ROM in flash
nes_set_buttons(&nes, 0, buttons);
nes_run_frame(&nes);                          // one full frame
```

Each platform's settings live in its own `config.h`, not in `main`.

---

## Requirements

- [VS Code](https://code.visualstudio.com/) with the **PlatformIO IDE** extension.
- The ESP32 platform is downloaded automatically from `platformio.ini`: [pioarduino 54.03.21](https://github.com/pioarduino/platform-espressif32), with Arduino-ESP32 3.2.x and ESP-IDF 5.4.
- For PC: [MSYS2](https://www.msys2.org/) with the **UCRT64** environment. In the **MSYS2 UCRT64** terminal:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL2
```

  Then add `C:\msys64\ucrt64\bin` to the Windows `PATH`, so PlatformIO can find `gcc`.

  SDL2 is only needed to **build**. It is linked statically into the `.exe`, so anyone who just **runs** the emulator needs neither MSYS2 nor `SDL2.dll`.

Pick the target in the VS Code status bar: `env:esp32dev` or `env:pc`.

---

## Building for PC

1. **Environment:** select `env:pc` in the status bar.
2. **✓ Build:** compiles. SDL2 is linked into the `.exe` (static linking), so `SDL2.dll` is not needed.
3. **Run:** from **Project Tasks → pc → Custom → Play**, or from the terminal:

```
pio run -e pc
.pio\build\pc\program.exe data\smb3.nes
```

With no argument, the emulator opens the default game (`ROM_PATH` in `src/pc/config.h`). You can also **drag a `.nes` file into the window** to switch games on the fly.

`program.exe` is a single file: you can copy it to another Windows computer and run it directly.

### SDL2 settings

The SDL2 linking is set up in `scripts/pc_tools.py`:

- **`SDL_ROOT`:** the MSYS2 UCRT64 folder (default: `C:/msys64/ucrt64`). Change it if MSYS2 is installed somewhere else.
- **`-static`:** links SDL2 and the gcc runtime into the `.exe`.
- **`-mconsole`:** keeps a console open alongside the game, so you can see the `printf` output. Use `-mwindows` to open only the game window.
- **Windows libraries** (`dinput8`, `winmm`, `setupapi`...): the ones SDL2 uses internally. If a newer SDL2 version needs others, run `sdl2-config --static-libs` in the MSYS2 UCRT64 terminal to get the exact list.

### Controls

| NES | Keyboard |
|---|---|
| A | X |
| B | Z |
| Select | Right Shift |
| Start | Enter |
| D-pad | Arrow keys |
| Reset | F1 |

---

## Building for ESP32

### Hardware

| Part | Model used |
|---|---|
| Board | ESP32-WROOM-32 DevKit (30 pins, CP2102, USB-C) |
| Display | ST7789V 2.8" 240×320, SPI, no touch |
| Buttons | 8 × 12×12 mm tactile buttons |
| Amplifier | PAM8403 |
| Speaker | 32 Ω 0.5 W, 36 mm |
| Audio filter | 10 kΩ and 1 kΩ resistors, 1 to 10 µF capacitor |

### Wiring

**ST7789 display (SPI, 80 MHz)**: pins are set in `platformio.ini` `build_flags` (`-DTFT_...`).

| Display | GPIO |
|---|---|
| SDA / MOSI | 23 |
| SCL / SCK | 18 |
| CS | 5 |
| DC | 2 |
| RST | 4 |
| VCC | 3V3 |
| GND | GND |
| BL (backlight) | 3V3 |

**Buttons** (one leg to the GPIO, the other to GND; the pull-up is internal): pins are set in `src/esp32/config.h`.

| Button | GPIO |
|---|---|
| A | 13 |
| B | 21 |
| Select | 22 |
| Start | 19 |
| Up | 32 |
| Down | 33 |
| Left | 27 |
| Right | 14 |

**Sound** (built-in DAC on GPIO 25 → PAM8403)

```
GPIO25 ──[10k]──┬──( − cap + )── L in  (PAM8403)
                │
              [1k]                     PAM8403 5V  ── ESP32 VIN
                │                      PAM8403 GND ── GND
               GND                     PAM8403 G   ── GND
                                       L+ / L−     ── speaker
```

- The speaker goes **between L+ and L−**. Neither of them goes to GND, because the PAM8403 output is bridged (BTL).
- If the capacitor is electrolytic, its **negative** leg goes to the resistor side.
- The digital volume is `AUDIO_VOLUME` in `src/esp32/config.h`.

### Adding the ROM

The ROM is **embedded in the firmware**:

1. Copy the game to `data/`, for example `data/kirby.nes`.
2. Point to the file in `platformio.ini`:
   ```ini
   board_build.embed_files =
     data/kirby.nes
   ```
3. In `src/esp32/config.h`, the symbol names follow the file path (`/` and `.` become `_`):
   ```c
   #define ROM_SYMBOL_START "_binary_data_kirby_nes_start"
   #define ROM_SYMBOL_END "_binary_data_kirby_nes_end"
   ```

To switch games, change the file in `platformio.ini` and these two names.

### Build and upload

1. **Environment:** select `env:esp32dev` in the status bar.
2. **✓ Build:** compiles.
3. **→ Upload:** compiles and flashes, ROM included. Close the Serial Monitor first.
4. **🔌 Serial Monitor:** shows fps and timings (115200 baud).

From the terminal:

```
pio run -e esp32dev -t upload
pio device monitor
```

### Why these settings

- **`huge_app.csv`:** 3 MB app partition. The default is 1.25 MB, which can't fit the code plus the ROM.
- **`-O3` + LTO on the emulator code only** (`build_src_flags` + `scripts/lto.py`): took it from ~46 to ~52 fps on its own; the rest of the way to 60 came from PPU and APU optimizations.
- **80 MHz SPI:** at 40 MHz, the display transfer alone caps it at ~42 fps.
- **APU on core 0, paced by I2S:** `i2s_write` blocks until there is room, so the sound always plays at the right speed, even if a frame runs late.

---

## Performance profiling (ESP32)

Both options go in the `[env:esp32dev]` `build_flags`:

| Option | What it shows |
|---|---|
| `-DNES_PROFILE` | fps, frame time, worst frame, late frames, display, APU |
| `-DNES_CORE_PROFILE` | splits core 1 into 6502 CPU, PPU background, PPU sprites and end of line |

Example (Kirby's Adventure, ESP32 at 240 MHz):

```
60.1 fps | quadro 15.13 ms (pior 15.98, atrasados 0) | emulador 14.62 ms | copia faixa 0.50 ms | video (nucleo 0) 2.42 ms | APU (nucleo 0) 5.88 ms
   nucleo 1: CPU 6502 6.84 ms | PPU fundo 6.40 ms | PPU sprites 1.04 ms | PPU fim de linha 0.35 ms
```

For final use, remove both lines; the monitor will then show only the fps.

---

## Roadmap

- [ ] Optimize the PPU background renderer (4 pixels at a time)
- [ ] Skip CPU idle loops
- [ ] More mappers (002, 003, 007...)
- [ ] **Save states**: save and load the game state at any time (CPU, PPU, APU, RAM and mapper)
- [ ] **microSD card on the ESP32**:
  - store games (`.nes`) on the card instead of embedding the ROM in the firmware;
  - on-screen menu to pick a game;
  - store save states and battery saves (`.sav`, the cartridge SRAM used by games like Zelda)
- [ ] **Mnemu GB**: Game Boy / Game Boy Color in the same project

---

## ROMs

This repository **does not include any ROMs**. Use dumps of cartridges you own.

---

## Credits

- **[Anemoia-ESP32](https://github.com/Shim06/Anemoia-ESP32)** by Shim06: main reference for the ESP32 architecture.
- **[NESdev Wiki](https://www.nesdev.org/wiki/)**: NES hardware documentation (CPU, PPU, APU, mappers).
- **[SDL2](https://www.libsdl.org/)**: video, audio and keyboard for the PC version (zlib license).

## License

This project is licensed under the GNU General Public License v3.0 - see the [LICENSE](LICENSE) file for more details.