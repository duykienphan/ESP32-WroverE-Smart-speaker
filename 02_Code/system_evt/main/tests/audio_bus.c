#include "audio_bus.h"
#include "esp_check.h"
#include "board.h"

static const char *TAG = "AUDIO_BUS";

static i2c_master_bus_handle_t s_bus;

esp_err_t audio_i2c_get(i2c_master_bus_handle_t *bus)
{
    if (s_bus == NULL) {
        i2c_master_bus_config_t cfg = {
            .i2c_port = I2C_NUM_0,
            .sda_io_num = BOARD_I2C_SDA,
            .scl_io_num = BOARD_I2C_SCL,
            .clk_source = I2C_CLK_SRC_DEFAULT,
            .glitch_ignore_cnt = 7,
        };
        ESP_RETURN_ON_ERROR(i2c_new_master_bus(&cfg, &s_bus), TAG, "I2C init failed");
    }
    *bus = s_bus;
    return ESP_OK;
}

static esp_err_t start_channel(i2s_chan_handle_t channel, const i2s_std_gpio_config_t *pins)
{
    i2s_std_config_t cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(AUDIO_SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = *pins,
    };

    esp_err_t err = i2s_channel_init_std_mode(channel, &cfg);
    if (err == ESP_OK) {
        err = i2s_channel_enable(channel);
    }
    if (err != ESP_OK) {
        i2s_del_channel(channel);
    }
    return err;
}

esp_err_t audio_i2s_start_tx(i2s_chan_handle_t *tx)
{
    i2s_chan_config_t cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    i2s_std_gpio_config_t pins = {
        .mclk = BOARD_I2S_MCLK,
        .bclk = BOARD_CODEC_I2S_BCLK,
        .ws = BOARD_CODEC_I2S_WS,
        .dout = BOARD_CODEC_I2S_DOUT,
        .din = I2S_GPIO_UNUSED,
    };

    cfg.auto_clear = true;
    ESP_RETURN_ON_ERROR(i2s_new_channel(&cfg, tx, NULL), TAG, "I2S TX init failed");
    return start_channel(*tx, &pins);
}

esp_err_t audio_i2s_start_rx(i2s_chan_handle_t *rx)
{
    i2s_chan_config_t cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
    i2s_std_gpio_config_t pins = {
        .mclk = BOARD_I2S_MCLK,
        .bclk = BOARD_MIC_I2S_BCLK,
        .ws = BOARD_MIC_I2S_WS,
        .dout = I2S_GPIO_UNUSED,
        .din = BOARD_MIC_I2S_DIN,
    };

    ESP_RETURN_ON_ERROR(i2s_new_channel(&cfg, NULL, rx), TAG, "I2S RX init failed");
    return start_channel(*rx, &pins);
}

void audio_i2s_stop(i2s_chan_handle_t channel)
{
    i2s_chan_info_t info;

    /* esp_codec_dev may have disabled the channel already */
    if (i2s_channel_get_info(channel, &info) == ESP_OK && info.is_enabled) {
        i2s_channel_disable(channel);
    }
    i2s_del_channel(channel);
}
