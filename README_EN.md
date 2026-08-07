# Digital Clock / 电子钟

**English** | [简体中文](README.md)

This repository presents a digital-clock project through two implementations: an embedded version built on **STM32F103**, and an **8086 assembly** simulation. Both solve the same core problem—timekeeping, display, button interaction, and alarm handling—while illustrating MCU peripheral coordination and low-level I/O programming from two perspectives.

> Only reproducible source code and project configuration are published. Original reports are intentionally excluded because they contain personally identifiable information. No presentation slides or demo videos were found in the project files.

## Highlights

- Maintains `HH:MM:SS` with a TIM1 interrupt on STM32F103, including 24-hour rollover and a stop boundary.
- Drives a six-digit seven-segment display by multiplexing: PB0–PB7 output segment data and PB8–PB13 select digits.
- Uses external interrupts for start, reset, time-unit selection, and time adjustment; receives a six-digit `HHMMSS` alarm setting over UART.
- Activates a buzzer at the alarm time and turns it off after five seconds; two LEDs indicate the running/stopped state.
- Includes an 8086 simulation using an 8259 interrupt controller, 8255 parallel I/O, seven-segment displays, and an alarm lamp for comparison with the MCU version.

## Implementations

| Implementation | Platform | Main mechanisms | Entry point |
| --- | --- | --- | --- |
| STM32 | STM32F103, STM32CubeMX, Keil MDK-ARM | TIM1, GPIO interrupts, USART, multiplexed display | [main.c](电子钟——STM32/【项目代码】电子钟STM32/F103-7SEG/STM32-7SEG/Core/Src/main.c) |
| 8086 | Proteus 8086 simulation | 8259 timer interrupt, 8255 I/O, segment display, alarm output | [main.asm](电子钟——汇编语言版/【项目代码】电子钟/8086_1/main.asm) |

## STM32 Version

The clock starts at `00:00:00`. The start button enables a one-second TIM1 update; after `23:59:59`, it resets to zero and stops. The main loop continuously refreshes the six display digits. UART accepts exactly six ASCII digits for an alarm time, for example `081530` for `08:15:30`.

| I/O | Pin(s) | Function |
| --- | --- | --- |
| Segment data | PB0–PB7 | Seven-segment encoding for digits 0–9 |
| Digit select | PB8–PB13 | Six-digit multiplex scan |
| Start | PA14 | Starts timekeeping |
| Reset/stop | PA15 | Clears time and stops |
| Unit select | PA4 | Cycles seconds, minutes, and hours |
| Adjust | PA5 / PA6 | Increment/decrement selected unit with wraparound |
| Speed control | PA2 / PA3 | Multiplies/divides TIM1 auto-reload value by 10 |
| UART | PA9 / PA10 | Receives `HHMMSS` alarm setting |
| Buzzer | PA1 | Sounds at alarm time; stops after five seconds |
| Status LEDs | PA7 / PA8 | Indicates running or stopped state |

### Reproduce

1. Install STM32CubeMX (or STM32CubeIDE) and Keil MDK-ARM. Prepare an STM32F103 board, a six-digit seven-segment display, buttons, a buzzer, and LEDs.
2. Open [STM32-7SEG.ioc](电子钟——STM32/【项目代码】电子钟STM32/F103-7SEG/STM32-7SEG/STM32-7SEG.ioc) to inspect or regenerate the peripheral configuration.
3. Open [STM32-7SEG.uvprojx](电子钟——STM32/【项目代码】电子钟STM32/F103-7SEG/STM32-7SEG/MDK-ARM/STM32-7SEG.uvprojx) in Keil. Restore/install STM32F1 HAL/CMSIS dependencies, then build and flash.
4. Send a six-character ASCII alarm time through UART, with no whitespace or newline.
5. Use the buttons to start, reset, and calibrate the clock; observe the display, buzzer, and LEDs.

For the matching circuit simulation, open [STM32-TEST.pdsprj](电子钟——STM32/【项目代码】电子钟STM32/F103-7SEG/STM32-TEST.pdsprj).

`Drivers/` is not published in order to avoid redistributing generated third-party libraries and to keep the repository compact. Regenerate it from the `.ioc` file with CubeMX/STM32CubeIDE when needed.

