#ifndef BOARD_H
#define BOARD_H

#include "driver/gpio.h"

/* I2C: ES8311 codec and ES7243 ADC */
#define BOARD_I2C_SDA           GPIO_NUM_18
#define BOARD_I2C_SCL           GPIO_NUM_23
#define BOARD_ES8311_I2C_ADDR   0x18           
#define BOARD_I2S_MCLK          GPIO_NUM_0

/* ES8311 codec */
#define BOARD_CODEC_I2S_BCLK    GPIO_NUM_5
#define BOARD_CODEC_I2S_WS      GPIO_NUM_25
#define BOARD_CODEC_I2S_DOUT    GPIO_NUM_26     /* ESP32 to codec */
#define BOARD_CODEC_I2S_DIN     GPIO_NUM_35     /* codec to ESP32 */

/* ES7243 microphone ADC */
#define BOARD_MIC_I2S_BCLK      GPIO_NUM_32
#define BOARD_MIC_I2S_WS        GPIO_NUM_33
#define BOARD_MIC_I2S_DIN       GPIO_NUM_36

#define BOARD_PA_CTRL           GPIO_NUM_21     /* NS4150 CTRL */
#define BOARD_JACK_DETECT       GPIO_NUM_19  

/* microSD */
#define BOARD_SD_CLK            GPIO_NUM_14
#define BOARD_SD_CMD            GPIO_NUM_15
#define BOARD_SD_D0             GPIO_NUM_2
#define BOARD_SD_D1             GPIO_NUM_4
#define BOARD_SD_D2             GPIO_NUM_12     
#define BOARD_SD_D3             GPIO_NUM_13
#define BOARD_SD_POWER          GPIO_NUM_13    
#define BOARD_SD_DETECT         GPIO_NUM_34

/* LEDs */
#define BOARD_LED_GREEN         GPIO_NUM_22
#define BOARD_LED_BLUE          GPIO_NUM_27
#define BOARD_KEYS_ADC          GPIO_NUM_39 // range: SW3=2.41V, SW4=1.98V, SW5=1.57V, SW6=1.18V

#endif /* BOARD_H */
