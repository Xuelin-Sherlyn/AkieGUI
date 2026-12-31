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

/* 全局绘制裁剪区（默认关闭，使用整个帧缓冲） */
static struct {
    uint8_t  enabled;
    uint16_t x0, y0;
    uint16_t x1, y1;
} g_draw_clip;

void akiegui_draw_set_clip(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    uint32_t x1 = (uint32_t)x + w;
    uint32_t y1 = (uint32_t)y + h;

    if (x1 > 0xFFFFu) x1 = 0xFFFFu;
    if (y1 > 0xFFFFu) y1 = 0xFFFFu;

    g_draw_clip.enabled = 1u;
    g_draw_clip.x0 = x;
    g_draw_clip.y0 = y;
    g_draw_clip.x1 = (uint16_t)x1;
    g_draw_clip.y1 = (uint16_t)y1;
}

void akiegui_draw_reset_clip(void) {
    g_draw_clip.enabled = 0u;
}

int akiegui_draw_is_clip_enabled(void) {
    return g_draw_clip.enabled ? 1 : 0;
}

int akiegui_draw_get_clip(uint16_t *x0, uint16_t *y0, uint16_t *x1, uint16_t *y1) {
    uint32_t cx0 = 0u;
    uint32_t cy0 = 0u;
    uint32_t cx1 = g_akiegui.fb_width;
    uint32_t cy1 = g_akiegui.fb_height;

    if (cx1 == 0u || cy1 == 0u) return 0;

    if (g_draw_clip.enabled) {
        if (g_draw_clip.x0 > cx0) cx0 = g_draw_clip.x0;
        if (g_draw_clip.y0 > cy0) cy0 = g_draw_clip.y0;
        if (g_draw_clip.x1 < cx1) cx1 = g_draw_clip.x1;
        if (g_draw_clip.y1 < cy1) cy1 = g_draw_clip.y1;
    }

    if (cx1 <= cx0 || cy1 <= cy0) return 0;

    if (x0) *x0 = (uint16_t)cx0;
    if (y0) *y0 = (uint16_t)cy0;
    if (x1) *x1 = (uint16_t)cx1;
    if (y1) *y1 = (uint16_t)cy1;
    return 1;
}

/* 把矩形裁剪到当前有效裁剪区（帧缓冲 ∩ clip）；返回 1 表示仍有可见像素。 */
static int akiegui_clip_rect(uint16_t *x, uint16_t *y, uint16_t *w, uint16_t *h) {
    uint16_t clip_x0, clip_y0, clip_x1, clip_y1;
    uint32_t x0, y0, x1, y1;

    if (x == NULL || y == NULL || w == NULL || h == NULL) return 0;
    if (*w == 0u || *h == 0u) return 0;
    if (!akiegui_draw_get_clip(&clip_x0, &clip_y0, &clip_x1, &clip_y1)) return 0;

    x0 = *x;
    y0 = *y;
    x1 = x0 + *w;
    y1 = y0 + *h;

    if (x0 < clip_x0) x0 = clip_x0;
    if (y0 < clip_y0) y0 = clip_y0;
    if (x1 > clip_x1) x1 = clip_x1;
    if (y1 > clip_y1) y1 = clip_y1;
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

    for (row = 0; row < ch; row++) {
        uint32_t row_base = (uint32_t)(cy + row) * fb_width + cx;
        for (col = 0; col < cw; col++) {
            akiegui_fb_put_pixel(fb, row_base + col, color);
        }
    }
}

/* 内部辅助：按已获取的裁剪区写入单个像素 */
static inline void prv_put_pixel_clipped(
    void *fb,
    int32_t x, int32_t y,
    uint16_t cx0, uint16_t cy0,
    uint16_t cx1, uint16_t cy1,
    akiegui_color_t color
) {
    if (x < (int32_t)cx0 || x >= (int32_t)cx1) return;
    if (y < (int32_t)cy0 || y >= (int32_t)cy1) return;
    akiegui_fb_put_pixel(fb, (uint32_t)y * g_akiegui.fb_width + (uint32_t)x, color);
}

/* 内部辅助：按已获取的裁剪区绘制水平扫描线 [x0, x1]（含两端） */
static void prv_draw_hline_clipped(
    void *fb,
    int32_t x0, int32_t x1, int32_t y,
    uint16_t cx0, uint16_t cy0,
    uint16_t cx1, uint16_t cy1,
    akiegui_color_t color
) {
    uint32_t row_base;
    int32_t x;

    if (y < (int32_t)cy0 || y >= (int32_t)cy1) return;
    if (x0 > x1) {
        int32_t tmp = x0;
        x0 = x1;
        x1 = tmp;
    }
    if (x1 < (int32_t)cx0 || x0 >= (int32_t)cx1) return;
    if (x0 < (int32_t)cx0) x0 = (int32_t)cx0;
    if (x1 >= (int32_t)cx1) x1 = (int32_t)cx1 - 1;

    row_base = (uint32_t)y * g_akiegui.fb_width;
    for (x = x0; x <= x1; x++) {
        akiegui_fb_put_pixel(fb, row_base + (uint32_t)x, color);
    }
}

