#ifndef TESTS_H
#define TESTS_H

#include "esp_err.h"

esp_err_t test_led(void);
esp_err_t test_keys(void);
esp_err_t test_jack(void);
esp_err_t test_i2c(void);
esp_err_t test_sdcard(void);
esp_err_t test_speaker(void);
esp_err_t test_mic(void);
esp_err_t test_wifi(void);

#endif /* TESTS_H */
