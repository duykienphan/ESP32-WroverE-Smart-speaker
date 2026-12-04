# Smart Speaker EVT Firmware

Hardware test firmware for the Smart_Speaker_0312 board (ESP32-WROVER-E-N8R8). It runs eight tests in sequence, continues after a failure and prints a summary.

## Tests

1. `LED`: green and blue LEDs blink. The operator judges the result.
2. `KEYS`: press and release SW3 to SW6 when prompted.
3. `JACK`: insert or remove the headphone plug when prompted.
4. `I2C`: ES8311 and a second device, taken as ES7243, answer.
5. `SDCARD`: write a text to `EVT_TEST.TXT` in 1-bit mode, read it back and compare. Needs a FAT card; it is never formatted, and the file stays on it.
6. `SPEAKER`: plays a 1 kHz tone at four volume steps (-30, -20, -10 and 0 dB, set in the ES8311 over I2C). The operator checks that it gets louder at each step. After a 3 s warning it plays 2 s of a full-scale (0 dBFS) tone at 0 dB volume, the largest clean output, for scope measurement. Keep earphones out of your ears for this step.
7. `MIC`: speak or clap when prompted.
8. `WIFI`: at least one access point is found.

Results are `PASS`, `FAIL` or `CHECK` (the operator must judge).

## Structure

- `main/main.c`: test state machine and summary
- `main/tests/`: one file per test area, and the shared audio buses
- `components/board/`: pin map

## Build and Flash

Requires ESP-IDF v5.5.5. The first build downloads `esp_codec_dev`.

```bash
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

An existing `sdkconfig` overrides `sdkconfig.defaults`. Back it up and remove it after the defaults change.
