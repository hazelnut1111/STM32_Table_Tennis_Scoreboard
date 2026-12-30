// 防止Header重複引入
#ifndef SSD1315_H
#define SSD1315_H

// 引入 HAL 函式庫
#include "stm32f1xx_hal.h"

// OLED 的 I2C 位址為 0x3C
// HAL 要求將 7-bit 位址左移一位
#define SSD1315_ADDR (0x3C << 1)

// 初始化 OLED
void SSD1315_Init(void);

// 傳送控制指令給 OLED
void SSD1315_WriteCommand(uint8_t cmd);

// 填充整個 OLED 螢幕
// 0x00：所有像素熄滅
// 0xFF：所有像素點亮
void SSD1315_Fill(uint8_t data);
// 控制單一像素
void SSD1315_DrawPixel(uint8_t x, uint8_t y, uint8_t color);
// 將畫面緩衝區傳送至 OLED
void SSD1315_UpdateScreen(void);
// 在指定座標繪製字元
void SSD1315_DrawChar(uint8_t x, uint8_t y, char ch);
// 在指定座標繪製字串
void SSD1315_DrawString(uint8_t x, uint8_t y, const char *str);
// 繪製水平線
void SSD1315_DrawHLine(uint8_t x, uint8_t y, uint8_t length);

// 繪製垂直線
void SSD1315_DrawVLine(uint8_t x, uint8_t y, uint8_t length);
#endif // 結束標頭檔保護