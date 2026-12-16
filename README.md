# Embedded

A collection of my embedded projects. Each project lives in its own folder under `projects/` and is a self-contained PlatformIO project with its own `platformio.ini`, sources and README.

## Projects

| Project | Board | Description |
| --- | --- | --- |
| [blink](projects/blink) | Freenove ESP32-S3 WROOM | Two LEDs with button-switched blinking modes |
| [voltage-divider](projects/voltage-divider) | Freenove ESP32-S3 WROOM | Photoresistor voltage divider that switches a relay on in the dark |
| [weather-wifi](projects/weather-wifi) | Freenove ESP32-S3 WROOM | Weather station over WiFi (work in progress) |
| [advanced-c-blink](projects/advanced-c-blink) | ESP32-S3 DevKitC-1 (N16R8) | Embedded C++ blink with button-switched modes (interrupt, debounce, non-blocking) |
| [step-trainer](projects/step-trainer) | ESP32-S3 DevKitC-1 (N16R8) | ADXL345 step counter with OLED, built in three firmware stages |
| [module-2.2-relay-timing](projects/module-2.2-relay-timing) | ESP32-S3 DevKitC-1 (N16R8) | Relay timing (skeleton) |
| [module-2.3-superloop](projects/module-2.3-superloop) | ESP32-S3 DevKitC-1 (N16R8) | Superloop (skeleton) |
| [module-2.5-fan-timer](projects/module-2.5-fan-timer) | ESP32-S3 DevKitC-1 (N16R8) | Fan timer (skeleton) |
| [module-2-final-traffic-light](projects/module-2-final-traffic-light) | ESP32-S3 DevKitC-1 (N16R8) | Traffic light mini-project (skeleton) |
| [module-3.1-sma](projects/module-3.1-sma) | ESP32-S3 DevKitC-1 (N16R8) | LDR with simple moving average filter and hysteresis-controlled LED |
| [module-3.2-adc](projects/module-3.2-adc) | ESP32-S3 DevKitC-1 (N16R8) | ADC (skeleton) |
| [module-3.3-pot-led-motor](projects/module-3.3-pot-led-motor) | STM32F411 Black Pill | Potentiometer controls LED and motor (skeleton) |
| [module-3-final-servo-safe](projects/module-3-final-servo-safe) | ESP32-S3 DevKitC-1 (N16R8) | Servo, encoder and safe mini-project (ESP-IDF, three firmwares: ldr, servo, safe) |

## Layout

```
embedded/
├── README.md
└── projects/
    └── <project>/
        ├── platformio.ini
        ├── include/
        ├── lib/
        ├── src/
        ├── test/
        └── README.md
```

## Working with a project

Open the project folder (for example `projects/blink`) in VS Code with the PlatformIO extension, or use the CLI from inside it:

```sh
cd projects/blink
pio run                 # build
pio run -t upload       # flash
pio device monitor      # serial monitor
```

## Adding a new project

Create it under `projects/`:

```sh
mkdir projects/<name> && cd projects/<name>
pio project init --board <board_id>
```

Then add a row to the table above. A ready-made skeleton (platformio.ini, `src/main.cpp`, README, boilerplate dirs) can be copied from `projects/advanced-c-blink`.
