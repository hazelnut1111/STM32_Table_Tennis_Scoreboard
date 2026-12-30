#include "button.h"
//防彈跳時間（毫秒）
#define DEBOUNCE_TIME 20U
typedef enum
{
    BUTTON_IDLE = 0,
    BUTTON_DEBOUNCE_PRESS,
    BUTTON_PRESS,
    BUTTON_DEBOUNCE_RELEASE,
} Button_State;

// 每顆按鍵的資料
typedef struct
{
    Button_State state;
    uint32_t last_tick;
    uint8_t event;
    volatile uint8_t irq_pending;
} Button_Data;

// 建立按鍵資料陣列
static Button_Data buttons[BUTTON_COUNT];

// 按鍵 GPIO Port 對應表
// 指向 GPIO 暫存器結構體的指標
static GPIO_TypeDef * const button_ports[BUTTON_COUNT] =
{
    BTN_A_GPIO_Port,
    BTN_B_GPIO_Port,
    BTN_C_GPIO_Port
};

// 按鍵 GPIO Pin 對應表
static const uint16_t button_pins[BUTTON_COUNT] =
{
    BTN_A_Pin,
    BTN_B_Pin,
    BTN_C_Pin
};
// 初始化所有按鍵的軟體狀態
void Button_Init(void)
{
    for (uint8_t i = 0; i < BUTTON_COUNT; i++)
    {
        buttons[i].state = BUTTON_IDLE;
        buttons[i].last_tick = 0;
        buttons[i].event = 0;
        buttons[i].irq_pending = 0;
    }
}
// 接收按鍵外部中斷通知
void Button_EXTI(uint16_t GPIO_Pin)
{
    for (uint8_t i = 0; i < BUTTON_COUNT; i++)
    {
        if (GPIO_Pin == button_pins[i])
        {
            buttons[i].irq_pending = 1;
            break;
        }
    }
}
// 處理所有按鍵的防彈跳
void Button_Process(void)
{
    // 取得目前系統時間（毫秒）
    uint32_t now = HAL_GetTick();

    for (uint8_t i = 0; i < BUTTON_COUNT; i++)
    {
        // 讀取目前按鍵的 GPIO 狀態
        GPIO_PinState pin_state =
            HAL_GPIO_ReadPin(button_ports[i], button_pins[i]);

        switch (buttons[i].state)
        {
            case BUTTON_IDLE:
            {
                uint32_t primask = __get_PRIMASK();
                __disable_irq();

                uint8_t pending = buttons[i].irq_pending;

                // 重新讀取 GPIO 狀態
                pin_state = HAL_GPIO_ReadPin(
                    button_ports[i], button_pins[i]);

                buttons[i].irq_pending = 0;

                __set_PRIMASK(primask);

                if (pending && pin_state == GPIO_PIN_RESET)
                {
                    buttons[i].last_tick = HAL_GetTick();
                    buttons[i].state = BUTTON_DEBOUNCE_PRESS;
                }

                break;
            }
            case BUTTON_DEBOUNCE_PRESS:
            {
                // 如果按鍵恢復 HIGH，重新等待按下
                if (pin_state == GPIO_PIN_SET)
                {
                    buttons[i].state = BUTTON_IDLE;
                }
                // 如果經過 20 ms 且按鍵仍為 LOW
                else if (now - buttons[i].last_tick >= DEBOUNCE_TIME)
                {
                    // 產生有效按鍵事件
                    buttons[i].event = 1;

                    // 進入已按下狀態
                    buttons[i].state = BUTTON_PRESS;
                }

                break;
            }
            case BUTTON_PRESS:
            {
                // 偵測按鍵是否放開
                if (pin_state == GPIO_PIN_SET)
                {
                    // 記錄開始放開的時間
                    buttons[i].last_tick = now;

                    // 進入放開防彈跳狀態
                    buttons[i].state = BUTTON_DEBOUNCE_RELEASE;
                }

                break;
            }
            case BUTTON_DEBOUNCE_RELEASE:
            {
                if (pin_state == GPIO_PIN_RESET)
                {
                    buttons[i].state = BUTTON_PRESS;
                }
                else if (now - buttons[i].last_tick >= DEBOUNCE_TIME)
                {
                    uint32_t primask = __get_PRIMASK();
                    __disable_irq();

                    // 再次確認按鍵是否仍為 HIGH
                    pin_state = HAL_GPIO_ReadPin(
                        button_ports[i], button_pins[i]);

                    if (pin_state == GPIO_PIN_SET)
                    {
                        // 清除殘留的中斷旗標
                        buttons[i].irq_pending = 0;

                        // 回到等待按下的狀態
                        buttons[i].state = BUTTON_IDLE;
                    }
                    else
                    {
                        buttons[i].state = BUTTON_PRESS;
                    }

                    __set_PRIMASK(primask);
                }

                break;
            }

        }
    }
}
// 取得並清除有效按鍵事件
uint8_t Button_GetEvent(Button_ID id)
{
    // 檢查按鍵編號是否合法
    if ((uint32_t)id >= BUTTON_COUNT)
    {
        return 0;
    }

    // 讀取按鍵事件
    uint8_t event = buttons[id].event;

    // 清除按鍵事件
    buttons[id].event = 0;

    return event;
}