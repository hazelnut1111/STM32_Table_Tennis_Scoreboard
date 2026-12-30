#include "seven_segment.h"
#include "main.h"
static const uint8_t segment_table[] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66,// 0-4
    0x6D, 0x7D, 0x07, 0x7F, 0x6F,//5-9
};

 // 7 segments GPIO pins
static const uint16_t segment_pins[] = {
    GPIO_PIN_0, GPIO_PIN_1, GPIO_PIN_2, GPIO_PIN_3, GPIO_PIN_4,
    GPIO_PIN_5, GPIO_PIN_6
};

// 4 digital GPIO pins
static const uint16_t digit_pins[] = {
    GPIO_PIN_0, GPIO_PIN_1, GPIO_PIN_8, GPIO_PIN_9
};

// 四個位數的顯示資料，由主程式更新、中斷讀取
static volatile uint8_t display_buffer[4] = {0, 0, 0, 0};

// 目前掃描的位數索引（0～3）
static uint8_t current_digit = 0;

// 設定七個 Segment 的顯示狀態
// 呼叫前必須先關閉所有 Digit
static void SevenSegment_SetNumber(uint8_t number)
{
    // 防止陣列索引超出範圍
    if (number > 9)
    {
        return;
    }

    // 從查找表取得對應的顯示資料
    uint8_t pattern = segment_table[number];

    // 依序檢查 Bit 0～6
    for (uint8_t i = 0; i < 7; i++)
    {
        if (pattern & (1 << i))
        {
            // 共陽極：LOW 點亮
            HAL_GPIO_WritePin(GPIOA, segment_pins[i],
                              GPIO_PIN_RESET);
        }
        else
        {
            // 共陽極：HIGH 熄滅
            HAL_GPIO_WritePin(GPIOA, segment_pins[i],
                              GPIO_PIN_SET);
        }
    }
}

// 關閉所有位數，避免切換時產生殘影
static void SevenSegment_AllDigitsOff(void)
{
    for (uint8_t i = 0; i < 4; i++)
    {
        HAL_GPIO_WritePin(GPIOB, digit_pins[i],
                          GPIO_PIN_RESET);
    }
}
// 每次呼叫只掃描一個位數
void SevenSegment_Scan(void)
{
    // 1. 關閉所有位數，避免殘影
    SevenSegment_AllDigitsOff();

    // 2. 設定目前位數的 Segment
    SevenSegment_SetNumber(display_buffer[current_digit]);

    // 3. 開啟目前位數（共陽極 HIGH）
    HAL_GPIO_WritePin(GPIOB, digit_pins[current_digit],
                      GPIO_PIN_SET);

    // 4. 移動至下一個位數
    current_digit++;

    // 5. 完成四位掃描後，回到第一位
    if (current_digit >= 4)
    {
        current_digit = 0;
    }
}
// 更新雙方比分
void SevenSegment_SetScore(uint8_t scoreA, uint8_t scoreB)
{
    // 限制顯示範圍為 0～99
    if (scoreA > 99) scoreA = 99;
    if (scoreB > 99) scoreB = 99;

    // 保存原本的中斷狀態
    uint32_t primask = __get_PRIMASK();

    // 暫時關閉可屏蔽中斷
    __disable_irq();

    display_buffer[0] = scoreA / 10;
    display_buffer[1] = scoreA % 10;

    display_buffer[2] = scoreB / 10;
    display_buffer[3] = scoreB % 10;

    // 恢復原本的中斷狀態
    __set_PRIMASK(primask);
}