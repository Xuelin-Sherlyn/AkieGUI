/* ============= akiegui_color.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 颜色转换部分
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#ifndef __AKIEGUI_COLOR_H__
#define __AKIEGUI_COLOR_H__

#include "akiegui_config.h"
#include <stdint.h>

/* ===== 根据 BPP 选择颜色转换 ===== */
#if AKIEGUI_LCD_BPP == 16
typedef uint16_t akiegui_color_t;
#elif AKIEGUI_LCD_BPP == 24 || AKIEGUI_LCD_BPP == 32
typedef uint32_t akiegui_color_t;
#else
#error "AKIEGUI_LCD_BPP must be 16, 24, or 32"
#endif

/* ARGB8888 转本地颜色格式 */
static inline akiegui_color_t akiegui_argb888_to_native(uint32_t rgb) {
#if AKIEGUI_LCD_BPP == 16
    uint16_t r = (rgb >> 19) & 0x1F;
    uint16_t g = (rgb >> 10) & 0x3F;
    uint16_t b = (rgb >> 3) & 0x1F;
    return (r << 11) | (g << 5) | b;
#elif AKIEGUI_LCD_BPP == 24
    return rgb & 0x00FFFFFFu;
#elif AKIEGUI_LCD_BPP == 32
    return rgb;
#else
#error "AKIEGUI_LCD_BPP must be 16, 24, or 32"
#endif
}

static inline uint32_t akiegui_native_to_argb888(akiegui_color_t color) {
#if AKIEGUI_LCD_BPP == 16
    uint8_t r = (color >> 11) & 0x1F;
    uint8_t g = (color >> 5) & 0x3F;
    uint8_t b = color & 0x1F;
    
    r = (r << 3) | (r >> 2);
    g = (g << 2) | (g >> 4);
    b = (b << 3) | (b >> 2);
    
    return (r << 16) | (g << 8) | b;
#elif AKIEGUI_LCD_BPP == 24
    return color & 0x00FFFFFFu;
#elif AKIEGUI_LCD_BPP == 32
    return color;
#else
#error "AKIEGUI_LCD_BPP must be 16, 24, or 32"
#endif
}

static inline uint32_t alpha_blend(uint32_t bg, uint32_t fg) {
    uint8_t a = (fg >> 24) & 0xFF;
    if (a == 0xFF) return fg;
    if (a == 0x00) return bg;

    uint8_t bg_r = (bg >> 16) & 0xFF;
    uint8_t bg_g = (bg >> 8) & 0xFF;
    uint8_t bg_b = bg & 0xFF;

    uint8_t fg_r = (fg >> 16) & 0xFF;
    uint8_t fg_g = (fg >> 8) & 0xFF;
    uint8_t fg_b = fg & 0xFF;

    uint8_t r = (fg_r * a + bg_r * (255 - a)) / 255;
    uint8_t g = (fg_g * a + bg_g * (255 - a)) / 255;
    uint8_t b = (fg_b * a + bg_b * (255 - a)) / 255;

    return (0xFFu << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
}

/* 向帧缓冲写入单个像素（24bpp 使用 3 字节小端 BGR 排列，与 LTDC/DIB RGB888 一致） */
static inline void akiegui_fb_put_pixel(void *fb, uint32_t pixel_index, akiegui_color_t color) {
#if AKIEGUI_LCD_BPP == 16
    ((uint16_t *)fb)[pixel_index] = color;
#elif AKIEGUI_LCD_BPP == 24
    uint8_t *dst = (uint8_t *)fb + pixel_index * 3u;
    dst[0] = (uint8_t)(color & 0xFFu);
    dst[1] = (uint8_t)((color >> 8) & 0xFFu);
    dst[2] = (uint8_t)((color >> 16) & 0xFFu);
#elif AKIEGUI_LCD_BPP == 32
    uint32_t *fb32 = (uint32_t *)fb;
#if AKIEGUI_ENABLE_BLEND
    fb32[pixel_index] = alpha_blend(fb32[pixel_index], color);
#else
    fb32[pixel_index] = color;
#endif
#endif
}

/* 预定义颜色（ARGB8888 格式；高 8 位 Alpha=0 表示透明）*/
#define AKIEGUI_RED     0xFFFF0000u
#define AKIEGUI_GREEN   0xFF00FF00u
#define AKIEGUI_BLUE    0xFF0000FFu
#define AKIEGUI_WHITE   0xFFFFFFFFu
#define AKIEGUI_BLACK   0xFF000000u
#define AKIEGUI_YELLOW  0xFFFFFF00u
#define AKIEGUI_CYAN    0xFF00FFFFu
#define AKIEGUI_MAGENTA 0xFFFF00FFu
#define AKIEGUI_GRAY    0xFF808080u
#define AKIEGUI_LTGRAY  0xFFC0C0C0u
#define AKIEGUI_DKGRAY  0xFF404040u
#define AKIEGUI_TRANSP  0x00FFFF00u  /* 高 8 位 Alpha=0，兼顾旧值 0xFFFF00 */

#endif