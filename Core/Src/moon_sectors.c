/*
 * moon_sectors.c
 *
 *  Created on: 6 груд. 2026 р.
 *      Author: AVKrobotics
 */


#include <stdlib.h>
#include "cmsis_os.h"
#include "moon_common.h"
#include "moon_sectors.h"
#include "luna_grand.h"
#include "shatl_luna.h"
#include "hatl_grand.h"
#include "vazdehod_grand.h"
#include "luna_cosmoport.h"
#include "lavra1.h"

static void Moon_RestoreLunaGrandRect(int16_t rx, int16_t ry, uint16_t rw, uint16_t rh) {
    for (uint16_t row = 0; row < rh; row++) {
        int16_t cy = ry + (int16_t)row;
        if (cy < 0 || cy >= SCREEN_H) continue;
        uint16_t sr = ((uint32_t)cy * LUNA_GRAND_H) / SCREEN_H;

        for (uint16_t col = 0; col < rw; col++) {
            int16_t cx = rx + (int16_t)col;
            if (cx < 0 || cx >= SCREEN_W) continue;
            uint16_t sc = ((uint32_t)cx * LUNA_GRAND_W) / SCREEN_W;

            uint32_t idx = ((uint32_t)sr * LUNA_GRAND_W + sc) * 2U;
            uint16_t color = (image_data_luna_grand[idx] & 0xFF00U) | (image_data_luna_grand[idx + 1U] >> 8);
            Draw_SinglePixel_SPI5(cx, cy, color);
        }
    }
}

static void Moon_DrawShatlRotated180(int16_t x, int16_t y, uint16_t dw, uint16_t dh) {
    for (uint16_t row = 0; row < dh; row++) {
        int16_t cy = y + (int16_t)row;
        if (cy < 0 || cy >= SCREEN_H) continue;
        uint16_t sr = ((dh - 1U - row) * SHATL_LUNA_H) / dh;

        for (uint16_t col = 0; col < dw; col++) {
            int16_t cx = x + (int16_t)col;
            if (cx < 0 || cx >= SCREEN_W) continue;
            uint16_t sc = ((dw - 1U - col) * SHATL_LUNA_W) / dw;

            uint32_t idx = ((uint32_t)sr * SHATL_LUNA_W + sc) * 2U;
            uint16_t color = (image_data_shatl_luna[idx] & 0xFF00U) | (image_data_shatl_luna[idx + 1U] >> 8);
            if (color == 0xFFFF || color == 0xFFDF || color == 0xF7BE || color == 0xF79E ||
                color == 0xF7DF || color == 0xDFFF || color == 0xBEF7) continue;

            Draw_SinglePixel_SPI5(cx, cy, color);
        }
    }
}

