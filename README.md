# LUNA_GAME_STM32F429DISCOVERY
is a real-time embedded two-stage arcade game written in C for the **STM32F429** microcontroller
# 🌕🚀 LUNA GAME V1.1 — Embedded Lunar Rover Expedition for STM32F429

**Author:** AVKROBOTICS  
**Location:** Kyiv, Ukraine (2026)  
**Platform:** STMicroelectronics **STM32F429xx** (ARM Cortex-M4F @ 160 MHz, FreeRTOS, SPI5 TFT LCD 320×240, SPI4/FatFs, I2S2 Procedural Audio)

---

## 📖 Overview

**LUNA GAME V1.1** is a real-time embedded lunar expedition and rover racing game written in C for the **STM32F429** microcontroller without external graphics accelerators or audio decoder chips:

1. **Pre-Mission SD Config & Lunokhod Hangar (`moon_menu.c`):**
   * Interactive radio-button menu to load custom mission presets (`DEFAULT`, `MOON1.TXT`–`MOON4.TXT`) from a **FAT32 microSD card** with real-time FatFs diagnostics and a 20-second hardware watchdog (`SDMenu_WatchdogTick1ms`).
   * Rover selection screen featuring live previews of **5 selectable Lunokhods** (`vazdehod1`–`vazdehod5`).
2. **Sector 1 — Lunar Touchdown (`moon_sectors.c`):**
   * Full-screen (`320×240`) lunar terrain (`luna_grand.h`) with a 180°-rotated landing shuttle (`shatl_luna.h`) descending smoothly to the center of the Moon, kicking up a **500-pixel cloud of gray lunar dust** upon touchdown.
3. **Sector 2 — Ramp Disembarkation (`moon_sectors.c`):**
   * Side-view landing shuttle (`hatl_grand.h`) deploying a 20-pixel sloped ramp as the rover (`vazdehod_grand.h`) drives down onto the lunar surface.
4. **Sectors 3–6 — 92-Second Lunar Surface Race & Hazards (`moon_race.c` & `moon_collisions.c`):**
   * 3-lane medium-dark gray lunar track (`0x39E7`) with light-gray borders (`0x9CF3`) and classic black-and-white checkered Start/Finish lines.
   * **4 faster AI rival rovers** overtaking the player and exploding upon hitting surface hazards.
   * **6 Interactive Lunar Hazards & Collisions:**
     * *Craters (`krater.h`):* High-contrast craters that destroy rival rovers and turn the player's rover into scrap metal.
     * *Diagonal Meteor Showers (`meteor.h`):* Random meteor impacts across the track; hitting the player triggers a **mini-astronaut welding repair sequence** (`astro_repair.h`).
     * *Alien Dragon Ambush (`dragon.h`):* Emerges near the center of the road and breathes a 45° cone of fire, followed by an astronaut repair.
     * *Asteroid & Lava Flood (`asteroid_luna.h` + `lava.h`):* Giant asteroid impact flooding the upper half of the road with molten lava (leaving only the bottom lane safe).
     * *Laser Turret Gauntlet (`turret.h`):* 3 automated surface turrets firing diagonal laser bolts across the track in Sector 6.
5. **Sector 7 — Lunar Cosmoport & Credits (`moon_sectors.c`):**
   * Full-width (`320×180`) Lunar Cosmoport (`luna_cosmoport.h`) docking sequence, followed by a final credits screen featuring a **240×80 panorama of Kyiv Pechersk Lavra** (`lavra1.h`) before automatic system reset.

---

## 🛠️ Hardware Specifications

| Component | Interface / Pinout | Technical Details |
| :--- | :--- | :--- |
| **Microcontroller** | **STM32F429xx** | ARM Cortex-M4F @ **160 MHz**, 2048 KB Flash, 256 KB SRAM |
| **Display** | **SPI5** (`PF7` SCK, `PF9` MOSI) + GPIO (`CS`, `DC`, `RST`) | **320×240 TFT LCD** in **RGB565** (16-bit color) with dirty-rectangle rendering |
| **Storage** | **SPI4** + **FatFs** | Reads level parameters (`g_moon_cfg`) from a microSD card at boot |
| **Audio** | **I2S2 + DMA** | Real-time procedural 15-effect sound synthesizer (`sound_fx.c`) |
| **Controls** | **GPIOA** (`PA0`, `PA1`, `PA2`) | User button `PA0` + active-low tactile buttons `PA1`/`PA2` (`GPIO_PULLUP`) |

