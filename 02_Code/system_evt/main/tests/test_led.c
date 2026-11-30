#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "board.h"
#include "tests.h"

#define BLINK_COUNT 5
#define BLINK_MS    200

static const char *TAG = "TEST_LED";

static esp_err_t blink(gpio_num_t pin, const char *name)
{
    ESP_LOGI(TAG, "Check: %s LED blinks %d times", name, BLINK_COUNT);
    ESP_RETURN_ON_ERROR(gpio_set_direction(pin, GPIO_MODE_OUTPUT), TAG, "GPIO setup failed");

    for (int i = 0; i < BLINK_COUNT; i++) {
        gpio_set_level(pin, 1);
        vTaskDelay(pdMS_TO_TICKS(BLINK_MS));
        gpio_set_level(pin, 0);
        vTaskDelay(pdMS_TO_TICKS(BLINK_MS));
    }
    return ESP_OK;
}

esp_err_t test_led(void)
{
    ESP_RETURN_ON_ERROR(blink(BOARD_LED_GREEN, "green"), TAG, "Green LED");
    return blink(BOARD_LED_BLUE, "blue");
}
