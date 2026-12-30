#ifndef SCOREBOARD_H
#define SCOREBOARD_H
//不需要GPIO/Timer/I2C  需要uint8_t uint16_t
#include <stdint.h>

// 比賽狀態
typedef enum
{
    MATCH_READY = 0,
    MATCH_PLAYING,
    GAME_OVER,
    MATCH_OVER
} Match_State;

// 比賽資料
typedef struct
{
    uint16_t scoreA;
    uint16_t scoreB;

    uint8_t winsA;
    uint8_t winsB;

    uint8_t game;

    Match_State state;
} Scoreboard_Data;
// 比賽初始化
void Scoreboard_Init(void);

// 玩家加分
void Scoreboard_AddPointA(void);
void Scoreboard_AddPointB(void);

// 開始下一局
void Scoreboard_NextGame(void);

// 取得目前比賽資料
Scoreboard_Data Scoreboard_GetData(void);


#endif