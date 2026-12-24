/* ============= akiegui_draw.c ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 图形绘制部分
 *
 * 所有绘制入口都先裁剪到 g_akiegui.fb_width/fb_height 范围内，
 * 任何超出屏幕的坐标都不会写越帧缓冲（Issue 0002）。
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 * 修改部分: 量子白羊 <2829478110@qq.com>
 */
#include "akiegui_draw.h"
#include "akiegui_color.h"

#include <string.h>

/* 把矩形裁剪到当前帧缓冲可见区域；返回 1 表示仍有可见像素。 */
static int akiegui_clip_rect(uint16_t *x, uint16_t *y, uint16_t *w, uint16_t *h) {
    uint32_t fb_w = g_akiegui.fb_width;
    uint32_t fb_h = g_akiegui.fb_height;
    uint32_t x0, y0, x1, y1;

    if (x == NULL || y == NULL || w == NULL || h == NULL) return 0;
    if (fb_w == 0u || fb_h == 0u || *w == 0u || *h == 0u) return 0;

    x0 = *x;
    y0 = *y;
    if (x0 >= fb_w || y0 >= fb_h) return 0;

    x1 = x0 + *w;
    y1 = y0 + *h;
    if (x1 > fb_w) x1 = fb_w;
    if (y1 > fb_h) y1 = fb_h;
    if (x1 <= x0 || y1 <= y0) return 0;

    *x = (uint16_t)x0;
    *y = (uint16_t)y0;
    *w = (uint16_t)(x1 - x0);
    *h = (uint16_t)(y1 - y0);
    return 1;
}

/**
  * @brief	矩形绘制
  *	@param	fb: 绘制缓冲区
  *	@param	x: 矩形坐标 X
  *	@param	y: 矩形坐标 Y
  *	@param	w: 矩形宽度
  *	@param	h: 矩形高度
  *	@param	color: 矩形颜色
*/
void akiegui_draw_rect(
    void *fb,
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    akiegui_color_t color
) {
    uint32_t fb_width = g_akiegui.fb_width;
    uint16_t cx = x, cy = y, cw = w, ch = h;
    uint32_t row, col;

    if (fb == NULL) return;
    if (!akiegui_clip_rect(&cx, &cy, &cw, &ch)) return;

#if AkieGUI_LCD_BPP == 16
    uint16_t *fb16 = (uint16_t *)fb;
    for (row = 0; row < ch; row++) {
        uint16_t *dst = fb16 + (uint32_t)(cy + row) * fb_width + cx;
        for (col = 0; col < cw; col++) {
            dst[col] = color;
        }
    }
#elif AkieGUI_LCD_BPP == 24 || AkieGUI_LCD_BPP == 32
    uint32_t *fb32 = (uint32_t *)fb;
    for (row = 0; row < ch; row++) {
        uint32_t *dst = fb32 + (uint32_t)(cy + row) * fb_width + cx;
        for (col = 0; col < cw; col++) {
#if AkieGUI_LCD_BPP == 32 && AKIEGUI_ENABLE_BLEND
            dst[col] = alpha_blend(dst[col], color);
#else
            dst[col] = color;
#endif
        }
    }
#endif
}

