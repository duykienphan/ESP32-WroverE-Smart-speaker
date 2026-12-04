#include <math.h>

#include "es7243_adc.h"
#include "es8311_codec.h"
#include "esp_check.h"
#include "esp_codec_dev.h"
#include "esp_codec_dev_defaults.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "audio_bus.h"
#include "board.h"
#include "tests.h"

#define TONE_HZ             1000
#define TONE_SECONDS        1       /* per volume step */
#define TONE_AMPLITUDE      8000    /* -12 dBFS */
#define MAX_SECONDS         2       /* full-scale burst; longer can overheat a small speaker */
#define MAX_WARN_SECONDS    3
#define RECORD_SECONDS      2
#define SETTLE_BLOCKS       20      /* skipped while the ADC output settles */
#define MIC_GAIN_DB         24.0f
#define MIC_MIN_SWING       2000
#define BLOCK_FRAMES        (AUDIO_SAMPLE_RATE / 100)   /* 10 ms, holds whole 1 kHz periods */

static const char *TAG = "TEST_AUDIO";

static int16_t s_block[BLOCK_FRAMES][2];

/* esp_codec_dev maps 0..100 to -50..0 dB on the ES8311 DAC: -30, -20, -10, 0 dB */
static const int s_volumes[] = { 40, 60, 80, 100 };

typedef struct {
    i2s_chan_handle_t channel;
    const audio_codec_ctrl_if_t *ctrl;
    const audio_codec_data_if_t *data;
    const audio_codec_gpio_if_t *gpio;
    const audio_codec_if_t *codec;
    esp_codec_dev_handle_t dev;
} audio_dev_t;

static void close_device(audio_dev_t *audio)
{
    esp_codec_dev_delete(audio->dev);
    audio_codec_delete_codec_if(audio->codec);
    audio_codec_delete_ctrl_if(audio->ctrl);
    audio_codec_delete_gpio_if(audio->gpio);
    audio_codec_delete_data_if(audio->data);
    audio_i2s_stop(audio->channel);
}

/* Needs audio->channel running: ES7243 takes register writes only while MCLK is on */
static esp_err_t open_device(audio_dev_t *audio, uint8_t addr, esp_codec_dev_type_t type)
{
    bool playback = (type == ESP_CODEC_DEV_TYPE_OUT);
    i2c_master_bus_handle_t bus;
    ESP_RETURN_ON_ERROR(audio_i2c_get(&bus), TAG, "I2C");

    audio_codec_i2c_cfg_t i2c_cfg = {
        .port = I2C_NUM_0,
        .addr = addr << 1,      /* the library expects an 8-bit address */
        .bus_handle = bus,
    };
    audio_codec_i2s_cfg_t i2s_cfg = {
        .port = playback ? I2S_NUM_0 : I2S_NUM_1,
        .tx_handle = playback ? audio->channel : NULL,
        .rx_handle = playback ? NULL : audio->channel,
    };
    audio->ctrl = audio_codec_new_i2c_ctrl(&i2c_cfg);
    audio->data = audio_codec_new_i2s_data(&i2s_cfg);
    audio->gpio = audio_codec_new_gpio();
    ESP_RETURN_ON_FALSE(audio->ctrl && audio->data && audio->gpio, ESP_FAIL, TAG, "Codec interface init failed");

    if (playback) {
        es8311_codec_cfg_t cfg = {
            .ctrl_if = audio->ctrl,
            .gpio_if = audio->gpio,
            .codec_mode = ESP_CODEC_DEV_WORK_MODE_DAC,
            .pa_pin = BOARD_PA_CTRL,
            .use_mclk = true,
        };
        audio->codec = es8311_codec_new(&cfg);
    } else {
        es7243_codec_cfg_t cfg = { .ctrl_if = audio->ctrl };
        audio->codec = es7243_codec_new(&cfg);
    }
    ESP_RETURN_ON_FALSE(audio->codec, ESP_FAIL, TAG, "Codec init failed");

    esp_codec_dev_cfg_t dev_cfg = {
        .dev_type = type,
        .codec_if = audio->codec,
        .data_if = audio->data,
    };
    esp_codec_dev_sample_info_t format = {
        .bits_per_sample = 16,
        .channel = 2,
        .sample_rate = AUDIO_SAMPLE_RATE,
    };
    audio->dev = esp_codec_dev_new(&dev_cfg);
    ESP_RETURN_ON_FALSE(audio->dev, ESP_ERR_NO_MEM, TAG, "Codec device init failed");
    return esp_codec_dev_open(audio->dev, &format);
}

