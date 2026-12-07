/*
 * moon_menu.c
 *
 *  Created on: 6 груд. 2026 р.
 *      Author: AVKrobotica
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmsis_os.h"
#include "fatfs.h"
#include "moon_menu.h"
#include "sound_fx.h"
#include "main.h"
#include "vazdehod1.h"
#include "vazdehod2.h"
#include "vazdehod3.h"
#include "vazdehod4.h"
#include "vazdehod5.h"

#define SCREEN_W 320
#define SCREEN_H 240

extern void Draw_SinglePixel_SPI5(uint16_t x, uint16_t y, uint16_t color);
extern void LCD_FillRect_SPI5(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
//extern void DrawString_Small8x12(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color);
extern void DrawString_BigSPI(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color);

MoonLevelConfig_t g_moon_cfg;
static FATFS sd_fs;
static FIL sd_fil;

/* Переменные сторожевого 20-секундного таймера диагностики SD (совместимо с SysTick_Handler) */
volatile uint8_t      g_sd_wdg_active = 0U;
volatile uint16_t     g_sd_wdg_ms     = 0U;
//volatile const char  *g_sd_diag_step  = "IDLE";
extern volatile const char *g_sd_diag_step;
static   int16_t      g_sd_status_y   = 186;

#define MOON_MENU_ITEM_COUNT 5U

void SDMenu_WatchdogTick1ms(void) {
    if (!g_sd_wdg_active) return;

    g_sd_wdg_ms++;
    if (g_sd_wdg_ms >= 20000U) {
        g_sd_wdg_active = 0U;

        LCD_FillRect_SPI5(10, 60, SCREEN_W - 20, 110, 0x0000);
        LCD_FillRect_SPI5(10, 60, SCREEN_W - 20, 3, 0xF800);
        LCD_FillRect_SPI5(10, 167, SCREEN_W - 20, 3, 0xF800);

        DrawString_BigSPI(36, 72,  "TIME OUT (20 SEC)!", 0xF800, 0x0000);
        DrawString_BigSPI(20, 102, "HUNG AT FUNCTION:",  0xFFE0, 0x0000);
        DrawString_BigSPI(20, 128, (const char *)g_sd_diag_step, 0x07FF, 0x0000);

        for (volatile uint32_t d = 0; d < 25000000UL; d++) {
            __NOP();
        }
        NVIC_SystemReset();
    }
}

static void SDMenu_SetStep(const char *step_name) {
    g_sd_diag_step = step_name;
    LCD_FillRect_SPI5(16, g_sd_status_y - 2, SCREEN_W - 32, 22, 0x0008);
    DrawString_BigSPI(20, g_sd_status_y, step_name, 0xFFE0, 0x0008);
}

static const char * Get_MenuLabel(uint8_t idx) {
    switch (idx) {
        case 0:  return "DEFAULT (STANDARD)";
        case 1:  return "MOON1.TXT";
        case 2:  return "MOON2.TXT";
        case 3:  return "MOON3.TXT";
        case 4:  return "MOON4.TXT";
        default: return "DEFAULT";
    }
}

static const char * Get_SDFilename(uint8_t idx) {
    switch (idx) {
        case 1:  return "MOON1.TXT";
        case 2:  return "MOON2.TXT";
        case 3:  return "MOON3.TXT";
        case 4:  return "MOON4.TXT";
        default: return "";
    }
}

static const char * Get_FatFsErrorName(FRESULT res) {
    switch (res) {
        case FR_OK:             return "OK";
        case FR_DISK_ERR:       return "ERR: DISK_ERR";
        case FR_INT_ERR:        return "ERR: INT_ERR";
        case FR_NOT_READY:      return "ERR: NO_SD_CARD";
        case FR_NO_FILE:        return "ERR: NO_FILE";
        case FR_NO_PATH:        return "ERR: NO_PATH";
        case FR_INVALID_NAME:   return "ERR: BAD_NAME";
        case FR_DENIED:         return "ERR: DENIED";
        case FR_EXIST:          return "ERR: EXIST";
        case FR_INVALID_OBJECT: return "ERR: BAD_OBJ";
        case FR_WRITE_PROTECTED:return "ERR: READ_ONLY";
        case FR_INVALID_DRIVE:  return "ERR: BAD_DRIVE";
        case FR_NOT_ENABLED:    return "ERR: NO_WORKAREA";
        case FR_NO_FILESYSTEM:  return "ERR: NOT_FAT32";
        default:                return "ERR: SD_UNKNOWN";
    }
}

