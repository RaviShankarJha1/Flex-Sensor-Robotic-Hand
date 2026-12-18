# Flex sensor robotic hand

**[Launch live demo ↗](https://ravishankarjha1.github.io/Flex-Sensor-Robotic-Hand/)** — Move the five fingers and inspect the servo pulses and serial bytes.

A wearable glove controls a 3D-printed hand. Curling a finger changes the reading from its flex sensor. An STM32F411 measures the bend and sends the readings to an 8051, which drives one servo per finger.

![The flex-sensor glove on the left and the 3D-printed robotic hand on the right](docs/images/hand-and-glove.jpg)

## From glove to gripper

![Five flex sensors feed the STM32, which sends angles to the 8051 for PCA9685 servo control. Pulse widths are illustrative.](docs/architecture.svg)

The STM32F411 maps five ADC readings to target angles. The Aryabhatta 8051 receives them over UART and sends pulse counts to the PCA9685 over software I²C. The driver controls five MG90S servos.

## Firmware

| Target | Source | Setup |
| --- | --- | --- |
| STM32F411 Black Pill | [glove.c](firmware/stm32/glove.c) · [glove.h](firmware/stm32/glove.h) · [flex_map.h](firmware/stm32/flex_map.h) | Add the module to an STM32Cube HAL project. |
| Aryabhatta 8051 | [main.c](firmware/8051/main.c) · [protocol.h](firmware/8051/protocol.h) | Build with Keil C51 and REG52.H. Timer 1 assumes a conventional 12-clock core at 11.0592 MHz. |

### Wiring and finger order

| Finger | STM32 ADC1 | UART payload byte | PCA9685 output |
| --- | --- | --- | --- |
| Thumb | PA0 / IN0 | 1 | 1 |
| Index | PA1 / IN1 | 2 | 2 |
| Middle | PA2 / IN2 | 3 | 3 |
| Ring | PA3 / IN3 | 4 | 4 |
| Little | PA4 / IN4 | 5 | 5 |

Each flex sensor connects between 3.3 V and its ADC input. A 20 kΩ resistor connects that input to ground.

| Signal | Connection in the prototype |
| --- | --- |
| USART1 TX | STM32 PA9 → 8051 P3.0 (RXD) |
| I²C data and clock | 8051 P2.0 → SDA and P2.1 → SCL |
| PCA9685 logic VCC | Aryabhatta 5 V |
| PCA9685 servo V+ | External regulated servo supply |
| Ground | Common across both controllers, driver and servo supply |

Channel 0 is unused. The driver address is 0x40 (write byte 0x80). Prescale 121 targets approximately 50 Hz. Angle commands span 205–410 counts, roughly 1–2 ms. All channels start at 90°.

### STM32 integration

Configure PA0–PA4 as analog inputs and ADC1 for a single software-triggered, right-aligned 12-bit conversion. Disable continuous and scan modes. Configure USART1 TX on PA9 at 9600 baud, 8N1. Use Cube-generated handles `hadc1` and `huart1`. Include `glove.h` and place this loop after clock, GPIO, ADC1 and USART1 initialization.

```c
while (1) {
    if (Send_Finger_Packet() != HAL_OK) {
        Error_Handler();
    }
    HAL_Delay(20);
}
```

Measure each sensor with its finger straight and bent. Replace the example 1200 and 3000 counts in `flex_open` and `flex_closed`. The mapping accepts either increasing or decreasing readings. The controller sends a complete frame only after all ADC reads succeed.

### UART example

A frame carries **five angle bytes plus a one-byte header**. For thumb through little finger at 0°, 45°, 90°, 170° and 180°, the six bytes in hexadecimal are

```text
AA 00 2D 5A AA B4
```

The second `AA` is the ring finger at 170°. The receiver checks for a header only between frames. It buffers each full pose before exposing it to the servo loop. At 9600 baud the six bytes take 6.25 ms, in addition to the 20 ms loop delay and ADC time.

There is no checksum or link-loss timeout. A dropped byte can misalign a pose, and the driver holds the last commanded positions if updates stop. The software I²C routine clocks the ACK bit without checking it.

### Verification

Run the portable [C tests](tests/test_hand.c) with a host compiler from the repo root.

```sh
cc -std=c11 -Wall -Werror tests/test_hand.c -o test_hand
./test_hand
```

The tests cover both calibration directions, all 181 angle values in each payload position, invalid input, and pulse endpoints. The STM32 module and 8051 source were compiled separately. The repository excludes Cube-generated board initialization, project files and printable parts.
