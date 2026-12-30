#include "ssd1315.h"
#include "i2c.h"

// OLED 解析度
#define SSD1315_WIDTH   128
#define SSD1315_HEIGHT  64

// OLED 畫面緩衝區，每個 bit 對應一個像素
static uint8_t framebuffer[SSD1315_WIDTH * SSD1315_HEIGHT / 8];
// 5x7 英文字母字型表（A-Z）
static const uint8_t font_letters[26][5] =
{
    {0x7E, 0x09, 0x09, 0x09, 0x7E}, // A
    {0x7F, 0x49, 0x49, 0x49, 0x36}, // B
    {0x3E, 0x41, 0x41, 0x41, 0x22}, // C
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, // D
    {0x7F, 0x49, 0x49, 0x49, 0x41}, // E
    {0x7F, 0x09, 0x09, 0x09, 0x01}, // F
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, // G
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, // H
    {0x00, 0x41, 0x7F, 0x41, 0x00}, // I
    {0x20, 0x40, 0x41, 0x3F, 0x01}, // J
    {0x7F, 0x08, 0x14, 0x22, 0x41}, // K
    {0x7F, 0x40, 0x40, 0x40, 0x40}, // L
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, // M
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, // N
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, // O
    {0x7F, 0x09, 0x09, 0x09, 0x06}, // P
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, // Q
    {0x7F, 0x09, 0x19, 0x29, 0x46}, // R
    {0x46, 0x49, 0x49, 0x49, 0x31}, // S
    {0x01, 0x01, 0x7F, 0x01, 0x01}, // T
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, // U
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, // V
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, // W
    {0x63, 0x14, 0x08, 0x14, 0x63}, // X
    {0x07, 0x08, 0x70, 0x08, 0x07}, // Y
    {0x61, 0x51, 0x49, 0x45, 0x43}  // Z
};

// 5x7 數字點陣字型表（0～9）
static const uint8_t font_numbers[10][5] =
{
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 0
    {0x00, 0x42, 0x7F, 0x40, 0x00}, // 1
    {0x42, 0x61, 0x51, 0x49, 0x46}, // 2
    {0x21, 0x41, 0x45, 0x4B, 0x31}, // 3
    {0x18, 0x14, 0x12, 0x7F, 0x10}, // 4
    {0x27, 0x45, 0x45, 0x45, 0x39}, // 5
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, // 6
    {0x01, 0x71, 0x09, 0x05, 0x03}, // 7
    {0x36, 0x49, 0x49, 0x49, 0x36}, // 8
    {0x06, 0x49, 0x49, 0x29, 0x1E}  // 9
};
// 傳送控制指令給 OLED

void SSD1315_WriteCommand(uint8_t cmd)
{
    // 建立兩個 byte 的傳送陣列
    uint8_t data[2];

    // 0x00 表示接下來傳送的是控制指令
    data[0] = 0x00;

    // 要傳送的指令內容
    data[1] = cmd;

    // 透過 I2C1 傳送資料給 OLED
    HAL_I2C_Master_Transmit(
        &hi2c1,
        SSD1315_ADDR,
        data,
        2,
        100
    );
}

// 初始化 OLED 螢幕
void SSD1315_Init(void)
{
    // 等待 OLED 電源穩定
    HAL_Delay(100);

    SSD1315_WriteCommand(0xAE); // 關閉顯示

    SSD1315_WriteCommand(0xD5); // 設定顯示時脈display clock
    SSD1315_WriteCommand(0x80); //Ratio/Oscillator Frequency

    SSD1315_WriteCommand(0xA8); // 設定多工比例 Multiplex Ratio
    SSD1315_WriteCommand(0x3F); // 128*64 64 MUX 00111111 3F

    SSD1315_WriteCommand(0xD3); // 設定顯示偏移 offset
    SSD1315_WriteCommand(0x00); // 不偏移

    SSD1315_WriteCommand(0x40); // 設定顯示起始行

    SSD1315_WriteCommand(0x8D); // 設定電荷幫浦
    SSD1315_WriteCommand(0x14); // 啟用電荷幫浦

    SSD1315_WriteCommand(0x20); // 設定記憶體定址模式
    SSD1315_WriteCommand(0x00); // 水平定址模式


    SSD1315_WriteCommand(0xA1); // 設定水平顯示方向
    SSD1315_WriteCommand(0xC8); // 設定垂直掃描方向

    SSD1315_WriteCommand(0xDA); // 設定 COM 腳位
    SSD1315_WriteCommand(0x12);

    SSD1315_WriteCommand(0x81); // 設定對比度 Contrast Control
    SSD1315_WriteCommand(0x7F);

    SSD1315_WriteCommand(0xD9); // 設定預充電週期
    SSD1315_WriteCommand(0x22);

    SSD1315_WriteCommand(0xDB); // 設定 VCOMH 電壓
    SSD1315_WriteCommand(0x20);

    SSD1315_WriteCommand(0xA4); // 依照記憶體內容顯示
    SSD1315_WriteCommand(0xA6); // 正常顯示模式
    SSD1315_WriteCommand(0xAF); // 開啟顯示
}

