/*
 * moon_common.h
 *
 *  Created on: 6 груд. 2026 р.
 *      Author: AVKrobotics
 */

#ifndef INC_MOON_COMMON_H_
#define INC_MOON_COMMON_H_

#include <stdint.h>
#include "main.h"
#include "moon_menu.h"

#define SCREEN_W          320
#define SCREEN_H          240

/* Цвета лунной поверхности и трассы */
#define MOON_SKY_BG       (g_moon_cfg.sky_color)
#define MOON_GROUND_BG    0x4208
#define MOON_ROAD_COLOR   0x39E7  /* Средне-тёмно-серый грунт трассы (светлее прежнего) */
#define MOON_LINE_COLOR   0x9CF3  /* Светло-серый цвет краёв дороги и пунктира */
#define MOON_ROAD_Y       66
#define MOON_ROAD_H       148
#define MOON_LANE_H       (MOON_ROAD_H / 3)
#define MOON_BOT_Y        (MOON_ROAD_Y + MOON_ROAD_H)

#define ROVER_W           34
#define ROVER_H           26

/* Временное отключение звука до отладки DMA I2S2 */
#define Moon_Sound(sfx)   ((void)0)

extern void Draw_SinglePixel_SPI5(uint16_t x, uint16_t y, uint16_t color);
extern void LCD_FillRect_SPI5(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
extern void DrawString_Small8x12(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color);
extern void DrawString_BigSPI(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color);

void Moon_DrawSprite8Pair(const uint16_t *data, uint16_t ow, uint16_t oh,
                          int16_t x, int16_t y, uint16_t dw, uint16_t dh, uint8_t skip_black);
void Moon_DrawSprite16(const uint16_t *data, uint16_t ow, uint16_t oh,
                       int16_t x, int16_t y, uint16_t dw, uint16_t dh, uint8_t skip_black);
void Moon_DrawRoverTop(uint8_t idx, int16_t x, int16_t y);
void Moon_EraseRoverArea(int16_t x, int16_t y);
void Moon_DrawCraterVisible(int16_t x, int16_t y);
void Moon_EraseCraterArea(int16_t x, int16_t y);
void Moon_DrawRoverGrandSlope(int16_t x, int16_t y, uint16_t dw, uint16_t dh);
void Moon_ExplodeRover(int16_t x, int16_t y);
void Moon_DrawRoadInit(void);
void Moon_UpdateRoadDashes(int16_t dash_off);
void Moon_DrawCheckerStartFinish(int16_t start_x, const char *label);
void Moon_EraseMeteorArea(int16_t x, int16_t y);


#endif /* INC_MOON_COMMON_H_ */