/**
  * @brief	字符绘制
  *	@param	fb: 绘制缓冲区
  *	@param	x: 字符坐标 X
  *	@param	y: 字符坐标 Y
  * @param  ch: 字符
  *	@param	color: 字符颜色
  *	@param	bg_color: 背景颜色
  * @param  transparent: 背景是否透明
  * @param  font: 使用的字体
*/
void akiegui_draw_char(
    void *fb,
    uint16_t x, uint16_t y,
    char ch,
    akiegui_color_t color,
    akiegui_color_t bg_color,
    uint8_t transparent,
    pFONT *font
) {
    uint32_t fb_width = g_akiegui.fb_width;
    uint32_t fb_height = g_akiegui.fb_height;
    uint16_t rows, cols;
    uint16_t bytes_per_row;
    uint16_t glyph_offset;
    uint16_t row, byte_idx, bit;

    if (fb == NULL || font == NULL || font->pTable == NULL) return;
    if (ch < 32 || ch > 126) return;
    if (font->Width == 0u || font->Height == 0u || font->Sizes == 0u) return;
    if (fb_width == 0u || fb_height == 0u) return;
    if (x >= fb_width || y >= fb_height) return;

    rows = font->Height;
    cols = font->Width;
    if ((uint32_t)x + cols > fb_width) cols = (uint16_t)(fb_width - x);
    if ((uint32_t)y + rows > fb_height) rows = (uint16_t)(fb_height - y);
    if (cols == 0u || rows == 0u) return;

    glyph_offset = (uint16_t)((uint16_t)(ch - 32) * font->Sizes);
    bytes_per_row = (uint16_t)((font->Width + 7u) / 8u);

#if AkieGUI_LCD_BPP == 16
    uint16_t *fb16 = (uint16_t *)fb;
    for (row = 0; row < rows; row++) {
        for (byte_idx = 0; byte_idx < bytes_per_row; byte_idx++) {
            uint8_t data = font->pTable[glyph_offset + row * bytes_per_row + byte_idx];
            uint16_t start_col = (uint16_t)(byte_idx * 8u);

            for (bit = 0; bit < 8u; bit++) {
                uint16_t col = (uint16_t)(start_col + bit);
                uint32_t fb_index;
                if (col >= cols) break;
                fb_index = (uint32_t)(y + row) * fb_width + (uint32_t)(x + col);
                if (data & (1u << (7u - bit))) {
                    fb16[fb_index] = color;
                } else if (!transparent) {
                    fb16[fb_index] = bg_color;
                }
            }
        }
    }
#elif AkieGUI_LCD_BPP == 24 || AkieGUI_LCD_BPP == 32
    uint32_t *fb32 = (uint32_t *)fb;
    for (row = 0; row < rows; row++) {
        for (byte_idx = 0; byte_idx < bytes_per_row; byte_idx++) {
            uint8_t data = font->pTable[glyph_offset + row * bytes_per_row + byte_idx];
            uint16_t start_col = (uint16_t)(byte_idx * 8u);

            for (bit = 0; bit < 8u; bit++) {
                uint16_t col = (uint16_t)(start_col + bit);
                uint32_t fb_index;
                if (col >= cols) break;
                fb_index = (uint32_t)(y + row) * fb_width + (uint32_t)(x + col);
                if (data & (1u << (7u - bit))) {
#if AkieGUI_LCD_BPP == 32 && AKIEGUI_ENABLE_BLEND
                    fb32[fb_index] = alpha_blend(fb32[fb_index], color);
#else
                    fb32[fb_index] = color;
#endif
                } else if (!transparent) {
#if AkieGUI_LCD_BPP == 32 && AKIEGUI_ENABLE_BLEND
                    fb32[fb_index] = alpha_blend(fb32[fb_index], bg_color);
#else
                    fb32[fb_index] = bg_color;
#endif
                }
            }
        }
    }
#endif
}

