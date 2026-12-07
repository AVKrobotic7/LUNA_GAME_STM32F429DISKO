/*
 * moon_race.c
 *
 *  Created on: 30 лист. 2026 р.
 *      Author: AVKrobotics
 */

#include <stdio.h>
#include <stdlib.h>
#include "cmsis_os.h"
#include "moon_common.h"
#include "moon_collisions.h"
#include "moon_sectors.h"
#include "moon_race.h"
#include "krater.h"
#include "meteor.h"
#include "turret.h"

static void Moon_RunSurfaceRace(uint8_t player_rover_idx) {
    LCD_FillRect_SPI5(0, 0, SCREEN_W, SCREEN_H, MOON_SKY_BG);
    Moon_DrawRoadInit();

    char hud[48];
    snprintf(hud, sizeof(hud), "LUNOKHOD-%u | PA1:DOWN PA2:UP", (unsigned)(player_rover_idx + 1));
    DrawString_Small8x12(8, SCREEN_H - 18, hud, 0xFFE0, MOON_SKY_BG);

    int16_t px = SCREEN_W - 74;
    int16_t py = MOON_ROAD_Y + MOON_LANE_H + 10;
    int16_t prev_px = px, prev_py = py;

    uint8_t rival_models[4];
    uint8_t rm = 0;
    for (uint8_t m = 0; m < 5; m++) {
        if (m != player_rover_idx && rm < 4) rival_models[rm++] = m;
    }

    int16_t rx[4]      = { SCREEN_W - 76, SCREEN_W - 76, SCREEN_W - 114, SCREEN_W - 114 };
    int16_t ry[4]      = { MOON_ROAD_Y + 10, MOON_ROAD_Y + MOON_LANE_H * 2 + 10, MOON_ROAD_Y + 12, MOON_ROAD_Y + MOON_LANE_H * 2 + 12 };
    int16_t prev_rx[4] = { rx[0], rx[1], rx[2], rx[3] };
    int16_t prev_ry[4] = { ry[0], ry[1], ry[2], ry[3] };
    uint8_t r_alive[4] = { 1, 1, 1, 1 };

    int16_t cr_x[3] = { -40, -40, -40 };
    int16_t cr_y[3] = { 0, 0, 0 };

    uint8_t met_count = 0;
    uint8_t max_meteors = (uint8_t)(g_moon_cfg.meteor_count * 3U);
    if (max_meteors < 12) max_meteors = 12;
    int16_t met_x = -40, met_y = -40, met_target_x = 0, met_target_y = 0;

    int16_t tur_x[3]  = { 54, 150, 246 };
    int16_t shot_x[3] = { -20, -20, -20 };
    int16_t shot_y[3] = { -20, -20, -20 };

    uint8_t dragon_done = 0, lava_done = 0;
    int16_t prev_start_x = -100, prev_fin_x = -100;

    uint16_t total_sec   = (g_moon_cfg.race_time >= 20) ? g_moon_cfg.race_time : 92;
    uint16_t total_ticks = total_sec * 10U;
    int16_t dash_off     = 0;

    for (uint16_t t = 0; t < total_ticks; t++) {
        uint16_t sec = t / 10U;
        uint8_t sec_num = (sec < (total_sec * 32U) / 100U) ? 3 :
                         ((sec < (total_sec * 58U) / 100U) ? 4 :
                         ((sec < (total_sec * 78U) / 100U) ? 5 : 6));

        if (t % 10U == 0U) {
            snprintf(hud, sizeof(hud), "MOON SEC %u | TIME: %02u/%02us ", sec_num, (unsigned)sec, (unsigned)total_sec);
            DrawString_Small8x12(8, 6, hud, 0x07FF, MOON_SKY_BG);
            Moon_Sound(SFX_ENGINE_RACE);
        }

        Moon_EraseRoverArea(prev_px, prev_py);
        for (uint8_t i = 0; i < 4; i++) {
            if (r_alive[i]) Moon_EraseRoverArea(prev_rx[i], prev_ry[i]);
        }
        for (uint8_t c = 0; c < 3; c++) {
            if (cr_x[c] >= -30) Moon_EraseCraterArea(cr_x[c], cr_y[c]);
        }
        if (prev_start_x >= -40) {
            LCD_FillRect_SPI5(0, MOON_ROAD_Y + 3, SCREEN_W, MOON_ROAD_H - 6, MOON_ROAD_COLOR);
            prev_start_x = -100;
        }
        if (prev_fin_x >= -40) {
            LCD_FillRect_SPI5(0, MOON_ROAD_Y + 3, SCREEN_W, MOON_ROAD_H - 6, MOON_ROAD_COLOR);
            prev_fin_x = -100;
        }

        int16_t p_spd = (g_moon_cfg.rover_speed > 2) ? (int16_t)(g_moon_cfg.rover_speed - 1) : 3;
        dash_off = (dash_off + p_spd) % 28;
        Moon_UpdateRoadDashes(dash_off);

        if (t < 25U) {
            int16_t sx = (SCREEN_W - 112) + (int16_t)(t * 5);
            Moon_DrawCheckerStartFinish(sx, "START");
            prev_start_x = sx;
        } else if (t >= total_ticks - 35U) {
            int16_t fin_t = (int16_t)(t - (total_ticks - 35U));
            int16_t fx = -20 + fin_t * 6;
            if (fx > SCREEN_W - 95) fx = SCREEN_W - 95;
            Moon_DrawCheckerStartFinish(fx, "FINISH");
            prev_fin_x = fx;
        }

        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2) == GPIO_PIN_RESET && py > MOON_ROAD_Y + 5) py -= p_spd;
        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1) == GPIO_PIN_RESET && py < MOON_BOT_Y - ROVER_H - 5) py += p_spd;

        int16_t r_spd = (int16_t)(g_moon_cfg.rival_speed + 2);
        for (uint8_t i = 0; i < 4; i++) {
            if (!r_alive[i]) {
                if ((t % 60U) == (uint16_t)(i * 14U)) {
                    r_alive[i] = 1;
                    rx[i] = SCREEN_W - 36;
                    ry[i] = MOON_ROAD_Y + (int16_t)((i % 3) * MOON_LANE_H + 10);
                    prev_rx[i] = rx[i];
                    prev_ry[i] = ry[i];
                }
                continue;
            }
            rx[i] -= (int16_t)(2 + (i & 1U));
            if (rx[i] < -ROVER_W) {
                Moon_EraseRoverArea(rx[i], ry[i]);
                rx[i] = SCREEN_W + (int16_t)(10 + (rand() % 40));
                ry[i] = MOON_ROAD_Y + (int16_t)((rand() % 3) * MOON_LANE_H + 10);
                prev_rx[i] = rx[i];
                prev_ry[i] = ry[i];
            }
            if ((rand() % 14) == 0) {
                ry[i] += (int16_t)((rand() % 2 == 0) ? r_spd : -r_spd);
                if (ry[i] < MOON_ROAD_Y + 5) ry[i] = MOON_ROAD_Y + 5;
                if (ry[i] > MOON_BOT_Y - ROVER_H - 5) ry[i] = MOON_BOT_Y - ROVER_H - 5;
            }
        }

        for (uint8_t i = 0; i < 4; i++) {
            if (!r_alive[i]) continue;
            if (abs(px - rx[i]) < ROVER_W - 6 && abs(py - ry[i]) < ROVER_H - 6) {
                Moon_EraseRoverArea(prev_rx[i], prev_ry[i]);
                Moon_EraseRoverArea(rx[i], ry[i]);
                Moon_ExplodeRover(rx[i], ry[i]);
                Moon_EraseRoverArea(rx[i], ry[i]);
                r_alive[i] = 0;
            }
        }

        if (sec_num == 3 || sec_num == 4) {
            if ((t % 22U) == 5U) {
                for (uint8_t c = 0; c < 3; c++) {
                    if (cr_x[c] < -30) {
                        cr_x[c] = 2;
                        cr_y[c] = MOON_ROAD_Y + (int16_t)((rand() % 3) * MOON_LANE_H + 8);
                        break;
                    }
                }
            }
            for (uint8_t c = 0; c < 3; c++) {
                if (cr_x[c] < -30) continue;
                cr_x[c] += (int16_t)(p_spd + 2);
                Moon_DrawCraterVisible(cr_x[c], cr_y[c]);

                for (uint8_t i = 0; i < 4; i++) {
                    if (!r_alive[i]) continue;
                    if (abs(rx[i] - cr_x[c]) < 26 && abs(ry[i] - cr_y[c]) < 22) {
                        Moon_EraseRoverArea(prev_rx[i], prev_ry[i]);
                        Moon_EraseRoverArea(rx[i], ry[i]);
                        Moon_ExplodeRover(rx[i], ry[i]);
                        Moon_EraseRoverArea(rx[i], ry[i]);
                        Moon_EraseCraterArea(cr_x[c], cr_y[c]);
                        r_alive[i] = 0;
                        cr_x[c] = -40;
                        break;
                    }
                }

                if (cr_x[c] >= -30 && abs(px - cr_x[c]) < 24 && abs(py - cr_y[c]) < 22) {
                    Moon_TriggerCollision1_CraterScrap(px, py);
                    Moon_EraseCraterArea(cr_x[c], cr_y[c]);
                    cr_x[c] = -40;
                }
                if (cr_x[c] > SCREEN_W) cr_x[c] = -40;
            }
        }

        if (sec_num == 3 && met_count < max_meteors) {
            if (met_x < -30 && (t % 18U) == 6U) {
                met_target_x = 40 + (rand() % (SCREEN_W - 60));
                met_target_y = MOON_ROAD_Y + 8 + (rand() % (MOON_ROAD_H - 36));
                int16_t fall_dist = met_target_y - 22;
                met_x = met_target_x - fall_dist;
                met_y = 22;
                met_count++;
            }
            if (met_x >= -28) {
                Moon_EraseMeteorArea(met_x, met_y);
                met_x += 9;
                met_y += 9;
                Moon_DrawSprite8Pair(image_data_meteor, METEOR_W, METEOR_H, met_x, met_y, 28, 28, 0);

                if (met_y >= met_target_y) {
                    Moon_EraseMeteorArea(met_x, met_y);

                    for (uint8_t i = 0; i < 4; i++) {
                        if (!r_alive[i]) continue;
                        if (abs(rx[i] - met_x) < 30 && abs(ry[i] - met_y) < 28) {
                            Moon_EraseRoverArea(prev_rx[i], prev_ry[i]);
                            Moon_EraseRoverArea(rx[i], ry[i]);
                            Moon_ExplodeRover(rx[i], ry[i]);
                            Moon_EraseRoverArea(rx[i], ry[i]);
                            r_alive[i] = 0;
                        }
                    }

                    if (abs(px - met_x) < 30 && abs(py - met_y) < 28) {
                        Moon_TriggerCollision2_MeteorRepair(player_rover_idx, px, py);
                    }
                    met_x = -40;
                }
            }
        }

        /* Коллизия 4 (Сектор 4): Дракон dragon.h с огненным пламенем ближе к центру дороги */
        if (sec_num == 4 && !dragon_done) {
            dragon_done = 1;
            if (met_x >= -28) {
                Moon_EraseMeteorArea(met_x, met_y);
                met_x = -40;
            }
            Moon_TriggerCollision4_DragonAcid(player_rover_idx, px, py);
            Moon_DrawRoadInit();
        }

        /* Коллизия 5 (Сектор 5): Астероид падает на грунт и разливает лаву на половину дороги */
        if (sec_num == 5 && !lava_done) {
            lava_done = 1;
            Moon_TriggerCollision5_AsteroidLava(px, py, rx, ry, r_alive);
            Moon_DrawRoadInit();
        }

        /* Коллизия 6 (Сектор 6): 3 башни turret.h */
        if (sec_num == 6) {
            uint16_t ti = (g_moon_cfg.turret_interval >= 5) ? g_moon_cfg.turret_interval : 10;
            for (uint8_t b = 0; b < 3; b++) {
                Moon_DrawSprite8Pair(image_data_turret, TURRET_W, TURRET_H, tur_x[b], MOON_ROAD_Y - 38, 36, 36, 0);
                if ((t % ti) == (uint16_t)(b * 2U) && shot_y[b] < 0) {
                    shot_x[b] = tur_x[b] + 32;
                    shot_y[b] = MOON_ROAD_Y + 3;
                    Moon_Sound(SFX_SPACE_LASER);
                }
                if (shot_y[b] >= 0) {
                    if (shot_y[b] >= MOON_ROAD_Y + 3) {
                        LCD_FillRect_SPI5((uint16_t)shot_x[b], (uint16_t)shot_y[b], 4, 4, MOON_ROAD_COLOR);
                    }
                    shot_x[b] += 6;
                    shot_y[b] += 6;
                    if (shot_y[b] < MOON_BOT_Y - 7 && shot_x[b] < SCREEN_W - 4) {
                        LCD_FillRect_SPI5((uint16_t)shot_x[b], (uint16_t)shot_y[b], 4, 4, 0xF800);
                        if (abs(px - shot_x[b]) < 20 && abs(py - shot_y[b]) < 18) {
                            Moon_ExplodeRover(px, py);
                            LCD_FillRect_SPI5((uint16_t)shot_x[b], (uint16_t)shot_y[b], 4, 4, MOON_ROAD_COLOR);
                            shot_y[b] = -20;
                        }
                    } else {
                        shot_y[b] = -20;
                    }
                }
            }
        }

        for (uint8_t i = 0; i < 4; i++) {
            if (r_alive[i]) {
                Moon_DrawRoverTop(rival_models[i], rx[i], ry[i]);
                prev_rx[i] = rx[i];
                prev_ry[i] = ry[i];
            }
        }
        Moon_DrawRoverTop(player_rover_idx, px, py);
        prev_px = px;
        prev_py = py;

        osDelay(95);
    }
}

void MoonRace_Run(uint8_t player_rover_idx) {
    if (player_rover_idx > 4) player_rover_idx = 4;
    Moon_RunSector1_Landing();
    Moon_RunSector2_Disembark();
    Moon_RunSurfaceRace(player_rover_idx);
    Moon_RunSector7_Cosmoport();
    Moon_ShowFinalCreditsScreen();
}
