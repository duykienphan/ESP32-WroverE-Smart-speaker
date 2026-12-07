#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_attr.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"

#include "evt_log.h"
#include "tests/tests.h"

#define LOG_BUF_SIZE    (64 * 1024)     /* one EVT run logs about 10 KB */
#define LINE_MAX_LEN    256
#define LOG_FILE        "/sdcard/EVT_LOG.TXT"    /* 8.3 name: FATFS long names are off */

#define TAIL_SIZE       4096            /* last part of the log, kept across a reset */
#define TAIL_MAGIC      0x45565431u     /* "EVT1": RTC memory holds random data after power-on */
#define MAX_CRASH_SAVES 3               /* stops a reset loop from writing the card on every boot */

static const char *TAG = "EVT_LOG";

/* Survives software, brownout and watchdog resets, but not power-on */
typedef struct {
    uint32_t magic;
    uint32_t run_done;
    uint32_t crash_saves;
    uint32_t pos;                       /* bytes written so far; the ring index is pos % TAIL_SIZE */
    char data[TAIL_SIZE];
} log_tail_t;

static RTC_NOINIT_ATTR log_tail_t s_tail;

static vprintf_like_t s_uart_vprintf;
static char *s_buf;
static size_t s_len;
static bool s_truncated;
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;

static const char *reason_name(esp_reset_reason_t reason)
{
    static const char *const names[] = {
        [ESP_RST_UNKNOWN]   = "UNKNOWN",
        [ESP_RST_POWERON]   = "POWERON",
        [ESP_RST_EXT]       = "EXTERNAL",
        [ESP_RST_SW]        = "SOFTWARE",
        [ESP_RST_PANIC]     = "PANIC",
        [ESP_RST_INT_WDT]   = "INT_WDT",
        [ESP_RST_TASK_WDT]  = "TASK_WDT",
        [ESP_RST_WDT]       = "WDT",
        [ESP_RST_DEEPSLEEP] = "DEEPSLEEP",
        [ESP_RST_BROWNOUT]  = "BROWNOUT",
        [ESP_RST_SDIO]      = "SDIO",
    };
    return (size_t)reason < sizeof(names) / sizeof(names[0]) ? names[reason] : "OTHER";
}

static void tail_append(const char *src, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        s_tail.data[s_tail.pos % TAIL_SIZE] = src[i];
        s_tail.pos++;
    }
}

static int log_hook(const char *fmt, va_list args)
{
    char line[LINE_MAX_LEN];
    va_list copy;

    va_copy(copy, args);
    int n = vsnprintf(line, sizeof(line), fmt, copy);
    va_end(copy);

    if (n > 0) {
        size_t len = (size_t)n < sizeof(line) ? (size_t)n : sizeof(line) - 1;

        portENTER_CRITICAL(&s_lock);
        if (s_len + len <= LOG_BUF_SIZE) {
            memcpy(s_buf + s_len, line, len);
            s_len += len;
        } else {
            s_truncated = true;
        }
        tail_append(line, len);
        portEXIT_CRITICAL(&s_lock);
    }
    return s_uart_vprintf(fmt, args);
}

/* Appends the tail of an interrupted run to the card in one write */
static void save_interrupted_run(esp_reset_reason_t reason)
{
    size_t len = s_tail.pos < TAIL_SIZE ? s_tail.pos : TAIL_SIZE;
    size_t start = s_tail.pos < TAIL_SIZE ? 0 : s_tail.pos % TAIL_SIZE;
    char header[96];
    int header_len = snprintf(header, sizeof(header),
                              "\n========== PREVIOUS RUN INTERRUPTED (%s), last %u bytes ==========\n",
                              reason_name(reason), (unsigned)len);

    char *out = heap_caps_malloc(header_len + len, MALLOC_CAP_SPIRAM);
    if (!out) {
        ESP_LOGE(TAG, "No PSRAM to save the interrupted run");
        return;
    }
    memcpy(out, header, header_len);
    memcpy(out + header_len, s_tail.data + start, len - start);    /* oldest part of the ring */
    memcpy(out + header_len + len - start, s_tail.data, start);    /* wrapped part */

    if (sdcard_append_file(LOG_FILE, out, header_len + len) == ESP_OK) {
        ESP_LOGW(TAG, "Interrupted run saved to %s", LOG_FILE);
    }
    free(out);
}

esp_err_t evt_log_start(void)
{
    esp_reset_reason_t reason = esp_reset_reason();
    bool tail_valid = s_tail.magic == TAIL_MAGIC && reason != ESP_RST_POWERON;
    bool interrupted = tail_valid && !s_tail.run_done;

    if (!interrupted) {
        s_tail.crash_saves = 0;
    } else if (s_tail.crash_saves < MAX_CRASH_SAVES) {
        s_tail.crash_saves++;
        save_interrupted_run(reason);
    } else {
        ESP_LOGW(TAG, "%u interrupted runs in a row, not saving more", MAX_CRASH_SAVES);
    }

    s_tail.magic = TAIL_MAGIC;
    s_tail.run_done = 0;
    s_tail.pos = 0;

    s_buf = heap_caps_malloc(LOG_BUF_SIZE, MALLOC_CAP_SPIRAM);
    ESP_RETURN_ON_FALSE(s_buf, ESP_ERR_NO_MEM, TAG, "No PSRAM for the log buffer");

    /* Separates runs, since every run appends to the same file */
    s_len = snprintf(s_buf, LOG_BUF_SIZE, "\n========== EVT RUN ==========\n");
    s_uart_vprintf = esp_log_set_vprintf(log_hook);

    ESP_LOGI(TAG, "Reset reason: %s", reason_name(reason));
    return ESP_OK;
}

esp_err_t evt_log_save(void)
{
    ESP_RETURN_ON_FALSE(s_buf, ESP_ERR_INVALID_STATE, TAG, "Log capture not started");

    /* Stop copying first, so the save messages below do not change the buffers */
    esp_log_set_vprintf(s_uart_vprintf);
    s_tail.run_done = 1;
    s_tail.crash_saves = 0;

    if (s_truncated) {
        ESP_LOGW(TAG, "Buffer full, log truncated at %u bytes", (unsigned)s_len);
    }

    esp_err_t err = sdcard_append_file(LOG_FILE, s_buf, s_len);
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "Saved %u bytes to %s", (unsigned)s_len, LOG_FILE);
    }

    free(s_buf);
    s_buf = NULL;
    return err;
}