/**
  * @brief	中文字符绘制
  *	@param	fb: 绘制缓冲区
  *	@param	x: 字符坐标 X
  *	@param	y: 字符坐标 Y
  * @param  ch: GB2312字符
  *	@param	color: 字符颜色
  *	@param	bg_color: 背景颜色
  * @param  transparent: 背景是否透明
  * @param  font: 使用的字体
*/
void akiegui_draw_chinese_char(
    void *fb,
    uint16_t x, uint16_t y,
    const char *ch,             /* GB2312 双字节 */
    akiegui_color_t color,
    akiegui_color_t bg_color,
    uint8_t transparent,
    pFONT *font                 /* 中文字体 */
) {
    uint32_t fb_width = g_akiegui.fb_width;
    uint32_t fb_height = g_akiegui.fb_height;
    uint16_t char_index = 0;
    uint16_t scan = 0;
    uint16_t rows, cols;
    uint16_t bytes_per_row;
    uint16_t row, byte_idx, bit;
    const uint8_t *char_data;

    if (fb == NULL || ch == NULL || font == NULL || font->pTable == NULL) return;
    if (font->Width == 0u || font->Height == 0u || font->Sizes == 0u) return;
    if (font->Table_Rows < 2u) return;
    if (fb_width == 0u || fb_height == 0u) return;
    if (x >= fb_width || y >= fb_height) return;

    /* 在字库中线性查找 GB2312 编码。字库每个字形占两行（位图行 + 编码行），
     * 因此编码行索引为 fb_index+1，步进 2。读取前先做表尾检查。 */
    while (1) {
        if ((uint32_t)(scan + 1u) >= font->Table_Rows) return;
        if (*(font->pTable + (uint32_t)(scan + 1u) * font->Sizes + 0u) == (uint8_t)ch[0] &&
            *(font->pTable + (uint32_t)(scan + 1u) * font->Sizes + 1u) == (uint8_t)ch[1]) {
            char_index = scan;
            break;
        }
        scan = (uint16_t)(scan + 2u);
        if (scan >= font->Table_Rows) return;
    }

    char_data = font->pTable + (uint32_t)char_index * font->Sizes;
    bytes_per_row = (uint16_t)((font->Width + 7u) / 8u);

    rows = font->Height;
    cols = font->Width;
    if ((uint32_t)x + cols > fb_width) cols = (uint16_t)(fb_width - x);
    if ((uint32_t)y + rows > fb_height) rows = (uint16_t)(fb_height - y);
    if (cols == 0u || rows == 0u) return;

#if AkieGUI_LCD_BPP == 16
    uint16_t *fb16 = (uint16_t *)fb;
    for (row = 0; row < rows; row++) {
        for (byte_idx = 0; byte_idx < bytes_per_row; byte_idx++) {
            uint8_t line_byte = char_data[row * bytes_per_row + byte_idx];
            uint16_t start_col = (uint16_t)(byte_idx * 8u);

            for (bit = 0; bit < 8u; bit++) {
                uint16_t col = (uint16_t)(start_col + bit);
                uint32_t fb_index;
                if (col >= cols) break;
                fb_index = (uint32_t)(y + row) * fb_width + (uint32_t)(x + col);
                if (line_byte & (1u << (7u - bit))) {
                    fb16[fb_index] = color;
                } else if (!transparent) {
                    fb16[fb_index] = bg_color;
                }
            }
        }
    }
#elif AkieGUI_LCD_BPP == 24 || AkieGUI_LCD_BPP == 32
    uint32_t *fb32 = (uint32_t *)fb;
    for (row = 0; row < rows; row++) {
        for (byte_idx = 0; byte_idx < bytes_per_row; byte_idx++) {
            uint8_t line_byte = char_data[row * bytes_per_row + byte_idx];
            uint16_t start_col = (uint16_t)(byte_idx * 8u);

            for (bit = 0; bit < 8u; bit++) {
                uint16_t col = (uint16_t)(start_col + bit);
                uint32_t fb_index;
                if (col >= cols) break;
                fb_index = (uint32_t)(y + row) * fb_width + (uint32_t)(x + col);
                if (line_byte & (1u << (7u - bit))) {
#if AkieGUI_LCD_BPP == 32 && AKIEGUI_ENABLE_BLEND
                    fb32[fb_index] = alpha_blend(fb32[fb_index], color);
#else
                    fb32[fb_index] = color;
#endif
                } else if (!transparent) {
#if AkieGUI_LCD_BPP == 32 && AKIEGUI_ENABLE_BLEND
                    fb32[fb_index] = alpha_blend(fb32[fb_index], bg_color);
#else
                    fb32[fb_index] = bg_color;
#endif
                }
            }
        }
    }
#endif
}

/**
  * @brief	字符串绘制
  *	@param	x: 字符坐标 X
  *	@param	y: 字符坐标 Y
  * @param  str: 字符串
  *	@param	color: 字符颜色
  *	@param	bg_color: 背景颜色
  * @param  transparent: 背景是否透明
  * @param  font: 使用的字体
*/
void akiegui_draw_string(
    void *fb,
    uint16_t x, uint16_t y,
    const char *str,
    akiegui_color_t color,
    akiegui_color_t bg_color,
    uint8_t transparent,
    pFONT *font
) {
    uint32_t cur_x = x;

    if (fb == NULL || str == NULL || font == NULL || font->Width == 0u) return;
    if (x >= g_akiegui.fb_width || y >= g_akiegui.fb_height) return;

    while (*str != '\0' && cur_x < g_akiegui.fb_width) {
        akiegui_draw_char(fb, (uint16_t)cur_x, y, *str, color, bg_color, transparent, font);
        cur_x += font->Width;
        str++;
    }
}

/**
  * @brief	中英混排字符串绘制
  *	@param	x: 字符坐标 X
  *	@param	y: 字符坐标 Y
  * @param  str: 字符串
  *	@param	color: 字符颜色
  *	@param	bg_color: 背景颜色
  * @param  transparent: 背景是否透明
  * @param  chinese_font: 使用的中文字体
  * @param  ascii_font: 使用的英文字体
*/
void akiegui_draw_chinese_string(
    void *fb,
    uint16_t x, uint16_t y,
    const char *str,
    akiegui_color_t color,
    akiegui_color_t bg_color,
    uint8_t transparent,
    pFONT *chinese_font,
    pFONT *ascii_font
) {
    uint32_t cur_x = x;

    if (fb == NULL || str == NULL || chinese_font == NULL || ascii_font == NULL) return;
    if (chinese_font->Width == 0u || ascii_font->Width == 0u) return;
    if (x >= g_akiegui.fb_width || y >= g_akiegui.fb_height) return;

    while (*str != '\0' && cur_x < g_akiegui.fb_width) {
        if ((uint8_t)*str >= 0xA1u && (uint8_t)*str <= 0xF7u) {
            if (*(str + 1) == '\0') break;
            akiegui_draw_chinese_char(fb, (uint16_t)cur_x, y, str,
                                      color, bg_color, transparent, chinese_font);
            cur_x += chinese_font->Width;
            str += 2;
        } else if (*str >= 0x20 && *str <= 0x7E) {
            akiegui_draw_char(fb, (uint16_t)cur_x, y, *str,
                              color, bg_color, transparent, ascii_font);
            cur_x += ascii_font->Width;
            str++;
        } else {
            str++;
        }
    }
}

