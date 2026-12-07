idf_component_register(SRCS "main.c"
                            "evt_log.c"
                            "tests/audio_bus.c"
                            "tests/test_audio.c"
                            "tests/test_i2c.c"
                            "tests/test_jack.c"
                            "tests/test_keys.c"
                            "tests/test_led.c"
                            "tests/test_sdcard.c"
                            "tests/test_wifi.c"
                       INCLUDE_DIRS ""
                       PRIV_REQUIRES board esp_adc esp_driver_gpio esp_driver_i2c
                                     esp_driver_i2s esp_driver_sdmmc esp_event esp_psram
                                     esp_wifi fatfs nvs_flash sdmmc)