void MoonMenu_InitDefaultConfig(void) {
    g_moon_cfg.filename        = "DEFAULT";
    g_moon_cfg.race_time       = 92U;
    g_moon_cfg.road_color      = 0x2104U; /* Глубоко тёмно-серая дорога (чуть светлее чёрного фона) */
    g_moon_cfg.sky_color       = 0x0000U;
    g_moon_cfg.rover_speed     = 5U;
    g_moon_cfg.rival_speed     = 4U;
    g_moon_cfg.crater_freq     = 75U;
    g_moon_cfg.meteor_count    = 4U;
    g_moon_cfg.turret_interval = 10U;
    g_moon_cfg.loaded_from_sd  = 0U;
}

static void Draw_RadioCircle(int16_t cx, int16_t cy, uint8_t selected) {
    uint16_t ring_col = selected ? 0x07E0 : 0xFFFF;
    uint16_t fill_col = selected ? 0xFFE0 : 0x0008;

    LCD_FillRect_SPI5(cx - 7, cy - 7, 14, 14, 0x0008);

    LCD_FillRect_SPI5(cx - 3, cy - 6, 7, 1, ring_col);
    LCD_FillRect_SPI5(cx - 3, cy + 6, 7, 1, ring_col);
    LCD_FillRect_SPI5(cx - 6, cy - 3, 1, 7, ring_col);
    LCD_FillRect_SPI5(cx + 6, cy - 3, 1, 7, ring_col);
    Draw_SinglePixel_SPI5(cx - 5, cy - 4, ring_col);
    Draw_SinglePixel_SPI5(cx - 4, cy - 5, ring_col);
    Draw_SinglePixel_SPI5(cx + 5, cy - 4, ring_col);
    Draw_SinglePixel_SPI5(cx + 4, cy - 5, ring_col);
    Draw_SinglePixel_SPI5(cx - 5, cy + 4, ring_col);
    Draw_SinglePixel_SPI5(cx - 4, cy + 5, ring_col);
    Draw_SinglePixel_SPI5(cx + 5, cy + 4, ring_col);
    Draw_SinglePixel_SPI5(cx + 4, cy + 5, ring_col);

    if (selected) {
        LCD_FillRect_SPI5(cx - 3, cy - 3, 7, 7, fill_col);
    }
}

static void Parse_ConfigLine(char *line) {
    char *eq = strchr(line, '=');
    if (!eq) return;
    *eq = '\0';
    char *key = line;
    char *val = eq + 1;

    if (strcmp(key, "RACE_TIME") == 0)            g_moon_cfg.race_time       = (uint8_t)strtol(val, NULL, 0);
    else if (strcmp(key, "ROAD_COLOR") == 0)      g_moon_cfg.road_color      = (uint16_t)strtol(val, NULL, 0);
    else if (strcmp(key, "SKY_COLOR") == 0)       g_moon_cfg.sky_color       = (uint16_t)strtol(val, NULL, 0);
    else if (strcmp(key, "ROVER_SPEED") == 0)     g_moon_cfg.rover_speed     = (uint8_t)strtol(val, NULL, 0);
    else if (strcmp(key, "RIVAL_SPEED") == 0)     g_moon_cfg.rival_speed     = (uint8_t)strtol(val, NULL, 0);
    else if (strcmp(key, "CRATER_FREQ") == 0)     g_moon_cfg.crater_freq     = (uint8_t)strtol(val, NULL, 0);
    else if (strcmp(key, "METEOR_COUNT") == 0)    g_moon_cfg.meteor_count    = (uint8_t)strtol(val, NULL, 0);
    else if (strcmp(key, "TURRET_INTERVAL") == 0) g_moon_cfg.turret_interval = (uint8_t)strtol(val, NULL, 0);
}

static FRESULT Load_ConfigFromSD(uint8_t item_idx) {
    MoonMenu_InitDefaultConfig();
    if (item_idx == 0) return FR_OK;

    g_sd_wdg_ms     = 0U;
    g_sd_wdg_active = 1U;

    SDMenu_SetStep("STEP 1: F_MOUNT");
    FRESULT res = f_mount(&sd_fs, (TCHAR const *)USERPath, 0);
    if (res != FR_OK) {
        g_sd_wdg_active = 0U;
        return res;
    }

    char *full_path = (char *)pvPortMalloc(32);
    if (!full_path) {
        f_mount(NULL, (TCHAR const *)USERPath, 0);
        g_sd_wdg_active = 0U;
        return FR_INT_ERR;
    }
    snprintf(full_path, 32, "%s%s", USERPath, Get_SDFilename(item_idx));

    SDMenu_SetStep("STEP 6: F_OPEN");
    res = f_open(&sd_fil, full_path, FA_READ);
    vPortFree(full_path);

    if (res != FR_OK) {
        f_mount(NULL, (TCHAR const *)USERPath, 0);
        g_sd_wdg_active = 0U;
        return res;
    }

    SDMenu_SetStep("STEP 7: F_GETS");
    char *line_buf = (char *)pvPortMalloc(96);
    if (line_buf != NULL) {
        g_moon_cfg.filename = Get_MenuLabel(item_idx);
        while (f_gets(line_buf, 96, &sd_fil) != NULL) {
            char first = *line_buf;
            if (first == '#' || first == '\r' || first == '\n' || first == '\0') continue;
            Parse_ConfigLine(line_buf);
        }
        vPortFree(line_buf);
    }

    SDMenu_SetStep("STEP 8: F_CLOSE");
    f_close(&sd_fil);
    f_mount(NULL, (TCHAR const *)USERPath, 0);

    g_sd_wdg_active = 0U;
    g_moon_cfg.loaded_from_sd = 1U;
    return FR_OK;
}

