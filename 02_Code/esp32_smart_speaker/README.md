# ESP32 Smart Speaker Firmware

ESP-IDF firmware for the Smart_Speaker_0312 board. The project is at an early stage with`main.c` only prints chip information.

## Hardware

- MCU module: ESP32-WROVER-E-N8R8 (8 MB flash, 8 MB PSRAM)
- Audio codec: ES8311
- Microphone ADC: ES7243
- Speaker amplifier: NS4150
- Storage: microSD card
- USB-to-UART bridge: CP2102N

The pin map is in [board.h](components/board/include/board.h). The KiCad design is in [03_PCB](../../03_PCB).

## Project Structure

- `main/`: application code
- `components/board/`: pin map
- `partitions.csv`: flash partition table
- `sdkconfig.defaults`: board configuration

## Build and Flash

Requires ESP-IDF v5.5.5 with its environment activated. Replace the port if needed.

```bash
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

An existing `sdkconfig` overrides `sdkconfig.defaults`. After changing the defaults, back up and remove `sdkconfig`, then rebuild.