void akiegui_draw_pixel(
    void *fb,
    int32_t x, int32_t y,
    akiegui_color_t color
) {
    uint16_t cx0, cy0, cx1, cy1;
    if (fb == NULL) return;
    if (!akiegui_draw_get_clip(&cx0, &cy0, &cx1, &cy1)) return;
    prv_put_pixel_clipped(fb, x, y, cx0, cy0, cx1, cy1, color);
}

void akiegui_draw_line(
    void *fb,
    int32_t x0, int32_t y0,
    int32_t x1, int32_t y1,
    akiegui_color_t color,
    uint8_t dashed
) {
    uint16_t cx0, cy0, cx1, cy1;
    int64_t dx, dy, err;
    int32_t sx, sy;
    uint32_t step = 0u;

    if (fb == NULL) return;
    if (!akiegui_draw_get_clip(&cx0, &cy0, &cx1, &cy1)) return;

    /* 包围盒快速拒绝（大幅减少低配 MCU 局部刷新空跑） */
    if ((x0 < (int32_t)cx0 && x1 < (int32_t)cx0) ||
        (x0 >= (int32_t)cx1 && x1 >= (int32_t)cx1) ||
        (y0 < (int32_t)cy0 && y1 < (int32_t)cy0) ||
        (y0 >= (int32_t)cy1 && y1 >= (int32_t)cy1)) {
        return;
    }

    /* 水平 / 垂直实线快速路径（避免 64 位 Bresenham 迭代） */
    if (!dashed && y0 == y1) {
        prv_draw_hline_clipped(fb, x0, x1, y0, cx0, cy0, cx1, cy1, color);
        return;
    }
    if (!dashed && x0 == x1) {
        int32_t ya = (y0 < y1) ? y0 : y1;
        int32_t yb = (y0 < y1) ? y1 : y0;
        if (x0 < (int32_t)cx0 || x0 >= (int32_t)cx1) return;
        if (ya < (int32_t)cy0) ya = (int32_t)cy0;
        if (yb >= (int32_t)cy1) yb = (int32_t)cy1 - 1;
        for (int32_t yy = ya; yy <= yb; yy++) {
            akiegui_fb_put_pixel(fb, (uint32_t)yy * g_akiegui.fb_width + (uint32_t)x0, color);
        }
        return;
    }

    dx = (x1 >= x0) ? ((int64_t)x1 - x0) : ((int64_t)x0 - x1);
    dy = (y1 >= y0) ? ((int64_t)y1 - y0) : ((int64_t)y0 - y1);
    sx = (x0 < x1) ? 1 : -1;
    sy = (y0 < y1) ? 1 : -1;
    err = dx - dy;

    while (1) {
        if (!dashed || ((step & 4u) == 0u)) {
            prv_put_pixel_clipped(fb, x0, y0, cx0, cy0, cx1, cy1, color);
        }
        if (x0 == x1 && y0 == y1) break;
        {
            int64_t e2 = err * 2;
            if (e2 > -dy) {
                err -= dy;
                x0 += sx;
            }
            if (e2 < dx) {
                err += dx;
                y0 += sy;
            }
        }
        step++;
    }
}

