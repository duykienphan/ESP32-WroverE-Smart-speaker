#include <limits.h>
#include <stdlib.h>

#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "board.h"
#include "tests.h"

#define TIMEOUT_MS      10000
#define POLL_MS         20
#define STABLE_SAMPLES  3
#define TOLERANCE_MV    180
#define RELEASED_MV     2700
#define OVERSAMPLE      32

static const char *TAG = "TEST_KEYS";

static const struct {
    const char *name;
    int mv;
} s_keys[] = {
    { "SW3", 2410 },
    { "SW4", 1980 },
    { "SW5", 1570 },
    { "SW6", 1180 },
};

static adc_oneshot_unit_handle_t s_adc;
static adc_cali_handle_t s_cali;
static adc_channel_t s_channel;

/* Averages OVERSAMPLE readings; min/max show the noise span */
static esp_err_t read_mv(int *mean, int *min, int *max)
{
    int sum = 0;
    *min = INT_MAX;
    *max = INT_MIN;

    for (int i = 0; i < OVERSAMPLE; i++) {
        int mv;
        ESP_RETURN_ON_ERROR(adc_oneshot_get_calibrated_result(s_adc, s_cali, s_channel, &mv), TAG, "ADC read failed");
        sum += mv;
        *min = mv < *min ? mv : *min;
        *max = mv > *max ? mv : *max;
    }
    *mean = sum / OVERSAMPLE;
    return ESP_OK;
}

/* key_mv = 0 waits for release */
static esp_err_t wait_for_level(int key_mv)
{
    int stable = 0;
    int mv = 0, min = 0, max = 0;

    for (int elapsed = 0; elapsed < TIMEOUT_MS; elapsed += POLL_MS) {
        ESP_RETURN_ON_ERROR(read_mv(&mv, &min, &max), TAG, "ADC read failed");

        bool match = key_mv ? abs(mv - key_mv) <= TOLERANCE_MV : mv >= RELEASED_MV;
        stable = match ? stable + 1 : 0;
        if (stable == STABLE_SAMPLES) {
            ESP_LOGI(TAG, "Read %d mV (min %d, max %d)", mv, min, max);
            return ESP_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(POLL_MS));
    }

    ESP_LOGE(TAG, "Timeout, last reading %d mV (min %d, max %d)", mv, min, max);
    return ESP_ERR_TIMEOUT;
}

static esp_err_t check_keys(void)
{
    esp_err_t result = ESP_OK;

    ESP_RETURN_ON_ERROR(wait_for_level(0), TAG, "Keys not released");

    for (size_t i = 0; i < sizeof(s_keys) / sizeof(s_keys[0]); i++) {
        ESP_LOGI(TAG, "Press and release %s", s_keys[i].name);

        esp_err_t err = wait_for_level(s_keys[i].mv);
        if (err == ESP_OK) {
            err = wait_for_level(0);
        }
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "%s failed", s_keys[i].name);
            result = err;
        }
    }
    return result;
}

esp_err_t test_keys(void)
{
    adc_unit_t unit;
    ESP_RETURN_ON_ERROR(adc_oneshot_io_to_channel(BOARD_KEYS_ADC, &unit, &s_channel), TAG, "Not an ADC pin");

    adc_oneshot_unit_init_cfg_t unit_cfg = { .unit_id = unit };
    ESP_RETURN_ON_ERROR(adc_oneshot_new_unit(&unit_cfg, &s_adc), TAG, "ADC init failed");

    adc_cali_line_fitting_config_t cali_cfg = {
        .unit_id = unit,
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .default_vref = 1100,   /* used only when the eFuse holds no calibration */
    };
    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };

    esp_err_t err = adc_cali_create_scheme_line_fitting(&cali_cfg, &s_cali);
    if (err == ESP_OK) {
        err = adc_oneshot_config_channel(s_adc, s_channel, &chan_cfg);
        if (err == ESP_OK) {
            err = check_keys();
        }
        adc_cali_delete_scheme_line_fitting(s_cali);
    }
    adc_oneshot_del_unit(s_adc);
    return err;
}
