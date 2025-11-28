#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>

#define AUDIO_INPUT_SAMPLE_RATE  16000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000

#define AUDIO_I2S_MIC_GPIO_WS   GPIO_NUM_4
#define AUDIO_I2S_MIC_GPIO_SCK  GPIO_NUM_6
#define AUDIO_I2S_MIC_GPIO_DIN  GPIO_NUM_5
#define AUDIO_I2S_SPK_GPIO_DOUT GPIO_NUM_7
#define AUDIO_I2S_SPK_GPIO_BCLK GPIO_NUM_15
#define AUDIO_I2S_SPK_GPIO_LRCK GPIO_NUM_16

#define BUILTIN_LED_GPIO        GPIO_NUM_48  // 板载 LED 引脚，用于状态指示
#define POWER_BUTTON_GPIO       GPIO_NUM_9   // 电源按键
#define TOUCH_BUTTON_GPIO       GPIO_NUM_8  // 触摸按钮引脚
#define VOLUME_UP_BUTTON_GPIO   GPIO_NUM_0   // 音量增加按钮引脚
#define VOLUME_DOWN_BUTTON_GPIO GPIO_NUM_3 // 音量减少按钮引脚

#define DISPLAY_BACKLIGHT_PIN GPIO_NUM_42  // 显示屏背光控制引脚
#define DISPLAY_MOSI_PIN      GPIO_NUM_47  // 显示屏 MOSI（主出从入）引脚，用于数据传输
#define DISPLAY_CLK_PIN       GPIO_NUM_21   // 显示屏时钟引脚，用于同步数据传输
#define DISPLAY_DC_PIN        GPIO_NUM_40  // 显示屏数据/命令选择引脚
#define DISPLAY_RST_PIN       GPIO_NUM_45  // 显示屏复位引脚
#define DISPLAY_CS_PIN        GPIO_NUM_41   // 显示屏片选引脚

#define LCD_TYPE_ST7789_SERIAL
#define DISPLAY_WIDTH   240
#define DISPLAY_HEIGHT  320
#define DISPLAY_MIRROR_X true
#define DISPLAY_MIRROR_Y false
#define DISPLAY_SWAP_XY false
#define DISPLAY_INVERT_COLOR    true
#define DISPLAY_RGB_ORDER  LCD_RGB_ELEMENT_ORDER_RGB
#define DISPLAY_OFFSET_X  0
#define DISPLAY_OFFSET_Y  0
#define DISPLAY_BACKLIGHT_OUTPUT_INVERT false
#define DISPLAY_SPI_MODE 0

//SD卡SDMMC引脚定义
#define SD_PIN_CLK GPIO_NUM_14  //SPI SCLK
#define SD_PIN_CMD GPIO_NUM_39 //SPI MOSI
#define SD_PIN_D0 GPIO_NUM_38//SPI MISO

#endif // _BOARD_CONFIG_H_
