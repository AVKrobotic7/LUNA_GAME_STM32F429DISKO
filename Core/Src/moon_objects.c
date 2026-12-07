/*
 * moon_objects.c
 *
 *  Created on: 6 груд. 2026 р.
 *      Author: AVKrobotics
 */

#include <stdlib.h>
#include "cmsis_os.h"
#include "moon_common.h"
#include "vazdehod1.h"
#include "vazdehod2.h"
#include "vazdehod3.h"
#include "vazdehod4.h"
#include "vazdehod5.h"
#include "vazdehod_grand.h"
#include "krater_light.h"
#include "krater_dark.h"
#include "krater.h"

void Moon_DrawSprite8Pair(const uint16_t *data, uint16_t ow, uint16_t oh,
                          int16_t x, int16_t y, uint16_t dw, uint16_t dh, uint8_t skip_black) {
    if (dw == 0 || dh == 0) return;
    for (uint16_t row = 0; row < dh; row++) {
        int16_t cy = y + (int16_t)row;
        if (cy < 0 || cy >= SCREEN_H) continue;
        uint16_t sr = (row * oh) / dh;

        for (uint16_t col = 0; col < dw; col++) {
            int16_t cx = x + (int16_t)col;
            if (cx < 0 || cx >= SCREEN_W) continue;
            uint16_t sc = (col * ow) / dw;

            uint32_t idx = ((uint32_t)sr * ow + sc) * 2U;
            uint16_t color = (data[idx] & 0xFF00U) | (data[idx + 1U] >> 8);

            if (color == 0xFFFF || color == 0xFFDF || color == 0xF7BE || color == 0xF79E ||
                color == 0xF7DF || color == 0xDFFF || color == 0xBEF7) continue;
            if (skip_black && color == 0x0000) continue;

            Draw_SinglePixel_SPI5(cx, cy, color);
        }
    }
}

void Moon_DrawSprite16(const uint16_t *data, uint16_t ow, uint16_t oh,
                       int16_t x, int16_t y, uint16_t dw, uint16_t dh, uint8_t skip_black) {
    if (dw == 0 || dh == 0) return;
    for (uint16_t row = 0; row < dh; row++) {
        int16_t cy = y + (int16_t)row;
        if (cy < 0 || cy >= SCREEN_H) continue;
        uint16_t sr = (row * oh) / dh;

        for (uint16_t col = 0; col < dw; col++) {
            int16_t cx = x + (int16_t)col;
            if (cx < 0 || cx >= SCREEN_W) continue;
            uint16_t sc = (col * ow) / dw;

            uint16_t px = data[(uint32_t)sr * ow + sc];
            if (px == 0xFFFF || px == 0xDFFF || px == 0xBEF7 || px == 0xDFF7 ||
                px == 0xFBDE || px == 0xDEFF || px == 0xBFF7) continue;

            uint16_t color = (uint16_t)((px >> 8) | (px << 8));
            if (color == 0xFFFF || color == 0xDFFF || color == 0xF7BE || color == 0xF7DF) continue;
            if (skip_black && color == 0x0000) continue;

            Draw_SinglePixel_SPI5(cx, cy, color);
        }
    }
}

void Moon_DrawRoverTop(uint8_t idx, int16_t x, int16_t y) {
    const uint16_t *ptr = image_data_vazdehod5;
    uint16_t ow = VAZDEHOD5_W, oh = VAZDEHOD5_H;
    switch (idx) {
        case 0: ptr = image_data_vazdehod1; ow = VAZDEHOD1_W; oh = VAZDEHOD1_H; break;
        case 1: ptr = image_data_vazdehod2; ow = VAZDEHOD2_W; oh = VAZDEHOD2_H; break;
        case 2: ptr = image_data_vazdehod3; ow = VAZDEHOD3_W; oh = VAZDEHOD3_H; break;
        case 3: ptr = image_data_vazdehod4; ow = VAZDEHOD4_W; oh = VAZDEHOD4_H; break;
        default: ptr = image_data_vazdehod5; ow = VAZDEHOD5_W; oh = VAZDEHOD5_H; break;
    }
    Moon_DrawSprite8Pair(ptr, ow, oh, x, y, ROVER_W, ROVER_H, 0);
}

void Moon_EraseRoverArea(int16_t x, int16_t y) {
    int16_t ex = (x - 1 < 0) ? 0 : (x - 1);
    int16_t ey = (y - 1 < MOON_ROAD_Y + 3) ? (MOON_ROAD_Y + 3) : (y - 1);
    int16_t ew = ROVER_W + 4;
    int16_t eh = ROVER_H + 4;
    if (ex + ew > SCREEN_W) ew = SCREEN_W - ex;
    if (ey + eh > MOON_BOT_Y - 3) eh = (MOON_BOT_Y - 3) - ey;
    if (ew > 0 && eh > 0) {
        LCD_FillRect_SPI5((uint16_t)ex, (uint16_t)ey, (uint16_t)ew, (uint16_t)eh, MOON_ROAD_COLOR);
    }
}

