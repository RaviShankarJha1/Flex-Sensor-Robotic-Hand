# Flex sensor robotic hand

A wearable glove controls a 3D-printed hand. Curling a finger changes the reading from its flex sensor. An STM32F411 measures the bend and sends the readings to an 8051, which drives one servo per finger.

![The flex-sensor glove on the left and the 3D-printed robotic hand on the right](docs/images/hand-and-glove.jpg)

## From glove to gripper

```mermaid
flowchart LR
    A[Five flex sensors] --> B[STM32F411 Black Pill]
    B -->|UART| C[8051 Aryabhatta module]
    C --> D[Five servos]
    D --> E[3D-printed fingers]
```

| Stage | What happens |
| --- | --- |
| Sensing | Each finger has its own flex sensor. The Black Pill samples the five analog signals with its 12-bit ADC. |
| Communication | The STM32 sends finger readings to the Aryabhatta module over UART. |
| Motion | The 8051 translates each reading into a position for the corresponding servo. |

## Checking finger tracking

An individual finger test helps distinguish sensor and actuator issues. Bend one finger at a time while leaving the others straight. Compare the changing ADC channel with the finger that moves on the printed hand. If the channel is correct but a different finger moves, check the channel order at the UART receiver and servo outputs.

The embedded software was written in C. This repository documents the physical prototype and controller architecture. Firmware, wiring assignments and printable parts are not included.
