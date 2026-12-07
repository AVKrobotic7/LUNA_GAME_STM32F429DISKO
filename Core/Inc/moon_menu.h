/*
 * moon_menu.h
 *
 *  Created on: 6 груд. 2026 р.
 *      Author:AVKrobotics
 */

#ifndef INC_MOON_MENU_H_
#define INC_MOON_MENU_H_

#include <stdint.h>

typedef struct {
    const char *filename;
    uint8_t  race_time;        /* Длительность гонки в секундах (по умолч. 92) */
    uint16_t road_color;       /* Цвет лунной дороги RGB565 (по умолч. 0xCE59) */
    uint16_t sky_color;        /* Цвет лунного неба RGB565 (по умолч. 0x0000) */
    uint8_t  rover_speed;      /* Скорость движения трассы/игрока (по умолч. 5) */
    uint8_t  rival_speed;      /* Скорость 4 соперников (по умолч. 4) */
    uint8_t  crater_freq;      /* Частота появления кратеров 30 пикс. (по умолч. 75) */
    uint8_t  meteor_count;     /* Число падений метеоритов в Секторе 3 (по умолч. 4) */
    uint8_t  turret_interval;  /* Интервал выстрелов башен в тиках (по умолч. 10 = 1 сек) */
    uint8_t  loaded_from_sd;
} MoonLevelConfig_t;

extern MoonLevelConfig_t g_moon_cfg;

void SDMenu_WatchdogTick1ms(void);
void MoonMenu_InitDefaultConfig(void);
uint8_t MoonMenu_ShowStartScreen(void);

#endif /* INC_MOON_MENU_H_ */