## 8086 Simulation

The 8086 implementation stores time in `HOU`, `MIN`, and `SEC`. Its timer interrupt service routine increments time and handles 60/24 carry rules. The display routine splits each value into tens and units, looks up segment patterns, and outputs them. When the current time matches `FIXH:FIXM:FIXS`, the alarm routine writes an alarm signal to the parallel port.

### Reproduce

1. Install Proteus and open [model.pdsprj](电子钟——汇编语言版/【项目代码】电子钟/model.pdsprj).
2. Use [main.asm](电子钟——汇编语言版/【项目代码】电子钟/8086_1/main.asm) as the program source in the Proteus 8086 project and compile it with the configured toolchain.
3. Run the simulation and observe the display, button-based adjustment, and alarm output.

## Repository Layout

```text
.
├── README.md                         # Chinese documentation
├── README_EN.md                      # English documentation
├── .gitignore                        # Excludes private files, temporary/build files, and third-party dependencies
├── 电子钟——STM32/
│   └── 【项目代码】/F103-7SEG/
│       ├── STM32-TEST.pdsprj         # Proteus simulation project for the STM32 version
│       └── STM32-7SEG/
│           ├── STM32-7SEG.ioc        # CubeMX peripheral/clock configuration
│           ├── Core/                 # Application code
│           └── MDK-ARM/STM32-7SEG.uvprojx # Keil project file
└── 电子钟——汇编语言版/
    └── 【项目代码】电子钟/
        ├── model.pdsprj              # Proteus simulation project
        └── 8086_1/main.asm           # 8086 clock, display, and alarm program
```

## Key Files

| Path | Purpose |
| --- | --- |
| [main.c](电子钟——STM32/【项目代码】电子钟STM32/F103-7SEG/STM32-7SEG/Core/Src/main.c) | STM32 application logic: display scan, callbacks, timekeeping, alarm, LEDs, and buzzer. |
| [gpio.c](电子钟——STM32/【项目代码】电子钟STM32/F103-7SEG/STM32-7SEG/Core/Src/gpio.c) | GPIO initialization and external-interrupt configuration. |
| [tim.c](电子钟——STM32/【项目代码】电子钟STM32/F103-7SEG/STM32-7SEG/Core/Src/tim.c) | TIM1 configuration. |
| [usart.c](电子钟——STM32/【项目代码】电子钟STM32/F103-7SEG/STM32-7SEG/Core/Src/usart.c) | USART1 initialization for alarm input. |
| [STM32-7SEG.ioc](电子钟——STM32/【项目代码】电子钟STM32/F103-7SEG/STM32-7SEG/STM32-7SEG.ioc) | CubeMX configuration source for regenerating the HAL project skeleton. |
| [STM32-7SEG.uvprojx](电子钟——STM32/【项目代码】电子钟STM32/F103-7SEG/STM32-7SEG/MDK-ARM/STM32-7SEG.uvprojx) | Keil MDK-ARM project entry. |
| [STM32-TEST.pdsprj](电子钟——STM32/【项目代码】电子钟STM32/F103-7SEG/STM32-TEST.pdsprj) | Proteus simulation project for the STM32 version. |
| [main.asm](电子钟——汇编语言版/【项目代码】电子钟/8086_1/main.asm) | 8086 core program: 8259 initialization, ISR, buttons, display, and alarm. |
| [model.pdsprj](电子钟——汇编语言版/【项目代码】电子钟/model.pdsprj) | Proteus schematic and simulation configuration. |

## Reusable Patterns

- **Clock state machine**: `HH:MM:SS` rollover handling is reusable for timers, countdowns, and data loggers.
- **Multiplexed multi-digit display**: segment lookup plus digit-select polling transfers directly to other STM32 display projects.
- **Interrupt-driven interaction**: separates periodic work (timer) from asynchronous inputs (buttons and UART), a useful bare-metal pattern.
- **UART command entry point**: the six-digit time parser can be extended into a richer serial control protocol.

## Publication Notes

- Public commits exclude `tmp/`, original reports, automatic backups, build/debug outputs, executables, and local workspace metadata.
- Original reports and experimental materials remain local only and are not published or linked.
- No license is included yet. Add one only after deciding the intended reuse permissions.
