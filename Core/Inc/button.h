#ifndef BUTTON_H
#define BUTTON_H

#include "main.h"

// 按鍵編號
typedef enum
{
    BUTTON_A = 0,
    BUTTON_B,
    BUTTON_C,
    BUTTON_COUNT
} Button_ID;

// 按鍵初始化
void Button_Init(void);

// 接收 EXTI 中斷通知
void Button_EXTI(uint16_t GPIO_Pin);

// 處理按鍵防彈跳
void Button_Process(void);

// 取得有效按鍵事件
uint8_t Button_GetEvent(Button_ID id);

#endif