### microSD Card Module Wiring (`SPI4` on STM32F429I-DISC1 / MB1075B)

| microSD Module Pin | STM32F429 (MB1075B) Pin | Functional Description |
| :--- | :--- | :--- |
| **VCC / 3.3V** | `3V3` | 3.3 V power supply for the SD card |
| **GND** | `GND` | Common ground |
| **SCK / CLK** | `PE2` (`SPI4_SCK`) | SPI serial clock signal |
| **MISO / DO** | `PE5` (`SPI4_MISO`) | Data output from SD card to STM32 |
| **MOSI / DI** | `PE6` (`SPI4_MOSI`) | Data input from STM32 to SD card |
| **CS / SS** | `PE4` (`GPIO_Output`) | SD card Chip Select (active-low) |

### Audio Output (`I2S2` Procedural Sound Synthesizer)

| Audio Signal | STM32F429 (MB1075B) Pin | Speed / Mode | Functional Description |
| :--- | :--- | :--- | :--- |
| **I2S2_WS** | `PB12` | `VERY HIGH` | I2S Word Select (Left/Right channel clock) |
| **I2S2_CK** | `PB13` | `VERY HIGH` | I2S Serial Bit Clock |
| **I2S2_SD** | `PC3` | `VERY HIGH` | I2S Serial Audio Data output (`sound_fx.c`) |
| **GND** | `GND` | Ground | Common audio ground reference |

---

## 🎮 Controls

| Button / Pin | SD Config & Rover Menus | Sectors 3–6: Lunar Surface Race |
| :--- | :--- | :--- |
| **`PA0` (User B1)** | Load selected SD config / Start mission | — |
| **`PA1` (Down / Next)** | Next config file / Next Lunokhod | Steer **Down** (`+Y`, lower lanes) |
| **`PA2` (Up / Prev)** | Previous config file / Previous Lunokhod | Steer **Up** (`-Y`, upper lanes) |

---

## 📸 Schematic & Assembled Hardware Preview
| assembled board,  STM32F429 DISCO display, external buttons, and SD, with audio decoder chips DAC I2S UDA1334 | 
| :---: |
| ![Hardware Setup](docs/board.jpg) | 

| Display 1: Choosing a lunar rover | Display 2: Moon landing |  Display 4: The lunar rover rolls off the lander | 
| :---: | :---: | :---: |
| ![Screen 1](docs/select_car.jpg) |![ Screen 2](docs/display_start.jpg) | ![ Screen 3](docs/display_1.jpg) |

| Display 5: Start of the lunar rover race | Display 6: An asteroid crashes into the Moon |  Display 7: The moon dragon attacks| 
| :---: | :---: | :---: |
| ![Screen 5](docs/display_2.jpg) |![ Screen 6](docs/display_3.jpg) | ![ Screen 7](docs/display_end.jpg) |




## 📂 Project File Structure