void akiegui_draw_circle(
    void *fb,
    int32_t cx, int32_t cy,
    uint16_t radius,
    akiegui_color_t color,
    uint8_t filled
) {
    uint16_t cx0, cy0, cx1, cy1;
    int32_t x, y, err;

    if (fb == NULL) return;
    if (!akiegui_draw_get_clip(&cx0, &cy0, &cx1, &cy1)) return;

    /* 包围盒快速拒绝 */
    if ((int64_t)cx + radius < (int64_t)cx0 ||
        (int64_t)cx - radius >= (int64_t)cx1 ||
        (int64_t)cy + radius < (int64_t)cy0 ||
        (int64_t)cy - radius >= (int64_t)cy1) {
        return;
    }

    if (radius == 0u) {
        prv_put_pixel_clipped(fb, cx, cy, cx0, cy0, cx1, cy1, color);
        return;
    }

    x = (int32_t)radius;
    y = 0;
    err = 1 - x;

    while (x >= y) {
        if (filled) {
            prv_draw_hline_clipped(fb, cx - x, cx + x, cy + y, cx0, cy0, cx1, cy1, color);
            if (y != 0) {
                prv_draw_hline_clipped(fb, cx - x, cx + x, cy - y, cx0, cy0, cx1, cy1, color);
            }
            /* 仅在 x 即将变化（err >= 0）时画 cy ± x，避免重复绘制同一扫描线 */
            if (err >= 0 && x != y) {
                prv_draw_hline_clipped(fb, cx - y, cx + y, cy + x, cx0, cy0, cx1, cy1, color);
                prv_draw_hline_clipped(fb, cx - y, cx + y, cy - x, cx0, cy0, cx1, cy1, color);
            }
        } else {
            /* 空心圆去重（y==0 与 x==y 不重复写点，避免 32bpp 半透明叠色） */
            prv_put_pixel_clipped(fb, cx + x, cy + y, cx0, cy0, cx1, cy1, color);
            prv_put_pixel_clipped(fb, cx - x, cy + y, cx0, cy0, cx1, cy1, color);
            if (y != 0) {
                prv_put_pixel_clipped(fb, cx + x, cy - y, cx0, cy0, cx1, cy1, color);
                prv_put_pixel_clipped(fb, cx - x, cy - y, cx0, cy0, cx1, cy1, color);
            }
            if (x != y) {
                prv_put_pixel_clipped(fb, cx + y, cy + x, cx0, cy0, cx1, cy1, color);
                prv_put_pixel_clipped(fb, cx + y, cy - x, cx0, cy0, cx1, cy1, color);
                if (y != 0) {
                    prv_put_pixel_clipped(fb, cx - y, cy + x, cx0, cy0, cx1, cy1, color);
                    prv_put_pixel_clipped(fb, cx - y, cy - x, cx0, cy0, cx1, cy1, color);
                }
            }
        }

        y++;
        if (err < 0) {
            err += 2 * y + 1;
        } else {
            x--;
            err += 2 * (y - x) + 1;
        }
    }
}