/* Сектор 1: LUNA_GRAND на весь экран (320x240), быстрая посадка SHATL_LUNA (180°) + 500 пикселей пыли */
void Moon_RunSector1_Landing(void) {
    Moon_RestoreLunaGrandRect(0, 0, SCREEN_W, SCREEN_H);

    const uint16_t sw = 72;
    const uint16_t sh = 56;
    int16_t sx = (SCREEN_W - (int16_t)sw) / 2;
    int16_t target_y = (SCREEN_H - (int16_t)sh) / 2;
    int16_t prev_y = -60;

    for (int16_t sy = -48; sy <= target_y; sy += 6) {
        if (prev_y > -60) {
            int16_t strip_h = sy - prev_y;
            if (strip_h > 0) {
                Moon_RestoreLunaGrandRect(sx, prev_y, sw, (uint16_t)strip_h);
            }
        }
        Moon_DrawShatlRotated180(sx, sy, sw, sh);

        if (sy < target_y) {
            uint16_t fl = ((sy / 6) % 2 == 0) ? 8 : 12;
            Moon_RestoreLunaGrandRect(sx + 28, sy + (int16_t)sh, 16, 14);
            LCD_FillRect_SPI5(sx + 30, sy + (int16_t)sh, 12, fl, 0xFD20);
            LCD_FillRect_SPI5(sx + 33, sy + (int16_t)sh, 6, fl - 3, 0xFFE0);
        }
        prev_y = sy;
        osDelay(45);
    }

    if (prev_y < target_y) {
        Moon_RestoreLunaGrandRect(sx, prev_y, sw, (uint16_t)(target_y - prev_y));
    }
    Moon_RestoreLunaGrandRect(sx + 26, target_y + (int16_t)sh, 20, 16);
    Moon_DrawShatlRotated180(sx, target_y, sw, sh);

    /* 500 серых и тёмно-серых пикселей пыли вверх при касании грунта */
    static const uint16_t dust_cols[3] = { 0x7BEF, 0x4208, 0xAD75 };
    for (uint8_t wave = 0; wave < 5; wave++) {
        Moon_RestoreLunaGrandRect(sx - 36, target_y - 38, 36, sh + 42);
        Moon_RestoreLunaGrandRect(sx + (int16_t)sw, target_y - 38, 36, sh + 42);
        Moon_RestoreLunaGrandRect(sx, target_y - 38, sw, 38);

        for (uint16_t p = 0; p < 500; p++) {
            int16_t dx = sx - 32 + (int16_t)(rand() % (sw + 64));
            int16_t lift = (int16_t)(rand() % (32 + wave * 6));
            int16_t dy = target_y + (int16_t)sh - 4 - lift;

            if (dx >= sx + 4 && dx <= sx + (int16_t)sw - 4 && dy >= target_y + 2) continue;

            if (dx >= 0 && dx < SCREEN_W && dy >= 0 && dy < SCREEN_H) {
                Draw_SinglePixel_SPI5(dx, dy, dust_cols[rand() % 3]);
            }
        }
        osDelay(80);
    }

    Moon_RestoreLunaGrandRect(sx - 36, target_y - 38, sw + 72, sh + 42);
    Moon_DrawShatlRotated180(sx, target_y, sw, sh);
    osDelay(450);
}

/* Сектор 2: Шаттл hatl_grand.h слева, подиум 20 пикс. высотой (рисуется 1 раз), съезд лунохода от начала в конец подиума */
void Moon_RunSector2_Disembark(void) {
    LCD_FillRect_SPI5(0, 0, SCREEN_W, SCREEN_H, MOON_SKY_BG);
    LCD_FillRect_SPI5(0, 178, SCREEN_W, SCREEN_H - 178, MOON_GROUND_BG);

    int16_t sh_x = 10;
    int16_t sh_y = 51;
    Moon_DrawSprite16(image_data_hatl_grand, HATL_GRAND_W, HATL_GRAND_H, sh_x, sh_y, 150, 127, 0);

    /* Подиум высотой 20 пикселей (X = 148..208, Y_верх = 158..178) — рисуем 1 раз и больше не трогаем */
    for (int16_t dx = 0; dx < 60; dx++) {
        int16_t py = 158 + (dx / 3);
        LCD_FillRect_SPI5(148 + dx, py, 4, 178 - py, 0xAD75);
    }

    const uint16_t rw = 46;
    const uint16_t rh = 28;
    int16_t prev_rx = -1;
    int16_t prev_ry = -1;

    for (int16_t dx = 0; dx <= 60; dx += 3) {
        int16_t rx = 144 + dx;
        int16_t ry = 130 + (dx / 3);

        if (prev_rx >= 0) {
            for (int16_t cx = prev_rx - 10; cx < prev_rx + (int16_t)rw + 4; cx++) {
                if (cx < 148) continue;
                int16_t ramp_top = (cx < 208) ? (158 + (cx - 148) / 3) : 178;
                int16_t clear_h = ramp_top - (prev_ry - 2);
                if (clear_h > 0) {
                    LCD_FillRect_SPI5(cx, prev_ry - 2, 1, (uint16_t)clear_h, MOON_SKY_BG);
                }
            }
        }

        Moon_DrawRoverGrandSlope(rx, ry, rw, rh);
        prev_rx = rx;
        prev_ry = ry;
        osDelay(70);
    }

    for (int16_t rx = 204; rx <= 264; rx += 5) {
        LCD_FillRect_SPI5(rx - 14, 146, 56, 32, MOON_SKY_BG);
        Moon_DrawSprite8Pair(image_data_vazdehod_grand, VAZDEHOD_GRAND_W, VAZDEHOD_GRAND_H, rx, 146, rw, 32, 0);
        osDelay(65);
    }
    osDelay(300);
}

