# Reaction Timer – STM32 Nucleo-F446RE

A simple reflex-testing game running on the **STM32 Nucleo-F446RE** board.
After a random delay the green LED lights up – press the blue button as fast as you can.
The board measures your reaction time with a hardware timer and prints the result over UART.

No extra components needed – only the board and a USB cable.

## How to play

1. Press the blue **USER** button – the game starts and asks you to get ready.
2. Wait. After a random time (1–4 s) the green LED **LD2** turns on.
3. Press the button as fast as possible.
4. Your reaction time and the best score are printed to the terminal.

Pressing the button **before** the LED lights up counts as a **false start**.

## Example output

> Game messages are in Polish.

```
=== TESTER REFLEKSU ===
Wcisnij przycisk, aby zaczac          // Press the button to start
Przygotuj sie...                      // Get ready...
Twoj czas: 241 ms                     // Your time: 241 ms
Rekord: 164 ms                        // Best: 164 ms
Wcisnij przycisk, aby zagrac ponownie // Press the button to play again

Przygotuj sie...
FALSTART! Za wczesnie.                // FALSE START! Too early.
```

## Game logic – state machine

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> WAITING: button pressed / draw random delay
    WAITING --> IDLE: button pressed (false start)
    WAITING --> GO: random delay elapsed / LED on, timer reset
    GO --> IDLE: button pressed / LED off, print time and record
```

Waiting is **non-blocking** (`HAL_GetTick()` comparison instead of `HAL_Delay()`),
so a false start can be detected at any moment.

## Hardware & peripherals

| Element | Pin / peripheral | Usage |
|---|---|---|
| LED LD2 | PA5 (BSP `LED2`) | "GO" signal |
| USER button B1 | PC13 (BSP `BUTTON_USER`) | player input, active low |
| USART2 | PA2 (TX) / PA3 (RX) | `printf` via ST-LINK Virtual COM Port, 115200 8N1 |
| TIM2 | internal clock | 32-bit counter, 1 µs resolution |

**Clock:** HSI 16 MHz → PLL → SYSCLK 84 MHz.
APB1 timer clock = 84 MHz, TIM2 prescaler = 83 → 1 MHz (1 tick = 1 µs).

## Concepts used

- GPIO output / input, edge detection, simple debouncing
- UART output with `printf` redirection (`__io_putchar`)
- Hardware timer configuration (prescaler, 32-bit counter)
- Finite state machine with `enum` + `switch`
- Non-blocking timing with `HAL_GetTick()`
- Pseudo-random numbers seeded from the timer value (`srand` / `rand`)

## Build & run

Requirements: **STM32CubeIDE** and **STM32CubeMX**.

1. Clone the repository:
   ```bash
   git clone https://github.com/kciepielowskii/reaction_timer.git
   ```
2. In STM32CubeIDE: *File → New → STM32 Project → Import STM32 Project → STM32CubeMX/STM32CubeIDE Project* and select the cloned folder.
3. Build (**Cmd/Ctrl+B**) and flash with **Run**.
4. Open a serial terminal at **115200 8N1**, e.g. on macOS:
   ```bash
   ls /dev/tty.usbmodem*
   screen /dev/tty.usbmodemXXXX 115200
   ```
   Exit `screen` with `Ctrl+A`, `K`, `Y`.
5. Press the black **RESET** button and play.

Peripheral configuration can be changed in `reaction_timer.ioc` with STM32CubeMX.
User code lives in `Core/Src/main.c` inside `USER CODE BEGIN / END` blocks.

## Possible extensions

- [ ] Button handling with EXTI interrupts (µs-accurate measurement)
- [ ] Statistics: average of last 5 attempts, false-start counter
- [ ] UART commands from PC (e.g. `r` – reset record)
- [ ] Buzzer driven by PWM
- [ ] OLED display (SSD1306, I2C) for standalone play
- [ ] Persistent record stored in Flash