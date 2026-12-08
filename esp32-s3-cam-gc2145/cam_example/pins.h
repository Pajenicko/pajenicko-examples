#pragma once
// Pinout desky ESP32-S3-CAM (kopie rozměrů AiThinker ESP32-CAM, ale JINÝ pinout).
// Piny kamery jsou dané zapojením desky, ne senzorem (OV2640 / GC2145 sdílí stejné).
#define PWDN_GPIO_NUM   -1
#define RESET_GPIO_NUM  -1
#define XCLK_GPIO_NUM   15
#define SIOD_GPIO_NUM    4   // SCCB (I2C) data
#define SIOC_GPIO_NUM    5   // SCCB (I2C) clock
#define Y9_GPIO_NUM     16
#define Y8_GPIO_NUM     17
#define Y7_GPIO_NUM     18
#define Y6_GPIO_NUM     12
#define Y5_GPIO_NUM     10
#define Y4_GPIO_NUM      8
#define Y3_GPIO_NUM      9
#define Y2_GPIO_NUM     11
#define VSYNC_GPIO_NUM   6
#define HREF_GPIO_NUM    7
#define PCLK_GPIO_NUM   13

#define LED_RGB_PIN     48   // WS2812B na desce
#define LED_FLASH_PIN   47   // výstup pro externí FLASH LED (přes tranzistor!)
#define LED_STATUS_PIN   2   // podle Prusy; na této desce nemusí být osazena
#define SD_CLK_PIN      39   // microSD (1-bit SDMMC)
#define SD_CMD_PIN      38
#define SD_D0_PIN       40