/* Аккуратное затирание метеорита без следов на небе, бордюре и дороге (не трогая верхний HUD) */
void Moon_EraseMeteorArea(int16_t x, int16_t y) {
    int16_t x0 = (x - 1 < 0) ? 0 : (x - 1);
    int16_t x1 = (x + 30 > SCREEN_W) ? SCREEN_W : (x + 30);
    int16_t y0 = (y - 1 < 20) ? 20 : (y - 1); /* y >= 20, чтобы не затирать верхнюю строку таймера */
    int16_t y1 = (y + 30 > MOON_BOT_Y - 3) ? (MOON_BOT_Y - 3) : (y + 30);

    if (x1 <= x0 || y1 <= y0) return;
    uint16_t w = (uint16_t)(x1 - x0);

    /* 1. Часть в небе (выше дороги) */
    if (y0 < MOON_ROAD_Y) {
        int16_t sky_end = (y1 < MOON_ROAD_Y) ? y1 : MOON_ROAD_Y;
        LCD_FillRect_SPI5((uint16_t)x0, (uint16_t)y0, w, (uint16_t)(sky_end - y0), MOON_SKY_BG);
    }
    /* 2. Восстановление 3-пиксельного бордюра дороги, если метеорит его пересекал */
    if (y0 < MOON_ROAD_Y + 3 && y1 > MOON_ROAD_Y) {
        int16_t b_start = (y0 < MOON_ROAD_Y) ? MOON_ROAD_Y : y0;
        int16_t b_end   = (y1 > MOON_ROAD_Y + 3) ? (MOON_ROAD_Y + 3) : y1;
        LCD_FillRect_SPI5((uint16_t)x0, (uint16_t)b_start, w, (uint16_t)(b_end - b_start), MOON_LINE_COLOR);
    }
    /* 3. Часть на полотне дороги */
    if (y1 > MOON_ROAD_Y + 3) {
        int16_t r_start = (y0 < MOON_ROAD_Y + 3) ? (MOON_ROAD_Y + 3) : y0;
        LCD_FillRect_SPI5((uint16_t)x0, (uint16_t)r_start, w, (uint16_t)(y1 - r_start), MOON_ROAD_COLOR);
    }
}


/* Контрастный кратер с чёткой светло-серой кромкой, чтобы отлично читался на дороге */
void Moon_DrawCraterVisible(int16_t x, int16_t y) {
    if (x + 30 <= 0 || x >= SCREEN_W) return;
    int16_t bx = (x < 0) ? 0 : x;
    int16_t bw = (x + 30 > SCREEN_W) ? (SCREEN_W - bx) : 30;
    if (bw > 4) {
        LCD_FillRect_SPI5((uint16_t)(bx + 2), (uint16_t)(y + 2), (uint16_t)(bw - 4), 26, 0xAD75);
        LCD_FillRect_SPI5((uint16_t)(bx + 4), (uint16_t)(y + 4), (uint16_t)(bw - 8), 22, 0x18C3);
    }
    Moon_DrawSprite8Pair(image_data_krater, KRATER_W, KRATER_H, x + 2, y + 2, 26, 26, 0);
}

void Moon_EraseCraterArea(int16_t x, int16_t y) {
    int16_t ex = (x < 0) ? 0 : x;
    int16_t ew = (x + 32 > SCREEN_W) ? (SCREEN_W - ex) : 32;
    if (ew > 0) {
        LCD_FillRect_SPI5((uint16_t)ex, (uint16_t)y, (uint16_t)ew, 31, MOON_ROAD_COLOR);
    }
}

void Moon_DrawRoverGrandSlope(int16_t x, int16_t y, uint16_t dw, uint16_t dh) {
    for (uint16_t row = 0; row < dh; row++) {
        uint16_t sr = (row * VAZDEHOD_GRAND_H) / dh;
        for (uint16_t col = 0; col < dw; col++) {
            uint16_t sc = (col * VAZDEHOD_GRAND_W) / dw;
            uint32_t idx = ((uint32_t)sr * VAZDEHOD_GRAND_W + sc) * 2U;
            uint16_t color = (image_data_vazdehod_grand[idx] & 0xFF00U) | (image_data_vazdehod_grand[idx + 1U] >> 8);
            if (color == 0xFFFF || color == 0xFFDF || color == 0xF7BE || color == 0xF79E ||
                color == 0xF7DF || color == 0xDFFF || color == 0xBEF7) continue;

            int16_t rx = x + (int16_t)col - (int16_t)(row / 3);
            int16_t ry = y + (int16_t)row + (int16_t)(col / 3);
            if (rx >= 0 && rx < SCREEN_W && ry >= 0 && ry < SCREEN_H) {
                Draw_SinglePixel_SPI5(rx, ry, color);
            }
        }
    }
}