/* Сектор 7: Вездеход заезжает в космопорт luna_cosmoport.h */
void Moon_RunSector7_Cosmoport(void) {
    LCD_FillRect_SPI5(0, 0, SCREEN_W, SCREEN_H, 0x0000);
    Moon_Sound(SFX_WIN_FANFARE);

    int16_t port_x = 8;
    int16_t port_y = (SCREEN_H - 112) / 2;
    Moon_DrawSprite16(image_data_luna_cosmoport, LUNA_COSMOPORT_W, LUNA_COSMOPORT_H, port_x, port_y, 200, 112, 1);

    int16_t rv_y = port_y + 56;
    for (int16_t rx = SCREEN_W - 56; rx >= 135; rx -= 5) {
        LCD_FillRect_SPI5(130, rv_y - 2, SCREEN_W - 130, 38, 0x0000);
        Moon_DrawSprite16(image_data_luna_cosmoport, LUNA_COSMOPORT_W, LUNA_COSMOPORT_H, port_x, port_y, 200, 112, 1);
        Moon_DrawSprite8Pair(image_data_vazdehod_grand, VAZDEHOD_GRAND_W, VAZDEHOD_GRAND_H, rx, rv_y, 50, 36, 0);
        osDelay(80);
    }
    LCD_FillRect_SPI5(130, rv_y - 2, SCREEN_W - 130, 38, 0x0000);
    Moon_DrawSprite16(image_data_luna_cosmoport, LUNA_COSMOPORT_W, LUNA_COSMOPORT_H, port_x, port_y, 200, 112, 1);
    osDelay(1400);
}

/* Финальная заставка с панорамой Киево-Печерской Лавры 240x80 и перезагрузкой */
void Moon_ShowFinalCreditsScreen(void) {
    LCD_FillRect_SPI5(0, 0, SCREEN_W, SCREEN_H, 0x0008);
    LCD_FillRect_SPI5(0, 0, SCREEN_W, 4, 0x041F);
    LCD_FillRect_SPI5(0, 4, SCREEN_W, 4, 0xFFE0);

    DrawString_BigSPI(44,  16, "MOON ROVER EXPEDITION", 0xFFE0, 0x0008);
    LCD_FillRect_SPI5(28, 42, SCREEN_W - 56, 2, 0x041F);

    DrawString_BigSPI(94,  52,  "AVKROBOTICS",  0x07E0, 0x0008);
    DrawString_BigSPI(88,  78,  "UKRAINE 2026", 0xFFE0, 0x0008);
    DrawString_BigSPI(136, 104, "KYIV",         0xFFFF, 0x0008);

    int16_t dst_x = (SCREEN_W - 240) / 2;
    int16_t dst_y = 138;
    LCD_FillRect_SPI5(dst_x - 3, dst_y - 3, 246, 2, 0x041F);
    LCD_FillRect_SPI5(dst_x - 3, dst_y + 81, 246, 2, 0xFFE0);
    Moon_DrawSprite8Pair(image_data_lavra1, LAVRA1_W, LAVRA1_H, dst_x, dst_y, 240, 80, 0);

    osDelay(5000);
    NVIC_SystemReset();
}
