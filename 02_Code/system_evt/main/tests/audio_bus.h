#ifndef AUDIO_BUS_H
#define AUDIO_BUS_H

#include <stdint.h>

#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "esp_err.h"

#define AUDIO_SAMPLE_RATE 16000

/* Creates the I2C bus on first use */
esp_err_t audio_i2c_get(i2c_master_bus_handle_t *bus);

/* 16-bit stereo, MCLK running on return */
esp_err_t audio_i2s_start_tx(i2s_chan_handle_t *tx);
esp_err_t audio_i2s_start_rx(i2s_chan_handle_t *rx);
void audio_i2s_stop(i2s_chan_handle_t channel);

/* 7-bit address found by test_i2c(), 0 if none */
uint8_t audio_es7243_addr(void);

#endif /* AUDIO_BUS_H */
