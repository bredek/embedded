# module-3.3-pot-led-motor

Module 3.3: potentiometer controls an LED and a motor. STM32F411 Black Pill, HAL (stm32cube, no CubeMX), PlatformIO. Based on `module-3.2-adc`.

## Wiring

| Part      | Connection                                     |
|-----------|------------------------------------------------|
| Pot ~10k  | 3V3 - pot - GND, wiper -> PA0 (ADC1_IN0)       |
| UART      | USART2 TX PA2, 115200                          |
| LED       | TODO                                           |
| Motor     | TODO                                           |

## Behavior

Currently only reads the pot every 100 ms and prints the raw ADC value. TODO: map it to LED brightness and motor speed.

## Build and run

```
pio run -t upload -t monitor
```
