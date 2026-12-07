#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "board.h"
#include "evt_log.h"
#include "tests/tests.h"

static const char *TAG = "EVT";

typedef enum {
    STATE_LED,
    STATE_KEYS,
    STATE_JACK,
    STATE_I2C,
    STATE_SDCARD,
    STATE_SPEAKER,
    STATE_MIC,
    STATE_WIFI,
    STATE_SUMMARY,
    STATE_DONE,
} evt_state_t;

#define TEST_COUNT STATE_SUMMARY // 8

typedef enum {
    RESULT_PASS,
    RESULT_FAIL,
    RESULT_CHECK, 
} result_t;

static const char *const s_test_names[TEST_COUNT] = {
    [STATE_LED]     = "LED",
    [STATE_KEYS]    = "KEYS",
    [STATE_JACK]    = "JACK",
    [STATE_I2C]     = "I2C",
    [STATE_SDCARD]  = "SDCARD",
    [STATE_SPEAKER] = "SPEAKER",
    [STATE_MIC]     = "MIC",
    [STATE_WIFI]    = "WIFI",
};

static const char *const s_result_names[] = {
    [RESULT_PASS]  = "PASS",
    [RESULT_FAIL]  = "FAIL",
    [RESULT_CHECK] = "CHECK",
};

static result_t s_results[TEST_COUNT];

static void run_test(evt_state_t state, esp_err_t (*test)(void), result_t success)
{
    const char *name = s_test_names[state];

    ESP_LOGI(TAG, "[%d/%d] %s: START", state + 1, TEST_COUNT, name);
    esp_err_t err = test();

    if (err != ESP_OK) {
        s_results[state] = RESULT_FAIL;
        ESP_LOGE(TAG, "[%d/%d] %s: FAIL (%s)", state + 1, TEST_COUNT, name, esp_err_to_name(err));
    } else {
        s_results[state] = success;
        ESP_LOGI(TAG, "[%d/%d] %s: %s", state + 1, TEST_COUNT, name, s_result_names[success]);
    }
}

static void print_summary(void)
{
    int count[3] = {0};

    ESP_LOGI(TAG, "========== SUMMARY ==========");
    for (int i = 0; i < TEST_COUNT; i++) {
        count[s_results[i]]++;
        ESP_LOGI(TAG, "%-8s %s", s_test_names[i], s_result_names[s_results[i]]);
    }
    ESP_LOGI(TAG, "PASS=%d FAIL=%d CHECK=%d", count[RESULT_PASS], count[RESULT_FAIL], count[RESULT_CHECK]);
}

static void amplifier_off(void)
{
    gpio_set_level(BOARD_PA_CTRL, 0);
    gpio_set_direction(BOARD_PA_CTRL, GPIO_MODE_OUTPUT);
}

void app_main(void)
{
    evt_state_t state = STATE_LED;

    amplifier_off();
    bool log_ok = evt_log_start() == ESP_OK;

    while (state != STATE_DONE) {
        switch (state) {
        case STATE_LED:
            run_test(state, test_led, RESULT_CHECK);
            state = STATE_KEYS;
            break;
        case STATE_KEYS:
            run_test(state, test_keys, RESULT_PASS);
            state = STATE_JACK;
            break;
        case STATE_JACK:
            run_test(state, test_jack, RESULT_PASS);
            state = STATE_I2C;
            break;
        case STATE_I2C:
            run_test(state, test_i2c, RESULT_PASS);
            state = STATE_SDCARD;
            break;
        case STATE_SDCARD:
            run_test(state, test_sdcard, RESULT_PASS);
            state = STATE_SPEAKER;
            break;
        case STATE_SPEAKER:
            run_test(state, test_speaker, RESULT_CHECK);
            state = STATE_MIC;
            break;
        case STATE_MIC:
            run_test(state, test_mic, RESULT_PASS);
            state = STATE_WIFI;
            break;
        case STATE_WIFI:
            run_test(state, test_wifi, RESULT_PASS);
            state = STATE_SUMMARY;
            break;
        case STATE_SUMMARY:
            print_summary();
            /* One write per run, so the card is not written continuously */
            if (log_ok) {
                evt_log_save();
            }
            state = STATE_DONE;
            break;
        case STATE_DONE:
            break;
        }
    }

    while (1) {
        ESP_LOGI(TAG, "EVT done!");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
