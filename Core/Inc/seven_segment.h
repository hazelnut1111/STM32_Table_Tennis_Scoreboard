#ifndef SEVEN_SEGMENT_H
#define SEVEN_SEGMENT_H
#include "stdint.h"
// 七段顯示器動態掃描函式
void SevenSegment_Scan(void);
// 更新雙方比分
void SevenSegment_SetScore(uint8_t scoreA, uint8_t scoreB);

#endif