/* 计算字符串宽度 */
uint16_t akiegui_text_width(const char *str, pFONT *font) {
    if (!str || !font) return 0;
    return (uint16_t)(strlen(str) * font->Width);
}

/* 在 max_width 内生成 ASCII 省略号文本，返回实际宽度；0 表示连 "..." 都放不下 */
uint16_t akiegui_text_ellipsis(char *dst, uint16_t dst_size,
                               const char *src, uint16_t max_width, pFONT *font) {
    if (!dst || dst_size < 5 || !src || !font || font->Width == 0) return 0;

    const uint16_t len = (uint16_t)strlen(src);
    const uint32_t full_w = (uint32_t)len * font->Width;

    if (full_w <= max_width) {
        uint16_t n = len;
        if (n > dst_size - 1) n = dst_size - 1;
        memcpy(dst, src, n);
        dst[n] = '\0';
        return (uint16_t)((uint32_t)n * font->Width);
    }

    const uint16_t ell_w = (uint16_t)(3u * font->Width);
    if (max_width < ell_w) {
        dst[0] = '\0';
        return 0;
    }

    uint16_t n = (uint16_t)((max_width - ell_w) / font->Width);
    if (n > len) n = len;
    if (n > dst_size - 4) n = dst_size - 4;

    memcpy(dst, src, n);
    dst[n] = '.';
    dst[n + 1] = '.';
    dst[n + 2] = '.';
    dst[n + 3] = '\0';

    return (uint16_t)((uint32_t)(n + 3u) * font->Width);
}

/* 中英混排的实际像素宽度 */
uint16_t akiegui_text_width_mixed(const char *str, pFONT *chinese_font, pFONT *ascii_font) {
    if (!str) return 0;

    uint32_t w = 0;
    while (*str) {
        if ((uint8_t)*str >= 0xA1u && (uint8_t)*str <= 0xF7u && str[1] != '\0') {
            if (chinese_font) w += chinese_font->Width;
            str += 2;
        } else {
            if (ascii_font) w += ascii_font->Width;
            str++;
        }
        if (w > 0xFFFFu) return 0xFFFFu;
    }
    return (uint16_t)w;
}

/* 中英混排的省略号版本 */
uint16_t akiegui_text_ellipsis_mixed(char *dst, uint16_t dst_size,
                                     const char *src, uint16_t max_width,
                                     pFONT *chinese_font, pFONT *ascii_font) {
    if (!dst || dst_size < 5 || !src || !chinese_font || !ascii_font) return 0;

    const uint16_t full_w = akiegui_text_width_mixed(src, chinese_font, ascii_font);
    if (full_w <= max_width) {
        size_t len = strlen(src);
        if (len > (size_t)(dst_size - 1)) len = dst_size - 1;
        memcpy(dst, src, len);
        dst[len] = '\0';
        return full_w;
    }

    const uint16_t ell_w = (uint16_t)(3u * ascii_font->Width);
    if (max_width < ell_w) {
        dst[0] = '\0';
        return 0;
    }

    const uint16_t avail = (uint16_t)(max_width - ell_w);
    uint16_t used = 0;
    uint16_t out = 0;
    const char *p = src;

    while (*p) {
        uint16_t cw;
        uint8_t bytes;

        if ((uint8_t)*p >= 0xA1u && (uint8_t)*p <= 0xF7u && p[1] != '\0') {
            cw = chinese_font->Width;
            bytes = 2;
        } else {
            cw = ascii_font->Width;
            bytes = 1;
        }

        if ((uint32_t)used + cw > avail) break;
        if ((uint32_t)out + bytes + 4u > dst_size) break;

        memcpy(dst + out, p, bytes);
        out = (uint16_t)(out + bytes);
        used = (uint16_t)(used + cw);
        p += bytes;
    }

    dst[out] = '.';
    dst[out + 1] = '.';
    dst[out + 2] = '.';
    dst[out + 3] = '\0';

    return (uint16_t)((uint32_t)used + ell_w);
}
