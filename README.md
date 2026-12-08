# DC motor position control on STM32 + FreeRTOS

PID position control of a DC gear motor with a quadrature encoder, running at 1 kHz under FreeRTOS on an STM32F411 (Black Pill). A setpoint sent over UART moves the shaft, and the board replies with the step response, which is what the gains were tuned with.

## Tasks

| Task | Priority | |
|---|---|---|
| `Control_Task` | 4 | Every 1 ms with `vTaskDelayUntil`: read encoder, PID, drive the H-bridge |
| `parse_Task` | 2 | Waits on a semaphore from the UART ISR, parses the new setpoint |
| `Sample_Task` | 1 | Records 200 ms of position and control effort after each setpoint, then prints the table |
| Idle hook | 0 | Drains the TX queue to the UART, so printing never blocks the control loop |

## Control

- Encoder in ×4 quadrature mode on a 32-bit timer (TIM2, PA0/PA1), so the count never overflows in practice
- PID with the integral clamped (anti-windup) and the output saturated to the PWM range
- 100 kHz PWM on TIM4 into an H-bridge (direction on PB4/PB5)
- Clock set by hand to 100 MHz from the 25 MHz crystal

## Usage

Send the target position in encoder counts followed by a newline at 115200 8N1:

```
2400
```

The board answers with `Time(s)  Position  Uout` for the first 200 ms.

## Build

CMake + arm-none-eabi-gcc. FreeRTOS is pulled from `FREERTOS_KERNEL_PATH`:

```
export FREERTOS_KERNEL_PATH=/path/to/FreeRTOS-Kernel
cmake --preset Release
cmake --build build/Release
```

Pin and clock configuration is in `PositionControl.ioc` (STM32CubeMX).

## License

MIT for the code in `Core/`. ST drivers and CMSIS keep their own licenses.