static esp_err_t write_tone(esp_codec_dev_handle_t dev, int amplitude, int seconds)
{
    for (int i = 0; i < BLOCK_FRAMES; i++) {
        int16_t sample = amplitude * sinf(2.0f * (float)M_PI * TONE_HZ * i / AUDIO_SAMPLE_RATE);
        s_block[i][0] = sample;
        s_block[i][1] = sample;
    }

    for (int i = 0; i < seconds * 100; i++) {
        ESP_RETURN_ON_ERROR(esp_codec_dev_write(dev, s_block, sizeof(s_block)), TAG, "Write failed");
    }
    return ESP_OK;
}

static esp_err_t play_tone(esp_codec_dev_handle_t dev)
{
    for (size_t step = 0; step < sizeof(s_volumes) / sizeof(s_volumes[0]); step++) {
        ESP_RETURN_ON_ERROR(esp_codec_dev_set_out_vol(dev, s_volumes[step]), TAG, "Volume setup failed");
        ESP_LOGI(TAG, "Volume %d (%d dB)", s_volumes[step], s_volumes[step] / 2 - 50);
        ESP_RETURN_ON_ERROR(write_tone(dev, TONE_AMPLITUDE, TONE_SECONDS), TAG, "Tone");
    }

    /* Full scale at 0 dB volume: the largest clean output, for scope measurement */
    ESP_LOGW(TAG, "MAX OUTPUT in %d s: take earphones out of your ears", MAX_WARN_SECONDS);
    vTaskDelay(pdMS_TO_TICKS(MAX_WARN_SECONDS * 1000));
    ESP_RETURN_ON_ERROR(esp_codec_dev_set_out_vol(dev, 100), TAG, "Volume setup failed");
    ESP_LOGI(TAG, "MAX OUTPUT: 0 dBFS, 0 dB volume, %d s", MAX_SECONDS);
    return write_tone(dev, INT16_MAX, MAX_SECONDS);
}

esp_err_t test_speaker(void)
{
    audio_dev_t audio = {0};

    ESP_LOGI(TAG, "Check: %d Hz tone gets louder in %d steps of %d s", TONE_HZ,
             (int)(sizeof(s_volumes) / sizeof(s_volumes[0])), TONE_SECONDS);
    ESP_RETURN_ON_ERROR(audio_i2s_start_tx(&audio.channel), TAG, "I2S");

    esp_err_t err = open_device(&audio, BOARD_ES8311_I2C_ADDR, ESP_CODEC_DEV_TYPE_OUT);
    if (err == ESP_OK) {
        err = play_tone(audio.dev);
    }
    close_device(&audio);
    return err;
}

static esp_err_t measure_swing(esp_codec_dev_handle_t dev)
{
    ESP_RETURN_ON_ERROR(esp_codec_dev_set_in_gain(dev, MIC_GAIN_DB), TAG, "Gain setup failed");
    ESP_LOGI(TAG, "Speak or clap for %d s", RECORD_SECONDS);

    int min[2] = { INT16_MAX, INT16_MAX };
    int max[2] = { INT16_MIN, INT16_MIN };

    for (int block = 0; block < SETTLE_BLOCKS + RECORD_SECONDS * 100; block++) {
        ESP_RETURN_ON_ERROR(esp_codec_dev_read(dev, s_block, sizeof(s_block)), TAG, "Read failed");
        if (block < SETTLE_BLOCKS) {
            continue;
        }
        for (int i = 0; i < BLOCK_FRAMES; i++) {
            for (int ch = 0; ch < 2; ch++) {
                int sample = s_block[i][ch];
                if (sample < min[ch]) {
                    min[ch] = sample;
                }
                if (sample > max[ch]) {
                    max[ch] = sample;
                }
            }
        }
    }

    int left = max[0] - min[0];
    int right = max[1] - min[1];
    ESP_LOGI(TAG, "Swing: left %d, right %d (minimum %d)", left, right, MIC_MIN_SWING);
    return (left >= MIC_MIN_SWING || right >= MIC_MIN_SWING) ? ESP_OK : ESP_ERR_INVALID_RESPONSE;
}

esp_err_t test_mic(void)
{
    audio_dev_t audio = {0};

    uint8_t addr = audio_es7243_addr();
    ESP_RETURN_ON_FALSE(addr, ESP_ERR_NOT_FOUND, TAG, "ES7243 was not found by the I2C test");
    ESP_RETURN_ON_ERROR(audio_i2s_start_rx(&audio.channel), TAG, "I2S");

    esp_err_t err = open_device(&audio, addr, ESP_CODEC_DEV_TYPE_IN);
    if (err == ESP_OK) {
        err = measure_swing(audio.dev);
    }
    close_device(&audio);
    return err;
}
