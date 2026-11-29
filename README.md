# Reaction Timer – STM32 Nucleo-F446RE

A reflex-testing game running on the **STM32 Nucleo-F446RE** board.
After a random delay the green LED lights up and the buzzer sounds – press the blue button as fast as you can.
The board measures your reaction time with **µs precision** (hardware timer + button interrupt)
and shows the result on a **16×2 LCD** and over UART.

## Features

- Reaction time measured in an **EXTI interrupt** – accurate to 0.1 ms
- **16×2 LCD** (HD44780, 4-bit mode) – play without a computer
- **Active buzzer** with adjustable tone (PWM) – sound and/or light signal
- Result rating: *Blyskawica!* / *Bardzo dobrze!* / *Niezle.* / *Obudz sie!*
- Best-score record and **false-start counter**
- **2 s timeout** – "too slow" if you don't react
- **Series of 5 attempts** with summary: average, best and worst time
- Button **debouncing** (bounces on press and release are ignored)

## How to play

1. Press the blue **USER** button – the game asks you to get ready.
2. Wait. After a random time (1–4 s) the LED **LD2** lights up, the buzzer sounds and the LCD shows `>> TERAZ! <<`.
3. Press the button as fast as possible.
4. The LCD shows your time, the record and a rating.
5. After 5 attempts you get a summary of the series.

Pressing the button **before** the signal counts as a **false start**.
Not pressing within **2 s** ends the attempt as *too slow*.

### Sounds

| Event | Sound |
|---|---|
| Power-up / reset | short beep |
| GO signal | continuous tone until the button is pressed |
| False start | 2 short beeps |
| Too slow (2 s) | 2 beeps |

## LCD screens

> Game messages are in Polish.

| Situation | Line 1 | Line 2 |
|---|---|---|
| Start | `TESTER REFLEKSU` | `Wcisnij przycisk` *(press the button)* |
| Waiting | `Przygotuj sie...` *(get ready)* | |
| Signal | `   >> TERAZ! <<` *(now!)* | |
| Result | `231.4ms R:198.2` *(time, record)* | `Bardzo dobrze!` *(very good)* |
| False start | `FALSTART!` | `Falstarty: 2` *(false starts)* |
| Timeout | `Za wolno!` *(too slow)* | `Minely 2 sekundy` *(2 s passed)* |
| Series summary | `Sred: 243.1 ms` *(average)* | `Min198 Max301ms` |

## Example UART output

```
=== TESTER REFLEKSU ===
Wcisnij przycisk, aby zaczac
Przygotuj sie...
Twoj czas: 231.4 ms  -> Bardzo dobrze!
Nowy rekord!
Rekord: 231.4 ms
Falstarty: 0
Proba 1/5
Wcisnij przycisk, aby zagrac ponownie

...

===== PODSUMOWANIE SERII =====
  Proba 1: 231.4 ms
  Proba 2: 198.2 ms
  Proba 3: 265.0 ms
  Proba 4: 301.7 ms
  Proba 5: 219.3 ms
  Srednia:   243.1 ms  -> Bardzo dobrze!
  Najlepszy: 198.2 ms
  Najgorszy: 301.7 ms
==============================
```

## Game logic – state machine

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> WAITING: button pressed / draw random delay 1–4 s
    WAITING --> IDLE: button pressed / false start
    WAITING --> GO: delay elapsed / reset TIM2, LED + buzzer on
    GO --> IDLE: button pressed / show time, rating, record
    GO --> IDLE: 2 s elapsed / too slow