```text
Projekt30/
├── Core/
│   ├── Inc/
│   │   ├── main.h                  # MCU pin definitions and HAL initialization headers
│   │   ├── display_task.h          # Low-level SPI5 ILI9341 primitives & font renderers
│   │   ├── moon_common.h           # Shared screen constants (320x240), colors & object API
│   │   ├── moon_menu.h             # SD card configuration structure (g_moon_cfg) & menu API
│   │   ├── moon_collisions.h       # Crater, meteor repair, dragon fire & lava collision API
│   │   ├── moon_sectors.h          # Landing, ramp disembark, cosmoport & credits API
│   │   ├── moon_race.h             # Main lunar expedition entry point
│   │   ├── sound_fx.h              # SoundEffect_t enum (15 procedural audio effects)
│   │   ├── vazdehod1.h .. 5.h      # 5 selectable top-view Lunokhod sprites
│   │   ├── vazdehod_grand.h        # Side-view rover sprite for ramp & cosmoport scenes
│   │   ├── luna_grand.h            # Full-screen lunar landing terrain sprite
│   │   ├── shatl_luna.h            # Top-view landing shuttle sprite
│   │   ├── hatl_grand.h            # Side-view landed shuttle sprite (150x127)
│   │   ├── krater*.h, meteor.h     # Surface craters & diagonal meteor sprites
│   │   ├── dragon.h, astro_repair.h# Alien dragon & welding repair astronaut sprites
│   │   ├── asteroid_luna.h, lava.h # Giant asteroid & molten lava flood sprites
│   │   ├── turret.h                # Automated surface laser turret sprite
│   │   ├── luna_cosmoport.h        # Lunar Cosmoport base sprite
│   │   └── lavra1.h                # Kyiv Pechersk Lavra panorama (240x80 RGB565)
│   │
│   └── Src/
│       ├── main.c                  # Clock setup (160 MHz), peripheral init, RTOS startup
│       ├── freertos.c              # FreeRTOS tasks (displayTask, audioTask, rtcTask)
│       ├── display_task.c          # Hardware SPI5 rectangle fill & 8x12 / 12x18 font engine
│       ├── moon_menu.c             # FatFs SD parser (MOON1..4.TXT) & Lunokhod hangar UI
│       ├── moon_objects.c          # 8-bit/16-bit sprite blitters, road, craters & explosions
│       ├── moon_collisions.c       # Scripted hazard animations & astronaut repair scenes
│       ├── moon_sectors.c          # Sector 1 landing, Sector 2 ramp, Sector 7 base & credits
│       ├── moon_race.c             # Sectors 3–6 main 92-second surface race state machine
│       └── sound_fx.c              # Procedural waveform generator for all 15 sound effects
│
├── FATFS/                          # FatFs middleware & SPI4 disk I/O driver
├── Middlewares/Third_Party/FreeRTOS/ # CMSIS-RTOS v2 kernel
└── README.md                       # Project documentation
```

---

## 💾 SD-Card Configuration (`g_moon_cfg`)

Place up to four mission configuration files in the root directory of a **FAT32-formatted** microSD card to customize race duration, track colors, rover speed, and hazard frequency without recompiling the firmware (built-in defaults are used automatically if `DEFAULT` is chosen or no SD card is inserted):

* **Supported Configuration Files:**
  * `MOON1.TXT` — Mission 1 preset
  * `MOON2.TXT` — Mission 2 preset
  * `MOON3.TXT` — Mission 3 preset
  * `MOON4.TXT` — Mission 4 preset

### Example Configuration File (`MOON1.TXT`)

```ini
RACE_TIME=92
ROAD_COLOR=0x39E7
SKY_COLOR=0x0000
ROVER_SPEED=5
RIVAL_SPEED=4
CRATER_FREQ=75
METEOR_COUNT=4
TURRET_INTERVAL=10
```

### Parameter Definitions

| Parameter | Default | Valid Range | Functional Impact in Gameplay |
| :--- | :---: | :---: | :--- |
| `RACE_TIME` | `92` | `20 .. 250` (sec) | Total duration of the lunar surface race (Sectors 3–6) in seconds. |
| `ROAD_COLOR` | `0x39E7` | `0x0001 .. 0xFFFE` | Lunar track surface color (`RGB565` hex). |
| `SKY_COLOR` | `0x0000` | `0x0000 .. 0xFFFE` | Upper lunar sky/space background color (`0x0000` = deep space black). |
| `ROVER_SPEED` | `5` | `3 .. 9` | Track scroll speed and vertical steering step of the player's Lunokhod. |
| `RIVAL_SPEED` | `4` | `2 .. 8` | Lane-switching speed of the 4 AI rival rovers. |
| `CRATER_FREQ` | `75` | `25 .. 200` | Spawn interval for surface craters (`krater.h`). |
| `METEOR_COUNT` | `4` | `0 .. 8` | Base meteor shower count in Sector 3 (`meteor.h`). |
| `TURRET_INTERVAL` | `10` | `5 .. 25` (ticks) | Firing interval of the 3 laser turrets in Sector 6 (`10` ticks = `1.0 sec`). |

---

## 🔧 Build & Flash Instructions

1. Open the project in **STM32CubeIDE** (or build via `arm-none-eabi-gcc`).
2. Ensure **Hard-Float ABI** (`-mfpu=fpv4-sp-d16 -mfloat-abi=hard`) and FreeRTOS heap size (`configTOTAL_HEAP_SIZE = 32768`) are enabled.
3. Build the target (`Ctrl+B`) to generate `.elf` and `.bin` images.
4. Flash the resulting firmware onto your **STM32F429** board via **ST-LINK**.

---

## 📜 License & Credits

Developed by **AVKROBOTICS** — Kyiv, Ukraine, 2026.  
