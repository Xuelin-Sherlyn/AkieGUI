/* ============= akiegui_draw.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 图形绘制部分
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#ifndef __AKIEGUI_DRAW_H__
#define __AKIEGUI_DRAW_H__

#include "akiegui_core.h"
#include "akiegui_color.h"
#include "akiegui_font_ascii.h"

/* 设置/重置绘制裁剪区（DWM 局部脏区合成使用） */
void akiegui_draw_set_clip(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void akiegui_draw_reset_clip(void);
int  akiegui_draw_is_clip_enabled(void);
int  akiegui_draw_get_clip(uint16_t *x0, uint16_t *y0, uint16_t *x1, uint16_t *y1);

/* 绘制矩形 */
void akiegui_draw_rect(
    void *fb,
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    akiegui_color_t color
);

/* 绘制单像素（受当前裁剪区约束） */
void akiegui_draw_pixel(
    void *fb,
    int32_t x, int32_t y,
    akiegui_color_t color
);

/* 绘制直线（纯整数 Bresenham；dashed=0 实线，非 0 为 4px 虚线） */
void akiegui_draw_line(
    void *fb,
    int32_t x0, int32_t y0,
    int32_t x1, int32_t y1,
    akiegui_color_t color,
    uint8_t dashed
);

/* 绘制圆形（中点圆算法；filled=0 空心圆周，非 0 实心圆） */
void akiegui_draw_circle(
    void *fb,
    int32_t cx, int32_t cy,
    uint16_t radius,
    akiegui_color_t color,
    uint8_t filled
);

/* 绘制矩形边框（零成本内联，左右边扣除上下边宽避免 32bpp 半透明四角叠色） */
static inline void akiegui_draw_border(
    void *fb,
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    uint8_t border_width,
    akiegui_color_t color
) {
    uint16_t inner_h;
    if (border_width == 0u || w == 0u || h == 0u) return;
    if ((uint16_t)border_width * 2u >= w || (uint16_t)border_width * 2u >= h) {
        akiegui_draw_rect(fb, x, y, w, h, color);
        return;
    }
    inner_h = (uint16_t)(h - (uint16_t)border_width * 2u);
    akiegui_draw_rect(fb, x, y, w, border_width, color);
    akiegui_draw_rect(fb, x, (uint16_t)(y + h - border_width), w, border_width, color);
    akiegui_draw_rect(fb, x, (uint16_t)(y + border_width), border_width, inner_h, color);
    akiegui_draw_rect(fb, (uint16_t)(x + w - border_width), (uint16_t)(y + border_width),
                      border_width, inner_h, color);
}

/* 绘制字符 */
void akiegui_draw_char(
    void *fb,
    uint16_t x, uint16_t y,
    char ch,
    akiegui_color_t color,
    akiegui_color_t bg_color,
    uint8_t transparent,
    pFONT *font
);

/* 绘制中文字符 */
void akiegui_draw_chinese_char(
    void *fb,
    uint16_t x, uint16_t y,
    const char *ch,
    akiegui_color_t color,
    akiegui_color_t bg_color,
    uint8_t transparent,
    pFONT *font
);

/* 绘制字符串 */
void akiegui_draw_string(
    void *fb,
    uint16_t x, uint16_t y,
    const char *str,
    akiegui_color_t color,
    akiegui_color_t bg_color,
    uint8_t transparent,
    pFONT *font
);

/* 绘制中文字符串 */
void akiegui_draw_chinese_string(
    void *fb,
    uint16_t x, uint16_t y,
    const char *str,
    akiegui_color_t color,
    akiegui_color_t bg_color,
    uint8_t transparent,
    pFONT *chinese_font,
    pFONT *ascii_font
);

/* 计算字符串宽度 */
uint16_t akiegui_text_width(const char *str, pFONT *font);

/* 在 max_width 内生成 ASCII 省略号文本，返回实际宽度；0 表示连 "..." 都放不下。
 * dst 至少为 strlen(src) + 4 字节。 */
uint16_t akiegui_text_ellipsis(char *dst, uint16_t dst_size,
                               const char *src, uint16_t max_width, pFONT *font);

/* 在 max_width 内绘制 ASCII 字符串（超宽自动加 "..."；center=1 居中，0 左对齐） */
void akiegui_draw_string_ellipsis(
    void *fb,
    uint16_t x, uint16_t y,
    uint16_t max_width,
    uint8_t center,
    const char *str,
    akiegui_color_t color,
    akiegui_color_t bg_color,
    uint8_t transparent,
    pFONT *font
);

/* 中英混排的实际像素宽度 */
uint16_t akiegui_text_width_mixed(const char *str, pFONT *chinese_font, pFONT *ascii_font);

/* 中英混排的省略号版本 */
uint16_t akiegui_text_ellipsis_mixed(char *dst, uint16_t dst_size,
                                     const char *src, uint16_t max_width,
                                     pFONT *chinese_font, pFONT *ascii_font);

/* 在 max_width 内绘制中英混排字符串（超宽自动加 "..."；center=1 居中，0 左对齐） */
void akiegui_draw_chinese_string_ellipsis(
    void *fb,
    uint16_t x, uint16_t y,
    uint16_t max_width,
    uint8_t center,
    const char *str,
    akiegui_color_t color,
    akiegui_color_t bg_color,
    uint8_t transparent,
    pFONT *chinese_font,
    pFONT *ascii_font
);

#endif