```

- The button interrupt stores the **TIM2 counter value at the exact moment of the press**,
  so the main loop timing does not affect the result.
- Waiting is **non-blocking** (`HAL_GetTick()` comparison), so a false start can be detected at any moment.

## Wiring

### LCD 16×2 (HD44780, without I²C module)

| LCD pin | Name | Connect to |
|---|---|---|
| 1 | VSS | GND |
| 2 | VDD | 5V |
| 3 | V0 | middle pin of 10 kΩ potentiometer (outer pins to 5V and GND) |
| 4 | RS | **D8** (PA9) |
| 5 | RW | GND |
| 6 | E | **D9** (PC7) |
| 7–10 | D0–D3 | not connected |
| 11 | D4 | **D4** (PB5) |
| 12 | D5 | **D5** (PB4) |
| 13 | D6 | **D6** (PB10) |
| 14 | D7 | **D7** (PA8) |
| 15 | A | 5V through **330 Ω** resistor |
| 16 | K | GND |

### Active buzzer

```
D10 (PB6) ──── [330 Ω] ──── (+) BUZZER (−) ──── GND
```

### Parts list

- STM32 Nucleo-F446RE + USB cable
- LCD 16×2 (HD44780)
- 10 kΩ potentiometer (LCD contrast)
- Active buzzer
- 2 × 330 Ω resistors
- Breadboard and jumper wires

## Peripherals

| Element | Pin / peripheral | Usage |
|---|---|---|
| LED LD2 | PA5 (BSP `LED2`) | GO signal |
| USER button B1 | PC13 (BSP `BUTTON_USER`) | player input, EXTI interrupt, active low |
| USART2 | PA2 / PA3 | `printf` via ST-LINK Virtual COM Port, 115200 8N1 |
| TIM2 | internal clock | 32-bit counter, 1 µs resolution – reaction time |
| TIM4 CH1 | PB6 (D10) | PWM for the buzzer |
| DWT cycle counter | Cortex-M4 core | µs delays for the LCD driver |
| GPIO | PA8, PA9, PB4, PB5, PB10, PC7 | LCD data and control lines |

**Clock:** HSI 16 MHz → PLL → SYSCLK 84 MHz.
APB1 timer clock = 84 MHz, prescaler = 83 → 1 MHz (1 tick = 1 µs) for TIM2 and TIM4.

## Configuration

Settings at the top of `Core/Src/main.c` (`USER CODE BEGIN PD`):

| Define | Default | Meaning |
|---|---|---|
| `TIMEOUT_US` | `2000000` | time limit for reaction (µs) |
| `LICZBA_PROB` | `5` | attempts in one series |
| `DEBOUNCE_MS` | `20` | button debounce time |
| `BUZZ_TON_HZ` | `300` | buzzer tone: `0` = native high pitch, `100–600` = lower buzz |
| `TRYB_SYGNALU` | `2` | GO signal: `0` = LED only, `1` = sound only, `2` = both |

Tip: play one series with `TRYB_SYGNALU 0` (light) and one with `1` (sound) and compare the averages –
reaction to sound is usually 30–50 ms faster.

## Concepts used

- GPIO output / input, **EXTI interrupts** and debouncing
- Sharing data between ISR and main loop (`volatile`)
- UART output with `printf` redirection (`__io_putchar`)
- Hardware timers: 32-bit counter (TIM2) and **PWM** (TIM4)
- **HD44780 LCD driver** written from scratch (4-bit mode)
- µs delays with the **DWT cycle counter**
- Finite state machine with `enum` + `switch`
- Non-blocking timing with `HAL_GetTick()`
- Arrays and statistics (average, min, max)
- Pseudo-random numbers seeded from the timer value (`srand` / `rand`)

## Build & run

Requirements: **STM32CubeIDE**.

1. Clone the repository:
   ```bash
   git clone https://github.com/kciepielowskii/reaction_timer.git
   ```
2. In STM32CubeIDE: *File → Import → General → Existing Projects into Workspace* and select the cloned folder.
3. Connect the LCD and buzzer as shown in [Wiring](#wiring).
4. Build (**Cmd/Ctrl+B**) and flash with **Run**.
5. Optional – open a serial terminal at **115200 8N1**, e.g. on macOS:
   ```bash
   screen /dev/cu.usbmodem* 115200
   ```
   Exit `screen` with `Ctrl+A`, `K`, `Y`.
6. Press the black **RESET** button, adjust LCD contrast with the potentiometer and play.

User code lives in `Core/Src/main.c` inside `USER CODE BEGIN / END` blocks,
so it survives code regeneration in STM32CubeMX (`reaction_timer.ioc`).

## Photos

![Setup](images/setup.jpg)

| Start screen | Result |
|---|---|
| ![Start](images/lcd_start.jpg) | ![Result](images/lcd_result.jpg) |

## Possible extensions

- [x] Button handling with EXTI interrupts (µs-accurate measurement)
- [x] Statistics: series of 5 attempts, false-start counter
- [x] Buzzer driven by PWM
- [x] LCD display for standalone play
- [ ] "Press again" prompt on the LCD after 2 s
- [ ] Go/No-Go mode (double blink = don't press)
- [ ] UART commands from PC (e.g. `r` – reset record)
- [ ] Two-player mode with a second button
- [ ] Persistent record stored in Flash
- [ ] Bluetooth (HC-05) – results on a phone
