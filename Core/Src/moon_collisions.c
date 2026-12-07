/*
 * moon_collisions.c
 *
 *  Created on: 6 груд. 2026 р.
 *      Author: AVKrobotics
 */


#include <stdlib.h>
#include "cmsis_os.h"
#include "moon_common.h"
#include "moon_collisions.h"
#include "astro_repair.h"
#include "dragon.h"
#include "asteroid_luna.h"
#include "lava.h"

/* Коллизия 1: Попадание в кратер 30 пикс. -> куча металлолома */
void Moon_TriggerCollision1_CraterScrap(int16_t rx, int16_t ry) {
    Moon_Sound(SFX_WHEEL_POP);
    static const uint16_t scrap_cols[4] = { 0x7BEF, 0x4208, 0xAD75, 0xFD20 };
    for (uint8_t f = 0; f < 6; f++) {
        LCD_FillRect_SPI5(rx, ry, ROVER_W, ROVER_H, MOON_ROAD_COLOR);
        for (uint8_t p = 0; p < 28; p++) {
            int16_t sx = rx + 2 + (rand() % (ROVER_W - 6));
            int16_t sy = ry + 6 + (rand() % (ROVER_H - 8));
            LCD_FillRect_SPI5(sx, sy, 4, 2, scrap_cols[rand() % 4]);
        }
        osDelay(90);
    }
    osDelay(450);
}

/* Коллизия 4: Чужой dragon.h (30x50) выползает, поливает кислотой по дуге 45°, астронавт 30x24 чинит вездеход */
void Moon_TriggerCollision4_DragonAcid(uint8_t player_rover_idx, int16_t rx, int16_t ry) {
    Moon_Sound(SFX_TREE_FALL);

    const uint16_t dr_w = 30;
    const uint16_t dr_h = 50;

    int16_t dx = rx - 24;
    if (dx < 4) dx = 4;
    int16_t dy = MOON_ROAD_Y - (int16_t)dr_h;

    for (uint8_t step = 0; step < 5; step++) {
        LCD_FillRect_SPI5(dx, MOON_ROAD_Y - 52, dr_w + 4, 52, MOON_SKY_BG);
        dy += 9;
        Moon_DrawSprite16(image_data_dragon, DRAGON_W, DRAGON_H, dx, dy, dr_w, dr_h, 0);
        osDelay(80);
    }

    int16_t mouth_x = dx + (int16_t)dr_w - 4;
    int16_t mouth_y = dy + (int16_t)dr_h - 6;
    for (uint8_t s = 0; s < 10; s++) {
    	Moon_DrawRoadInit();
    	Moon_UpdateRoadDashes(0);

        Moon_DrawRoverTop(player_rover_idx, rx, ry);
        Moon_DrawSprite16(image_data_dragon, DRAGON_W, DRAGON_H, dx, dy, dr_w, dr_h, 0);

        for (uint8_t p = 0; p < 50; p++) {
            int16_t dist = (int16_t)(rand() % 38);
            int16_t arc  = (int16_t)((rand() % 9) - 4);
            int16_t ax   = mouth_x + dist + arc;
            int16_t ay   = mouth_y + dist - (arc / 2);
            uint16_t acol = ((p & 1U) == 0U) ? 0xF800 : 0xFFE0;
            if (ax >= 0 && ax < SCREEN_W && ay >= MOON_ROAD_Y && ay < MOON_BOT_Y) {
                LCD_FillRect_SPI5(ax, ay, 2, 2, acol);
            }
        }
        osDelay(85);
    }

    Moon_Sound(SFX_ENGINE_HISS);
    int16_t astro_x = rx + ROVER_W + 2;
    int16_t astro_y = ry + 1;
    if (astro_x + 30 >= SCREEN_W) astro_x = rx - 32;

    for (uint8_t rep = 0; rep < 12; rep++) {
    	Moon_DrawRoadInit();
    	Moon_UpdateRoadDashes(0);

        Moon_DrawRoverTop(player_rover_idx, rx, ry);
        Moon_DrawSprite16(image_data_dragon, DRAGON_W, DRAGON_H, dx, dy, dr_w, dr_h, 0);
        Moon_DrawSprite8Pair(image_data_astro_repair, ASTRO_REPAIR_W, ASTRO_REPAIR_H, astro_x, astro_y, 30, 24, 0);

        for (uint8_t sm = 0; sm < 50; sm++) {
            int16_t sx = rx - 6 + (rand() % (ROVER_W + 12));
            int16_t sy = ry - 6 + (rand() % (ROVER_H + 12));
            uint16_t scol = ((sm & 1U) == 0U) ? 0xAD75 : 0x7BEF;
            if (sx >= 0 && sx < SCREEN_W && sy >= MOON_ROAD_Y && sy < MOON_BOT_Y) {
                Draw_SinglePixel_SPI5(sx, sy, scol);
            }
        }
        LCD_FillRect_SPI5(rx + ROVER_W - 2, ry + 10, 3, 3, (rep % 2 == 0) ? 0xFFE0 : 0x07FF);
        osDelay(90);
    }

    for (uint8_t back = 0; back < 5; back++) {
        LCD_FillRect_SPI5(dx, MOON_ROAD_Y - 52, dr_w + 4, 52, MOON_SKY_BG);
        dy -= 9;
        if (dy > MOON_ROAD_Y - (int16_t)dr_h) {
            Moon_DrawSprite16(image_data_dragon, DRAGON_W, DRAGON_H, dx, dy, dr_w, dr_h, 0);
        }
        osDelay(70);
    }
    LCD_FillRect_SPI5(dx, MOON_ROAD_Y - 52, dr_w + 4, 52, MOON_SKY_BG);
}