// 填充整個畫面緩衝區
void SSD1315_Fill(uint8_t data)
{
    for (uint16_t i = 0; i < sizeof(framebuffer); i++)
    {
        framebuffer[i] = data;
    }
}

void SSD1315_DrawPixel(uint8_t x, uint8_t y, uint8_t color)
{
    // 檢查座標是否超出螢幕範圍
    if (x >= SSD1315_WIDTH || y >= SSD1315_HEIGHT)
    {
        return;
    }

    // 計算像素所在的 Page
    uint8_t page = y / 8;

    // 計算 framebuffer 的陣列索引
    uint16_t index = page * SSD1315_WIDTH + x;

    // 計算像素所在的 bit
    uint8_t bit = y % 8;

    if (color)
    {
        // 點亮像素
        framebuffer[index] |= (1 << bit);
    }
    else
    {
        // 關閉像素
        framebuffer[index] &= ~(1 << bit);
    }
}

// 將畫面緩衝區傳送至 OLED
void SSD1315_UpdateScreen(void)
{
    // 設定 Column 範圍：0 ~ 127
    SSD1315_WriteCommand(0x21);
    SSD1315_WriteCommand(0x00);
    SSD1315_WriteCommand(0x7F);

    // 設定 Page 範圍：0 ~ 7
    SSD1315_WriteCommand(0x22);
    SSD1315_WriteCommand(0x00);
    SSD1315_WriteCommand(0x07);

    // 建立傳送陣列
    uint8_t buffer[129];

    // 0x40 表示接下來是顯示資料
    buffer[0] = 0x40;

    // 依序傳送 8 個 Pages
    for (uint8_t page = 0; page < 8; page++)
    {
        // 複製目前 Page 的 128 bytes
        for (uint16_t x = 0; x < 128; x++)
        {
            buffer[x + 1] = framebuffer[page * 128 + x];
        }

        // 透過 I2C 傳送顯示資料
        HAL_I2C_Master_Transmit(
            &hi2c1, SSD1315_ADDR, buffer, 129, 100);
    }
}

// 在指定座標繪製字元
void SSD1315_DrawChar(uint8_t x, uint8_t y, char ch)
{
    const uint8_t *font;

    // 判斷是否為大寫英文字母
    if (ch >= 'A' && ch <= 'Z')
    {
        font = font_letters[ch - 'A'];
    }
    // 判斷是否為數字
    else if (ch >= '0' && ch <= '9')
    {
        font = font_numbers[ch - '0'];
    }
    // 不支援的字元直接略過
    else
    {
        return;
    }

    // 遍歷字型的 5 個 Column
    for (uint8_t col = 0; col < 5; col++)
    {
        // 遍歷每個 Column 的 7 個 bit
        for (uint8_t row = 0; row < 7; row++)
        {
            if (font[col] & (1 << row))
            {
                SSD1315_DrawPixel(x + col, y + row, 1);
            }
        }
    }
}

// 在指定座標繪製字串
void SSD1315_DrawString(uint8_t x, uint8_t y, const char *str)
{
    // 逐一讀取字元，直到字串結束
    while (*str != '\0')
    {
        // 避免字元超出螢幕右側
        if (x + 5 > SSD1315_WIDTH)
        {
            break;
        }

        // 繪製目前字元
        SSD1315_DrawChar(x, y, *str);

        // 移動至下一個字元的顯示位置
        x += 6;

        // 指標移動至下一個字元
        str++;
    }
}

// 繪製水平線
void SSD1315_DrawHLine(uint8_t x, uint8_t y,
                      uint8_t length)
{
    for (uint16_t i = 0; i < length; i++)
    {
        if (x + i >= SSD1315_WIDTH)
        {
            break;
        }

        SSD1315_DrawPixel(x + i, y, 1);
    }
}

// 繪製垂直線
void SSD1315_DrawVLine(uint8_t x, uint8_t y,
                      uint8_t length)
{
    for (uint16_t i = 0; i < length; i++)
    {
        if (y + i >= SSD1315_HEIGHT)
        {
            break;
        }

        SSD1315_DrawPixel(x, y + i, 1);
    }
}