/* 公共字模位图渲染：按当前裁剪区把 1bpp 字模写入帧缓冲 */
static void prv_draw_glyph_bitmap(
    void *fb,
    uint16_t x, uint16_t y,
    const uint8_t *bitmap,
    uint16_t glyph_w, uint16_t glyph_h,
    akiegui_color_t color,
    akiegui_color_t bg_color,
    uint8_t transparent
) {
    uint32_t fb_width = g_akiegui.fb_width;
    uint16_t clip_x0, clip_y0, clip_x1, clip_y1;
    uint16_t row_start, row_end, col_start, col_end;
    uint16_t bytes_per_row;
    uint16_t row, byte_idx, bit;

    if (!akiegui_draw_get_clip(&clip_x0, &clip_y0, &clip_x1, &clip_y1)) return;
    if (x >= clip_x1 || y >= clip_y1) return;
    if ((uint32_t)x + glyph_w <= clip_x0 || (uint32_t)y + glyph_h <= clip_y0) return;

    row_start = (y < clip_y0) ? (uint16_t)(clip_y0 - y) : 0u;
    col_start = (x < clip_x0) ? (uint16_t)(clip_x0 - x) : 0u;
    row_end = ((uint32_t)y + glyph_h > clip_y1) ? (uint16_t)(clip_y1 - y) : glyph_h;
    col_end = ((uint32_t)x + glyph_w > clip_x1) ? (uint16_t)(clip_x1 - x) : glyph_w;
    if (col_start >= col_end || row_start >= row_end) return;

    bytes_per_row = (uint16_t)((glyph_w + 7u) / 8u);

    for (row = row_start; row < row_end; row++) {
        for (byte_idx = (uint16_t)(col_start / 8u); byte_idx < bytes_per_row; byte_idx++) {
            uint8_t line_byte = bitmap[(uint32_t)row * bytes_per_row + byte_idx];
            uint16_t start_col = (uint16_t)(byte_idx * 8u);
            if (start_col >= col_end) break;

            for (bit = 0; bit < 8u; bit++) {
                uint16_t col = (uint16_t)(start_col + bit);
                uint32_t fb_index;
                if (col < col_start) continue;
                if (col >= col_end) break;
                fb_index = (uint32_t)(y + row) * fb_width + (uint32_t)(x + col);
                if (line_byte & (1u << (7u - bit))) {
                    akiegui_fb_put_pixel(fb, fb_index, color);
                } else if (!transparent) {
                    akiegui_fb_put_pixel(fb, fb_index, bg_color);
                }
            }
        }
    }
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
    uint32_t glyph_offset;

    if (fb == NULL || font == NULL || font->pTable == NULL) return;
    if (ch < 32 || ch > 126) return;
    if (font->Width == 0u || font->Height == 0u || font->Sizes == 0u) return;

    glyph_offset = (uint32_t)(uint16_t)(ch - 32) * font->Sizes;
    prv_draw_glyph_bitmap(fb, x, y, font->pTable + glyph_offset,
                          font->Width, font->Height, color, bg_color, transparent);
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
    uint16_t char_index = 0;
    uint16_t scan = 0;

    if (fb == NULL || ch == NULL || font == NULL || font->pTable == NULL) return;
    if (font->Width == 0u || font->Height == 0u || font->Sizes < 2u) return;
    if (font->Table_Rows < 2u) return;

    /* 在字库中线性查找 GB2312 编码。字库每个字形占两行（位图行 + 编码行），
     * 因此编码行索引为 scan+1，步进 2。读取前先做表尾检查。 */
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

    prv_draw_glyph_bitmap(fb, x, y, font->pTable + (uint32_t)char_index * font->Sizes,
                          font->Width, font->Height, color, bg_color, transparent);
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
    uint16_t cx0, cy0, cx1, cy1;

    if (fb == NULL || str == NULL || font == NULL || font->Width == 0u || font->Height == 0u) return;
    if (!akiegui_draw_get_clip(&cx0, &cy0, &cx1, &cy1)) return;
    if (x >= cx1 || y >= cy1 || (uint32_t)y + font->Height <= cy0) return;

    while (*str != '\0' && cur_x < cx1) {
        if (cur_x + font->Width > cx0) {
            akiegui_draw_char(fb, (uint16_t)cur_x, y, *str, color, bg_color, transparent, font);
        }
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
    uint16_t cx0, cy0, cx1, cy1;
    uint16_t max_h;

    if (fb == NULL || str == NULL || chinese_font == NULL || ascii_font == NULL) return;
    if (chinese_font->Width == 0u || ascii_font->Width == 0u) return;
    if (!akiegui_draw_get_clip(&cx0, &cy0, &cx1, &cy1)) return;
    max_h = (chinese_font->Height > ascii_font->Height) ? chinese_font->Height : ascii_font->Height;
    if (x >= cx1 || y >= cy1 || (uint32_t)y + max_h <= cy0) return;

    while (*str != '\0' && cur_x < cx1) {
        if ((uint8_t)*str >= 0xA1u && (uint8_t)*str <= 0xF7u) {
            if (*(str + 1) == '\0') break;
            if (cur_x + chinese_font->Width > cx0) {
                akiegui_draw_chinese_char(fb, (uint16_t)cur_x, y, str,
                                          color, bg_color, transparent, chinese_font);
            }
            cur_x += chinese_font->Width;
            str += 2;
        } else if (*str >= 0x20 && *str <= 0x7E) {
            if (cur_x + ascii_font->Width > cx0) {
                akiegui_draw_char(fb, (uint16_t)cur_x, y, *str,
                                  color, bg_color, transparent, ascii_font);
            }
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
) {
    char fitted[68];
    const char *text;
    uint16_t tw;
    uint16_t tx;

    if (fb == NULL || str == NULL || str[0] == '\0' || font == NULL || max_width == 0u) {
        return;
    }

    text = str;
    tw = akiegui_text_width(str, font);
    if (tw > max_width) {
        tw = akiegui_text_ellipsis(fitted, (uint16_t)sizeof(fitted), str, max_width, font);
        text = fitted;
    }
    if (tw == 0u) return;

    tx = (center && max_width > tw) ? (uint16_t)(x + (max_width - tw) / 2u) : x;
    akiegui_draw_string(fb, tx, y, text, color, bg_color, transparent, font);
}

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
) {
    char fitted[68];
    const char *text;
    uint16_t tw;
    uint16_t tx;

    if (fb == NULL || str == NULL || str[0] == '\0' ||
        chinese_font == NULL || ascii_font == NULL || max_width == 0u) {
        return;
    }

    text = str;
    tw = akiegui_text_width_mixed(str, chinese_font, ascii_font);
    if (tw > max_width) {
        tw = akiegui_text_ellipsis_mixed(fitted, (uint16_t)sizeof(fitted), str,
                                         max_width, chinese_font, ascii_font);
        text = fitted;
    }
    if (tw == 0u) return;

    tx = (center && max_width > tw) ? (uint16_t)(x + (max_width - tw) / 2u) : x;
    akiegui_draw_chinese_string(fb, tx, y, text, color, bg_color, transparent,
                                chinese_font, ascii_font);
}