static void MoonMenu_DrawRoverPreview(uint8_t rover_idx, int16_t x, int16_t y, uint16_t dw, uint16_t dh) {
    const uint16_t *ptr = image_data_vazdehod5;
    uint16_t ow = VAZDEHOD5_W, oh = VAZDEHOD5_H;
    switch (rover_idx) {
        case 0: ptr = image_data_vazdehod1; ow = VAZDEHOD1_W; oh = VAZDEHOD1_H; break;
        case 1: ptr = image_data_vazdehod2; ow = VAZDEHOD2_W; oh = VAZDEHOD2_H; break;
        case 2: ptr = image_data_vazdehod3; ow = VAZDEHOD3_W; oh = VAZDEHOD3_H; break;
        case 3: ptr = image_data_vazdehod4; ow = VAZDEHOD4_W; oh = VAZDEHOD4_H; break;
        default: ptr = image_data_vazdehod5; ow = VAZDEHOD5_W; oh = VAZDEHOD5_H; break;
    }

    for (uint16_t row = 0; row < dh; row++) {
        uint16_t sr = (row * oh) / dh;
        for (uint16_t col = 0; col < dw; col++) {
            uint16_t sc = (col * ow) / dw;
            uint32_t idx = ((uint32_t)sr * ow + sc) * 2U;
            uint16_t color = (ptr[idx] & 0xFF00U) | (ptr[idx + 1U] >> 8);
            if (color == 0xFFFF || color == 0xFFDF || color == 0xF7BE || color == 0xF79E ||
                color == 0xF7DF || color == 0xDFFF || color == 0xBEF7) continue;
            Draw_SinglePixel_SPI5(x + (int16_t)col, y + (int16_t)row, color);
        }
    }
}

/* Вспомогательная проверка нажатия PA0 (срабатывает и на синюю B1 платы, и на внешнюю кнопку) */
static uint8_t MoonMenu_ReadPA0Pressed(void) {
    return (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET) ? 1U : 0U;
}

/* Этап 1: Выбор файла конфигурации SD-карты (PA1: вниз, PA2: вверх, PA0: загрузка) */
static void MoonMenu_RunSDSelectScreen(void) {
    uint8_t sel_idx = 0;
    uint8_t idle_b1 = MoonMenu_ReadPA0Pressed();
    uint8_t prev_b1 = idle_b1;

    LCD_FillRect_SPI5(0, 0, SCREEN_W, SCREEN_H, 0x0008);
    LCD_FillRect_SPI5(0, 0, SCREEN_W, 4, 0x041F);
    LCD_FillRect_SPI5(0, 4, SCREEN_W, 4, 0xFFE0);

    DrawString_BigSPI(32, 14, "SELECT MOON CONFIG", 0xFFE0, 0x0008);
    DrawString_BigSPI(16, 40, "PA1/2:SEL  PA0:LOAD", 0x07FF, 0x0008);

    for (uint8_t i = 0; i < MOON_MENU_ITEM_COUNT; i++) {
        int16_t row_y = 68 + (int16_t)(i * 23);
        Draw_RadioCircle(24, row_y + 8, (i == sel_idx) ? 1 : 0);
        uint16_t col = (i == sel_idx) ? 0x07E0 : 0xFFFF;
        DrawString_BigSPI(40, (uint16_t)row_y, Get_MenuLabel(i), col, 0x0008);
    }

    while (1) {
        uint8_t changed = 0;

        /* PA1 (активный 0) -> следующий файл */
        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1) == GPIO_PIN_RESET) {
            sel_idx = (sel_idx + 1U) % MOON_MENU_ITEM_COUNT;
            changed = 1;
            osDelay(180);
        }

        /* PA2 (активный 0) -> предыдущий файл */
        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2) == GPIO_PIN_RESET) {
            sel_idx = (sel_idx + MOON_MENU_ITEM_COUNT - 1U) % MOON_MENU_ITEM_COUNT;
            changed = 1;
            osDelay(180);
        }

        if (changed) {
            for (uint8_t i = 0; i < MOON_MENU_ITEM_COUNT; i++) {
                int16_t row_y = 68 + (int16_t)(i * 23);
                Draw_RadioCircle(24, row_y + 8, (i == sel_idx) ? 1 : 0);
                uint16_t col = (i == sel_idx) ? 0x07E0 : 0xFFFF;
                DrawString_BigSPI(40, (uint16_t)row_y, Get_MenuLabel(i), col, 0x0008);
            }
        }

        /* PA0 -> загрузка выбранной конфигурации */
        uint8_t curr_b1 = MoonMenu_ReadPA0Pressed();
        if (curr_b1 != idle_b1 && prev_b1 == idle_b1) {
            while (MoonMenu_ReadPA0Pressed() != idle_b1) {
                osDelay(20);
            }
            FRESULT res = Load_ConfigFromSD(sel_idx);
            if (res == FR_OK) {
                LCD_FillRect_SPI5(16, g_sd_status_y - 2, SCREEN_W - 32, 24, 0x0008);
                DrawString_BigSPI(40, g_sd_status_y, "CONFIG LOADED OK!", 0x07E0, 0x0008);
                osDelay(650);
                return;
            } else {
                LCD_FillRect_SPI5(16, g_sd_status_y - 2, SCREEN_W - 32, 24, 0x0008);
                DrawString_BigSPI(24, g_sd_status_y, Get_FatFsErrorName(res), 0xF800, 0x0008);
                osDelay(1400);
                LCD_FillRect_SPI5(16, g_sd_status_y - 2, SCREEN_W - 32, 24, 0x0008);
            }
        }
        prev_b1 = curr_b1;

        osDelay(25);
    }
}

