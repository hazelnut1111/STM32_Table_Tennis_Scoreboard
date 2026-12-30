#include "scoreboard.h"

// 單局獲勝所需的最低分數
#define WIN_SCORE 11U

// 獲勝所需的最低分差
#define WIN_MARGIN 2U

// 整場比賽獲勝所需的局數
#define WIN_GAMES 3U

// 儲存目前比賽資料
static Scoreboard_Data scoreboard;
// 初始化整場比賽
void Scoreboard_Init(void)
{
    scoreboard.scoreA = 0;
    scoreboard.scoreB = 0;

    scoreboard.winsA = 0;
    scoreboard.winsB = 0;

    scoreboard.game = 1;

    scoreboard.state = MATCH_READY;
}

// 判斷單局及整場比賽勝負
static void Scoreboard_CheckWinner(void)
{
    // 判斷 A 是否贏得此局
    if (scoreboard.scoreA >= WIN_SCORE &&
        scoreboard.scoreA >= scoreboard.scoreB + WIN_MARGIN)
    {
        scoreboard.winsA++;
        scoreboard.state = GAME_OVER;
    }

    // 判斷 B 是否贏得此局
    else if (scoreboard.scoreB >= WIN_SCORE &&
             scoreboard.scoreB >= scoreboard.scoreA + WIN_MARGIN)
    {
        scoreboard.winsB++;
        scoreboard.state = GAME_OVER;
    }

    // 判斷整場比賽是否結束
    if (scoreboard.winsA >= WIN_GAMES ||
        scoreboard.winsB >= WIN_GAMES)
    {
        scoreboard.state = MATCH_OVER;
    }
}
// Player A 加分
void Scoreboard_AddPointA(void)
{
    // 第一個有效加分事件，開始比賽
    if (scoreboard.state == MATCH_READY)
    {
        scoreboard.state = MATCH_PLAYING;
    }

    // 只有比賽進行中才允許加分
    if (scoreboard.state != MATCH_PLAYING)
    {
        return;
    }

    // 避免比分溢位
    if (scoreboard.scoreA == UINT16_MAX)
    {
        return;
    }

    scoreboard.scoreA++;

    // 判斷勝負
    Scoreboard_CheckWinner();
}
// Player B 加分
void Scoreboard_AddPointB(void)
{
    // 第一個有效加分事件，開始比賽
    if (scoreboard.state == MATCH_READY)
    {
        scoreboard.state = MATCH_PLAYING;
    }

    // 只有比賽進行中才允許加分
    if (scoreboard.state != MATCH_PLAYING)
    {
        return;
    }

    // 避免比分溢位
    if (scoreboard.scoreB == UINT16_MAX)
    {
        return;
    }

    scoreboard.scoreB++;

    // 判斷勝負
    Scoreboard_CheckWinner();
}
// 開始下一局
void Scoreboard_NextGame(void)
{
    // 只有單局結束後才能進入下一局
    if (scoreboard.state != GAME_OVER)
    {
        return;
    }

    // 雙方比分歸零
    scoreboard.scoreA = 0;
    scoreboard.scoreB = 0;

    // 進入下一局
    scoreboard.game++;

    // 等待下一局開始
    scoreboard.state = MATCH_READY;
}
// 取得目前比賽資料
Scoreboard_Data Scoreboard_GetData(void)
{
    return scoreboard;
}
