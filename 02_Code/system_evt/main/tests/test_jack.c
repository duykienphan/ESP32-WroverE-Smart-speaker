#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "board.h"
#include "tests.h"

#define TIMEOUT_MS      10000
#define POLL_MS         20
#define STABLE_SAMPLES  5

static const char *TAG = "TEST_JACK";

esp_err_t test_jack(void)
{
    ESP_RETURN_ON_ERROR(gpio_set_direction(BOARD_JACK_DETECT, GPIO_MODE_INPUT), TAG, "GPIO setup failed");

    int initial = gpio_get_level(BOARD_JACK_DETECT);
    int stable = 0;
    ESP_LOGI(TAG, "Level %d. Insert the headphone plug, or remove it if already inserted", initial);

    for (int elapsed = 0; elapsed < TIMEOUT_MS; elapsed += POLL_MS) {
        stable = (gpio_get_level(BOARD_JACK_DETECT) != initial) ? stable + 1 : 0;
        if (stable == STABLE_SAMPLES) {
            ESP_LOGI(TAG, "Level changed to %d", !initial);
            return ESP_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(POLL_MS));
    }
    return ESP_ERR_TIMEOUT;
}