/* Этап 2: Выбор лунохода (PA1/PA2: выбор ROVER 1..5, PA0: старт миссии) */
uint8_t MoonMenu_ShowStartScreen(void) {
    /* Настраиваем сразу PA0 (без подтяжки) и PA1, PA2 (с внутренней подтяжкой PULLUP к +3.3В) */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin  = GPIO_PIN_0;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin  = GPIO_PIN_1 | GPIO_PIN_2;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    osDelay(20);

    MoonMenu_RunSDSelectScreen();

    uint8_t sel_rover = 4;
    uint8_t idle_b1   = MoonMenu_ReadPA0Pressed();
    uint8_t prev_b1   = idle_b1;

    static const char *rover_names[5] = {
        "ROVER 1: LIGHT",
        "ROVER 2: SCOUT",
        "ROVER 3: ARMOR",
        "ROVER 4: HEAVY",
        "ROVER 5: TURBO"
    };

    LCD_FillRect_SPI5(0, 0, SCREEN_W, SCREEN_H, 0x0008);
    LCD_FillRect_SPI5(0, 0, SCREEN_W, 4, 0x041F);
    LCD_FillRect_SPI5(0, 4, SCREEN_W, 4, 0xFFE0);

    DrawString_BigSPI(56, 14, "SELECT LUNOKHOD", 0xFFE0, 0x0008);
    DrawString_BigSPI(16, 40, "PA1/2:ROVER PA0:GO", 0x07FF, 0x0008);

    LCD_FillRect_SPI5(16, 68, 288, 124, 0x1082);
    MoonMenu_DrawRoverPreview(sel_rover, 120, 76, 80, 56);
    DrawString_BigSPI(68, 142, rover_names[sel_rover], 0xFFFF, 0x1082);

    char cfg_buf[32];
    snprintf(cfg_buf, sizeof(cfg_buf), "CFG: %s", g_moon_cfg.filename);
    DrawString_BigSPI(44, 168, cfg_buf, 0x07E0, 0x1082);
    DrawString_BigSPI(32, 206, "PRESS PA0 TO START!", 0xFFE0, 0x0008);

    while (1) {
        uint8_t changed = 0;

        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1) == GPIO_PIN_RESET) {
            sel_rover = (sel_rover + 1U) % 5U;
            changed = 1;
            osDelay(180);
        }

        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2) == GPIO_PIN_RESET) {
            sel_rover = (sel_rover + 4U) % 5U;
            changed = 1;
            osDelay(180);
        }

        if (changed) {
            LCD_FillRect_SPI5(116, 74, 88, 60, 0x1082);
            MoonMenu_DrawRoverPreview(sel_rover, 120, 76, 80, 56);
            DrawString_BigSPI(68, 142, rover_names[sel_rover], 0xFFFF, 0x1082);
        }

        uint8_t curr_b1 = MoonMenu_ReadPA0Pressed();
        if (curr_b1 != idle_b1 && prev_b1 == idle_b1) {
            while (MoonMenu_ReadPA0Pressed() != idle_b1) {
                osDelay(20);
            }
            return sel_rover;
        }
        prev_b1 = curr_b1;

        osDelay(25);
    }
}