/* Коллизия 5: Астероид 80 пикс. врезается и разливает лаву 80 пикс. на верхнюю и среднюю полосы */
void Moon_TriggerCollision5_AsteroidLava(int16_t player_x, int16_t player_y,
                                         int16_t *rv_x, int16_t *rv_y, uint8_t *rv_alive) {
    int16_t hit_x = 120;
    for (uint8_t step = 0; step < 8; step++) {
        LCD_FillRect_SPI5(hit_x - 10, 0, 96, MOON_ROAD_Y, MOON_SKY_BG);
        int16_t ay = -30 + (int16_t)(step * 6);
        Moon_DrawSprite8Pair(image_data_asteroid_luna, ASTEROID_LUNA_W, ASTEROID_LUNA_H, hit_x, ay, 80, 66, 0);
        osDelay(75);
    }

    Moon_Sound(SFX_CRASH_BOOM);
    int16_t lava_y = MOON_ROAD_Y + 4;
    Moon_DrawSprite8Pair(image_data_lava, LAVA_W, LAVA_H, hit_x, lava_y, 80, 80, 0);

    for (uint8_t i = 0; i < 4; i++) {
        if (rv_alive[i] && rv_y[i] < MOON_ROAD_Y + MOON_LANE_H * 2 - 6) {
            Moon_ExplodeRover(rv_x[i], rv_y[i]);
            rv_alive[i] = 0;
        }
    }
    if (player_y < MOON_ROAD_Y + MOON_LANE_H * 2 - 6) {
        Moon_ExplodeRover(player_x, player_y);
    }
    osDelay(650);
    LCD_FillRect_SPI5(hit_x - 10, 0, 96, MOON_ROAD_Y, MOON_SKY_BG);
}

/* Коллизия 2: Попадание метеорита в луноход игрока -> взрыв, дым и ремонт маленьким астронавтом 30x24 */
void Moon_TriggerCollision2_MeteorRepair(uint8_t player_rover_idx, int16_t rx, int16_t ry) {
    Moon_ExplodeRover(rx, ry);
    Moon_Sound(SFX_ENGINE_HISS);

    int16_t astro_x = rx + ROVER_W + 2;
    int16_t astro_y = ry + 1;
    if (astro_x + 30 >= SCREEN_W) astro_x = rx - 32;

    for (uint8_t rep = 0; rep < 12; rep++) {
        Moon_EraseRoverArea(rx - 4, ry - 4);
        Moon_DrawRoverTop(player_rover_idx, rx, ry);
        Moon_DrawSprite8Pair(image_data_astro_repair, ASTRO_REPAIR_W, ASTRO_REPAIR_H, astro_x, astro_y, 30, 24, 0);

        /* Дым и искры сварки вокруг повреждённого лунохода */
        for (uint8_t sm = 0; sm < 35; sm++) {
            int16_t sx = rx - 4 + (rand() % (ROVER_W + 8));
            int16_t sy = ry - 4 + (rand() % (ROVER_H + 8));
            uint16_t scol = ((sm & 1U) == 0U) ? 0xAD75 : 0x7BEF;
            if (sx >= 0 && sx < SCREEN_W && sy >= MOON_ROAD_Y + 3 && sy < MOON_BOT_Y - 3) {
                Draw_SinglePixel_SPI5((uint16_t)sx, (uint16_t)sy, scol);
            }
        }
        LCD_FillRect_SPI5((uint16_t)(rx + ROVER_W - 2), (uint16_t)(ry + 10), 3, 3, (rep % 2 == 0) ? 0xFFE0 : 0x07FF);
        osDelay(85);
    }

    /* Убираем астронавта и дым после ремонта */
    LCD_FillRect_SPI5((uint16_t)astro_x, (uint16_t)astro_y, 30, 24, MOON_ROAD_COLOR);
    Moon_EraseRoverArea(rx - 4, ry - 4);
    Moon_DrawRoverTop(player_rover_idx, rx, ry);
}
