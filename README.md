# FreeRTOS Demo Application for STM32WBA52

A multi-task FreeRTOS demo running on the STM32WBA52CEU6 microcontroller. It demonstrates core RTOS concepts — task management, 
inter-task communication, synchronization primitives, and runtime statistics — through a sensor data acquisition pipeline with a UART-based CLI.

you need to put FreeRTOS in the root folder by clone https://github.com/FreeRTOS/FreeRTOS-Kernel.git
or run submodule, "git submodule update --init", then delete the function SysTick_Handler in port.c, or declear it as weak __attribute__( ( weak ) ).

## Hardware

- MCU: STM32WBA52CEU6 (Cortex-M33, 16 MHz HSI)
- ADC4: 12-bit, 3 channels (VREFINT, CH2, internal temperature sensor)
- UART: LPUART1 @ 115200 baud (8N1) for CLI and logging
- GPIO: Port A & B for LED output

## Architecture

The application is built around six cooperating FreeRTOS tasks connected through shared kernel objects:

```
 ┌──────────┐    Queue     ┌─────────────┐   Notify   ┌────────┐
 │  Sensor  │──────────────│  Processing │────────────│ Logger │
 │  Task    │  SensorData  │  Task (EMA) │            │ Task   │──► UART
 └──────────┘              └──────┬──────┘            └────────┘
                                  │ Notify
                            ┌─────▼─────┐
                            │  LED Task │──► GPIO
                            └───────────┘

 ┌──────────┐                              ┌───────────┐
 │ CLI Task │◄── UART RX                   │ Stats Task│──► UART
 └──────────┘                              └───────────┘
                                              ▲ Timer
```

### Tasks

| Task | Priority | Stack (words) | Role |
|------|----------|---------------|------|
| Sensor | Low (1) | 256 | Reads ADC every 5 s, enqueues `SensorData_t` pointers |
| Processing | Medium (2) | 512 | Dequeues readings, applies EMA filter, determines LED pattern |
| Logger | Low (1) | 256 | Outputs formatted log messages over UART |
| CLI | Medium (2) | 512 | Parses UART commands: `status`, `stats`, `priority`, `demo`, `help` |
| Stats | Medium (2) | 512 | Reports heap usage, task count, uptime on 30 s timer or CLI trigger |
| LED | Low (1) | 128 | Drives GPIO with patterns: idle, active, alert, error (SOS) |

### Shared Resources

Created once in `SharedResources_Init()` before the scheduler starts:

- Message queue (10 deep) — sensor → processing pipeline
- Priority-inheritance mutex — serializes UART access
- Binary semaphore — data-ready signaling
- Counting semaphore (max 3) — resource pool
- Software timer (30 s auto-reload) — periodic stats reporting

## CLI Commands

Connect a terminal to LPUART1 at 115200 baud:

| Command | Description |
|---------|-------------|
| `status` | Print system status |
| `stats` | Trigger a stats report |
| `priority <task> <level>` | Change a task's priority at runtime |
| `demo <N>` | Run advanced demo N (1–14) |
| `help` | List available commands |

### Advanced Demos (1–14)

Invoked via `demo <N>` from the CLI:

1. Event Groups
2. Stream Buffers
3. Message Buffers
4. Critical Sections
5. Static Allocation
6. One-Shot Timer
7. Recursive Mutex
8. Queue Sets
9. Task Delete
10. Task Suspend/Resume
11. Queue Send-to-Front
12. Queue Peek
13. Stack High Water Mark
14. Deferred ISR Processing

## Project Structure

```
├── Core/                   STM32 HAL setup (main.c, clock, GPIO, ADC, UART)
│   ├── Inc/
│   ├── Src/
│   └── Startup/            Startup assembly & vector table
├── demo_app/               Application code
│   ├── Inc/                Headers (task APIs, config, data types)
│   └── Src/                Task implementations & FreeRTOS hooks
├── Drivers/                STM32WBA HAL & CMSIS
├── FreeRTOS-Kernel/        FreeRTOS kernel source (submodule)
├── STM32WBA52CEUX_FLASH.ld Linker script (flash)
├── STM32WBA52CEUX_RAM.ld   Linker script (RAM)
└── test_freertos.ioc       STM32CubeMX project file
```

## FreeRTOS Configuration Highlights

- Heap: 32 KB (`heap_4` style dynamic allocation)
- Tick rate: 1000 Hz
- Preemptive scheduling with 7 priority levels
- Stack overflow detection (method 2)
- Malloc failed hook enabled
- Runtime stats collection enabled
- Both static and dynamic allocation supported

## Building

Open the project in STM32CubeIDE (the `.project` and `.cproject` files are included). Build the `Debug` configuration — the output ELF is at `Debug/test_freertos.elf`.

## License

See the LICENSE file in the root directory. STM32 HAL drivers and FreeRTOS kernel carry their own license terms.
