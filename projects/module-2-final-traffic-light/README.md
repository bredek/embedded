# module-2-final-traffic-light

TODO: short description. ESP32-S3 DevKitC-1 (N16R8), Arduino framework, PlatformIO.

## Wiring

| Part | Connection |
|------|------------|
| TODO | TODO       |

## Behavior

TODO

## Build and run

```
pio run -t upload -t monitor
```

If the serial monitor stays silent when connected via the "USB" port (not "UART"/"COM"), add `-D ARDUINO_USB_CDC_ON_BOOT=1` to `build_flags` in `platformio.ini`.