void Moon_ExplodeRover(int16_t x, int16_t y) {
    static const uint16_t exp_cols[4] = { 0xFFE0, 0xF81F, 0xF800, 0xFFFF };
    Moon_Sound(SFX_CRASH_BOOM);
    for (uint8_t step = 0; step < 7; step++) {
        Moon_EraseRoverArea(x - 2, y - 2);
        for (uint8_t p = 0; p < 55; p++) {
            int16_t px = x - 2 + (rand() % (ROVER_W + 4));
            int16_t py = y - 2 + (rand() % (ROVER_H + 4));
            if (px >= 0 && px < SCREEN_W && py >= MOON_ROAD_Y + 3 && py < MOON_BOT_Y - 3) {
                LCD_FillRect_SPI5((uint16_t)px, (uint16_t)py, 2, 2, exp_cols[rand() % 4]);
            }
        }
        osDelay(55);
    }
    Moon_EraseRoverArea(x - 2, y - 2);
}

/* Однократная отрисовка полотна дороги с верхним и нижним краями цвета разметки */
void Moon_DrawRoadInit(void) {
    LCD_FillRect_SPI5(0, MOON_ROAD_Y, SCREEN_W, MOON_ROAD_H, MOON_ROAD_COLOR);
    /* Верхний и нижний края дороги того же цвета, что и пунктир посередине */
    LCD_FillRect_SPI5(0, MOON_ROAD_Y, SCREEN_W, 3, MOON_LINE_COLOR);
    LCD_FillRect_SPI5(0, MOON_BOT_Y - 3, SCREEN_W, 3, MOON_LINE_COLOR);
}

/* Точечное обновление только полосок пунктира без перерисовки всей дороги (убирает мигание) */
void Moon_UpdateRoadDashes(int16_t dash_off) {
    int16_t y1 = MOON_ROAD_Y + MOON_LANE_H;
    int16_t y2 = MOON_ROAD_Y + MOON_LANE_H * 2;

    for (int16_t x = -28 + dash_off; x < SCREEN_W; x += 28) {
        /* Штрих пунктира (14 пикс.) */
        int16_t dx = (x < 0) ? 0 : x;
        int16_t dw = (x + 14 > SCREEN_W) ? (SCREEN_W - dx) : (x + 14 - dx);
        if (dw > 0) {
            LCD_FillRect_SPI5((uint16_t)dx, (uint16_t)y1, (uint16_t)dw, 2, MOON_LINE_COLOR);
            LCD_FillRect_SPI5((uint16_t)dx, (uint16_t)y2, (uint16_t)dw, 2, MOON_LINE_COLOR);
        }
        /* Пробел за штрихом (14 пикс.) */
        int16_t gx = x + 14;
        int16_t gdx = (gx < 0) ? 0 : gx;
        int16_t gdw = (gx + 14 > SCREEN_W) ? (SCREEN_W - gdx) : (gx + 14 - gdx);
        if (gdw > 0) {
            LCD_FillRect_SPI5((uint16_t)gdx, (uint16_t)y1, (uint16_t)gdw, 2, MOON_ROAD_COLOR);
            LCD_FillRect_SPI5((uint16_t)gdx, (uint16_t)y2, (uint16_t)gdw, 2, MOON_ROAD_COLOR);
        }
    }
}

void Moon_DrawCheckerStartFinish(int16_t start_x, const char *label) {
    const int16_t sq = 10;
    const uint8_t cols = 3;
    const uint8_t rows = (uint8_t)((MOON_ROAD_H - 6) / sq);

    for (uint8_t r = 0; r < rows; r++) {
        int16_t cy = MOON_ROAD_Y + 3 + (int16_t)(r * sq);
        for (uint8_t c = 0; c < cols; c++) {
            int16_t cx = start_x + (int16_t)(c * sq);
            if (cx + sq <= 0 || cx >= SCREEN_W) continue;
            uint16_t cell_col = (((r + c) & 1U) == 0U) ? 0xFFFF : 0x0000;
            LCD_FillRect_SPI5((uint16_t)cx, (uint16_t)cy, sq, sq, cell_col);
        }
    }
    int16_t tx = (start_x > 120) ? (start_x - 76) : (start_x + cols * sq + 6);
    if (tx < 4) tx = 4;
    if (tx > SCREEN_W - 76) tx = SCREEN_W - 76;
    DrawString_BigSPI((uint16_t)tx, MOON_ROAD_Y + 64, label, 0xFFE0, MOON_ROAD_COLOR);
}
