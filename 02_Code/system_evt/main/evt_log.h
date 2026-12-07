#ifndef EVT_LOG_H
#define EVT_LOG_H

#include "esp_err.h"

/* Copies every log line into a RAM buffer, while still printing it on UART */
esp_err_t evt_log_start(void);
/* Stops the copy and appends the buffer to the microSD card in one write */
esp_err_t evt_log_save(void);

#endif /* EVT_LOG_H */
