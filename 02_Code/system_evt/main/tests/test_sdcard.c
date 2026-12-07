#include <stdio.h>
#include <string.h>

#include "driver/sdmmc_host.h"
#include "esp_check.h"
#include "esp_vfs_fat.h"

#include "board.h"
#include "tests.h"

#define MOUNT_POINT "/sdcard"
#define TEST_FILE   MOUNT_POINT "/EVT_TEST.TXT"

static const char *TAG = "TEST_SDCARD";

static const char TEXT[] = "Hello world, this is ESP32 WroverE smart speaker evt";

static esp_err_t write_text(void)
{
    FILE *file = fopen(TEST_FILE, "w");
    ESP_RETURN_ON_FALSE(file, ESP_FAIL, TAG, "Open for write failed");

    int written = fputs(TEXT, file);
    int closed = fclose(file);
    ESP_RETURN_ON_FALSE(written >= 0 && closed == 0, ESP_FAIL, TAG, "Write failed");

    ESP_LOGI(TAG, "Written: %s", TEXT);
    return ESP_OK;
}

static esp_err_t read_and_compare(void)
{
    char buf[sizeof(TEXT) + 1] = {0};   /* one spare byte exposes trailing data */

    FILE *file = fopen(TEST_FILE, "r");
    ESP_RETURN_ON_FALSE(file, ESP_FAIL, TAG, "Open for read failed");

    fread(buf, 1, sizeof(buf) - 1, file);
    fclose(file);

    ESP_LOGI(TAG, "Read:    %s", buf);
    ESP_RETURN_ON_FALSE(strcmp(buf, TEXT) == 0, ESP_ERR_INVALID_RESPONSE, TAG, "Text mismatch");
    return ESP_OK;
}

static esp_err_t mount_card(sdmmc_card_t **card)
{
    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
    esp_vfs_fat_sdmmc_mount_config_t mount = {
        .format_if_mount_failed = false,
        .max_files = 1,
    };

    /* 1-bit: D3 (GPIO13) also drives the card power switch */
    host.flags = SDMMC_HOST_FLAG_1BIT;
    slot.width = 1;

    return esp_vfs_fat_sdmmc_mount(MOUNT_POINT, &host, &slot, &mount, card);
}

esp_err_t sdcard_append_file(const char *path, const void *data, size_t len)
{
    sdmmc_card_t *card;
    ESP_RETURN_ON_ERROR(mount_card(&card), TAG, "Mount failed");

    esp_err_t err = ESP_OK;
    FILE *file = fopen(path, "a");
    if (!file) {
        ESP_LOGE(TAG, "Open %s failed", path);
        err = ESP_FAIL;
    } else {
        size_t written = fwrite(data, 1, len, file);
        if (fclose(file) != 0 || written != len) {
            ESP_LOGE(TAG, "Write %s failed", path);
            err = ESP_FAIL;
        }
    }
    esp_vfs_fat_sdcard_unmount(MOUNT_POINT, card);
    return err;
}

esp_err_t test_sdcard(void)
{
    sdmmc_card_t *card;
    ESP_RETURN_ON_ERROR(mount_card(&card), TAG, "Mount failed");

    esp_err_t err = write_text();
    if (err == ESP_OK) {
        err = read_and_compare();
    }
    esp_vfs_fat_sdcard_unmount(MOUNT_POINT, card);
    return err;
}
