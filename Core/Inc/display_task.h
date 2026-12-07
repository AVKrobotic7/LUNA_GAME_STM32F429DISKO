/*
 * display_task.h
 *
 *  Created on: 26 серп. 2026 р.
 *      Author: AVKrobotics
 */
#ifndef __DISPLAY_TASK_H
#define __DISPLAY_TASK_H

#include <stdint.h>
#include "main.h"

/* Палитра цветов RGB565 */
#define RGB_BLACK       0x0000
#define RGB_WHITE       0xFFFF
#define RGB_BLUE        0x031F
#define RGB_GREEN       0x05E0
#define RGB_RED         0xF800
#define RGB_YELLOW      0xFFE0
#define RGB_DARK_GREY   0x18C3
#define RGB_LIGHT_GREY  0xC618

/* Физические параметры дисплея (Альбомный режим 320x240) */
#define LCD_WIDTH       320
#define LCD_HEIGHT      240

/* Макрос прямого вывода байта в SPI5 */
#define SendByte_HardwareSPI5(byte) do {               \
    SPI5->DR = (byte);                                 \
    while (!(SPI5->SR & SPI_SR_TXE));                  \
} while(0)

/* Прототипы базовых функций отрисовки по SPI5 */
void ILI9341_FillScreen_FastBlue(void);
void LCD_FillRect_SPI5(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void Draw_SinglePixel_SPI5(uint16_t x, uint16_t y, uint16_t color);
void DrawString_Small8x12(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color);
void DrawString_BigSPI(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color);

#endif /* __DISPLAY_TASK_H */
