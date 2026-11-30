#include "esp_check.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

#include "tests.h"

static const char *TAG = "TEST_WIFI";

static esp_err_t scan(void)
{
    uint16_t count = 0;

    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), TAG, "Storage setup failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "Mode setup failed");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "Start failed");
    ESP_RETURN_ON_ERROR(esp_wifi_scan_start(NULL, true), TAG, "Scan failed");
    ESP_RETURN_ON_ERROR(esp_wifi_scan_get_ap_num(&count), TAG, "Scan result failed");
    ESP_LOGI(TAG, "%u access points found", count);
    ESP_RETURN_ON_FALSE(count > 0, ESP_ERR_NOT_FOUND, TAG, "No access point in range");

    wifi_ap_record_t strongest;
    count = 1;
    ESP_RETURN_ON_ERROR(esp_wifi_scan_get_ap_records(&count, &strongest), TAG, "Scan result failed");
    ESP_LOGI(TAG, "Strongest: %s, %d dBm", (char *)strongest.ssid, strongest.rssi);
    return ESP_OK;
}

esp_err_t test_wifi(void)
{
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();

    ESP_RETURN_ON_ERROR(nvs_flash_init(), TAG, "NVS init failed");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), TAG, "Event loop failed");
    ESP_RETURN_ON_ERROR(esp_wifi_init(&cfg), TAG, "Wi-Fi init failed");

    esp_err_t err = scan();
    esp_wifi_stop();
    esp_wifi_deinit();
    return err;
}
