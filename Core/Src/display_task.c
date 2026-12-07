/*
 * display_task.c
 *
 *  Created on: 26 серп. 2026 р.
 *      Author: AVKrobotics
 */
/* ========================================================================= */
/*                       DISPLAY_TASK.C — ЧАСТЬ 1 ИЗ 3                       */
/* ========================================================================= */
#include <stdio.h>
#include "main.h"
#include "display_task.h"
#include "font.h"
#include "ili9341_ltdc.h"

extern void ILI9341_WriteCommand(uint8_t cmd);
extern void ILI9341_WriteData(uint8_t data);

/* ========================================================================= */
/* АППАРАТНАЯ ЗАЛИВКА ФОНА 320x240                                           */
/* ========================================================================= */
void ILI9341_FillScreen_FastBlue(void) {
    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(0x00); ILI9341_WriteData(0x00);
    ILI9341_WriteData(0x01); ILI9341_WriteData(0x3F);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(0x00); ILI9341_WriteData(0x00);
    ILI9341_WriteData(0x00); ILI9341_WriteData(0xEF);

    ILI9341_WriteCommand(0x2C);

    LCD_DC_DATA();
    LCD_CS_LOW();

    uint32_t total_pixels = 320 * 240;
    for (uint32_t i = 0; i < total_pixels; i++) {
        SendByte_HardwareSPI5(0x00);
        SendByte_HardwareSPI5(0x1F);
    }
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}

void LCD_FillRect_SPI5(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    if (x >= 320 || y >= 240 || w == 0 || h == 0) return;
    if (x + w > 320) w = 320 - x;
    if (y + h > 240) h = 240 - y;

    uint16_t x2 = x + w - 1;
    uint16_t y2 = y + h - 1;

    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(x >> 8);  ILI9341_WriteData(x & 0xFF);
    ILI9341_WriteData(x2 >> 8); ILI9341_WriteData(x2 & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(y >> 8);  ILI9341_WriteData(y & 0xFF);
    ILI9341_WriteData(y2 >> 8); ILI9341_WriteData(y2 & 0xFF);

    ILI9341_WriteCommand(0x2C);

    LCD_DC_DATA();
    LCD_CS_LOW();

    uint8_t hi = (color >> 8) & 0xFF;
    uint8_t lo = color & 0xFF;
    uint32_t total = (uint32_t)w * h;
    for (uint32_t i = 0; i < total; i++) {
        SendByte_HardwareSPI5(hi);
        SendByte_HardwareSPI5(lo);
    }
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}

void Draw_SinglePixel_SPI5(uint16_t x, uint16_t y, uint16_t color) {
    if (x >= 320 || y >= 240) return;

    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(x >> 8); ILI9341_WriteData(x & 0xFF);
    ILI9341_WriteData(x >> 8); ILI9341_WriteData(x & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(y >> 8); ILI9341_WriteData(y & 0xFF);
    ILI9341_WriteData(y >> 8); ILI9341_WriteData(y & 0xFF);

    ILI9341_WriteCommand(0x2C);

    LCD_DC_DATA();
    LCD_CS_LOW();
    SendByte_HardwareSPI5((color >> 8) & 0xFF);
    SendByte_HardwareSPI5(color & 0xFF);
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}

/* ========================================================================= */
/* ВЫВОД МЕЛКОГО ШРИФТА 1:1 (const Font_t Font_8x12)                         */
/* ========================================================================= */
static void DrawChar_Small8x12(uint16_t x, uint16_t y, char chr, uint16_t color, uint16_t bg_color) {
    if (chr < 32 || chr > 127) chr = ' ';
    uint32_t char_index = (chr - 32) * Font_8x12.height;

    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(x >> 8);       ILI9341_WriteData(x & 0xFF);
    ILI9341_WriteData((x + 7) >> 8); ILI9341_WriteData((x + 7) & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(y >> 8);        ILI9341_WriteData(y & 0xFF);
    ILI9341_WriteData((y + 11) >> 8); ILI9341_WriteData((y + 11) & 0xFF);

    ILI9341_WriteCommand(0x2C);

    LCD_DC_DATA();
    LCD_CS_LOW();

    uint8_t c_hi = (color >> 8) & 0xFF;    uint8_t c_low = color & 0xFF;
    uint8_t b_hi = (bg_color >> 8) & 0xFF; uint8_t b_low = bg_color & 0xFF;

    for (uint8_t i = 0; i < Font_8x12.height; i++) {
        uint8_t bit_line = Font_8x12.data[char_index + i];
        for (uint8_t j = 0; j < Font_8x12.width; j++) {
            if (bit_line & (0x80 >> j)) {
                SendByte_HardwareSPI5(c_hi); SendByte_HardwareSPI5(c_low);
            } else {
                SendByte_HardwareSPI5(b_hi); SendByte_HardwareSPI5(b_low);
            }
        }
    }
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}

void DrawString_Small8x12(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color) {
    while (*str) {
        DrawChar_Small8x12(x, y, *str++, color, bg_color);
        x += 8;
        if (x + 8 > 320) break;
    }
}

/* ========================================================================= */
/* ВЫВОД КРУПНОГО ШРИФТА 12x18 (МАСШТАБИРОВАНИЕ 1.5x)                        */
/* ========================================================================= */
static void DrawChar_Scale12x18(uint16_t x, uint16_t y, char chr, uint16_t color, uint16_t bg_color) {
    if (chr < 32 || chr > 127) chr = ' ';
    uint32_t char_index = (chr - 32) * Font_8x12.height;

    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(x >> 8);        ILI9341_WriteData(x & 0xFF);
    ILI9341_WriteData((x + 11) >> 8); ILI9341_WriteData((x + 11) & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(y >> 8);        ILI9341_WriteData(y & 0xFF);
    ILI9341_WriteData((y + 17) >> 8); ILI9341_WriteData((y + 17) & 0xFF);

    ILI9341_WriteCommand(0x2C);

    LCD_DC_DATA();
    LCD_CS_LOW();

    uint8_t c_high = (color >> 8) & 0xFF;    uint8_t c_low = color & 0xFF;
    uint8_t b_high = (bg_color >> 8) & 0xFF;  uint8_t b_low = bg_color & 0xFF;

    for (uint8_t i = 0; i < Font_8x12.height; i++) {
        uint8_t bit_line = Font_8x12.data[char_index + i];
        uint8_t repeat_vertical = ((i % 2) == 0) ? 2 : 1;

        for (uint8_t k = 0; k < repeat_vertical; k++) {
            for (uint8_t j = 0; j < Font_8x12.width; j += 2) {
                uint8_t p1 = (bit_line & (0x80 >> j)) ? 1 : 0;
                uint8_t p2 = (bit_line & (0x80 >> (j + 1))) ? 1 : 0;

                for (uint8_t p = 0; p < 3; p++) {
                    uint8_t active = (p == 0) ? p1 : ((p == 2) ? p2 : (p1 | p2));
                    if (active) {
                        SendByte_HardwareSPI5(c_high); SendByte_HardwareSPI5(c_low);
                    } else {
                        SendByte_HardwareSPI5(b_high); SendByte_HardwareSPI5(b_low);
                    }
                }
            }
        }
    }
    while (SPI5->SR & SPI_SR_BSY);
    LCD_CS_HIGH();
}

void DrawString_BigSPI(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color) {
    while (*str) {
        DrawChar_Scale12x18(x, y, *str++, color, bg_color);
        x += 12;
        if (x + 12 > 320) break;
    }
}
