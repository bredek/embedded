# module-3.1-sma

Module 3.1: simple moving average (SMA) filter for an LDR, driving an LED with hysteresis. ESP32-S3 DevKitC-1 (N16R8), Arduino framework, PlatformIO.

## Wiring

| Part | Connection                                           |
|------|------------------------------------------------------|
| LDR  | 3V3 -> LDR -> GPIO4 (ADC1_CH3) -> 10 kΩ -> GND       |
| LED  | GPIO5 -> 220 Ω -> LED (anode) -> LED (cathode) -> GND |

LDR on top: more light = higher ADC value, darker = lower. If the LDR is on the bottom, swap the comparisons in `loop()`.

## Behavior

- Reads the LDR every 20 ms with the `adc_oneshot` API.
- Keeps an SMA over the last 16 samples (ring buffer, running sum, 0.32 s window).
- LED turns ON when the SMA drops below 1200 (dark) and OFF when it rises above 1600 (light); the gap between thresholds is the hysteresis. Tune the thresholds to your own data.
- Prints `raw:<n>,sma:<n>,led:<0|4095>` to serial (115200 baud), ready for the Arduino Serial Plotter.

## Build and run

```
pio run -t upload -t monitor
```

The `adc_oneshot` API needs Arduino core 3.x, so `platformio.ini` uses the pioarduino platform instead of the stock `espressif32`.

If the serial monitor stays silent when connected via the "USB" port (not "UART"/"COM"), add `-D ARDUINO_USB_CDC_ON_BOOT=1` to `build_flags` in `platformio.ini`.
