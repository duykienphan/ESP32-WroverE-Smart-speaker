#include "esp_check.h"

#include "audio_bus.h"
#include "board.h"
#include "tests.h"

#define PROBE_TIMEOUT_MS 50

static const char *TAG = "TEST_I2C";

static uint8_t s_es7243_addr;

uint8_t audio_es7243_addr(void)
{
    return s_es7243_addr;
}

static esp_err_t scan(i2c_master_bus_handle_t bus)
{
    bool es8311_found = false;

    for (uint8_t addr = 0x08; addr < 0x78; addr++) {
        esp_err_t err = i2c_master_probe(bus, addr, PROBE_TIMEOUT_MS);
        if (err == ESP_ERR_NOT_FOUND) {
            continue;
        }
        ESP_RETURN_ON_ERROR(err, TAG, "I2C bus error at 0x%02X", addr);

        ESP_LOGI(TAG, "Device at 0x%02X", addr);
        if (addr == BOARD_ES8311_I2C_ADDR) {
            es8311_found = true;
        } else if (s_es7243_addr == 0) {
            s_es7243_addr = addr;
        }
    }

    ESP_RETURN_ON_FALSE(es8311_found, ESP_ERR_NOT_FOUND, TAG, "ES8311 not found");
    ESP_RETURN_ON_FALSE(s_es7243_addr, ESP_ERR_NOT_FOUND, TAG, "ES7243 not found");
    return ESP_OK;
}

esp_err_t test_i2c(void)
{
    i2c_master_bus_handle_t bus;
    i2s_chan_handle_t tx;

    ESP_RETURN_ON_ERROR(audio_i2c_get(&bus), TAG, "I2C");

    /* ES7243 may not answer on I2C until MCLK runs */
    ESP_RETURN_ON_ERROR(audio_i2s_start_tx(&tx), TAG, "MCLK");
    esp_err_t err = scan(bus);
    audio_i2s_stop(tx);
    return err;
}
