/* ============= akiegui_table.c ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 轻量数据表格控件实现
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#include "akiegui_table.h"
#include "akiegui_draw.h"
#include "akiegui_error.h"
#include <string.h>

#ifndef AKIEGUI_MAX_TABLES
#define AKIEGUI_MAX_TABLES 4
#endif

typedef struct {
    uint8_t         rows;
    uint8_t         cols;
    uint8_t         has_custom_cols;
    uint16_t        col_widths[AKIEGUI_TABLE_MAX_COLS];
    akiegui_color_t header_bg;
    akiegui_color_t header_fg;
    char            cells[AKIEGUI_TABLE_MAX_ROWS][AKIEGUI_TABLE_MAX_COLS][AKIEGUI_TABLE_CELL_LEN];
} Table_Private;

static struct {
    AkieGUI_Widget_T widget;
    Table_Private    priv;
} g_tables[AKIEGUI_MAX_TABLES];

static uint8_t g_table_count = 0;

/* 计算第 col 列相对于表格左边的起点与宽度 */
static void prv_table_col_span(const AkieGUI_Widget_T *w, const Table_Private *priv,
                               uint8_t col, uint16_t *out_rx, uint16_t *out_cw) {
    uint32_t rx = 0u;
    uint32_t cw = 0u;

    if (priv->has_custom_cols) {
        for (uint8_t c = 0u; c < col; c++) {
            rx += priv->col_widths[c];
        }
        if (col + 1u == priv->cols && rx < w->w) {
            cw = (uint32_t)w->w - rx; /* 最后一列吃掉余数 */
        } else {
            cw = priv->col_widths[col];
        }
    } else {
        uint32_t base_w = (priv->cols > 0u) ? ((uint32_t)w->w / priv->cols) : 0u;
        rx = base_w * col;
        cw = (col + 1u == priv->cols && rx < w->w) ? ((uint32_t)w->w - rx) : base_w;
    }

    if (rx >= w->w) {
        *out_rx = w->w;
        *out_cw = 0u;
        return;
    }
    if (rx + cw > w->w) {
        cw = (uint32_t)w->w - rx;
    }
    *out_rx = (uint16_t)rx;
    *out_cw = (uint16_t)cw;
}

/* 计算第 row 行相对于表格顶部的起点与高度 */
static void prv_table_row_span(const AkieGUI_Widget_T *w, const Table_Private *priv,
                               uint8_t row, uint16_t *out_ry, uint16_t *out_rh) {
    uint32_t base_h = (priv->rows > 0u) ? ((uint32_t)w->h / priv->rows) : 0u;
    uint32_t ry = base_h * row;
    uint32_t rh = (row + 1u == priv->rows && ry < w->h) ? ((uint32_t)w->h - ry) : base_h;

    if (ry >= w->h) {
        *out_ry = w->h;
        *out_rh = 0u;
        return;
    }
    if (ry + rh > w->h) {
        rh = (uint32_t)w->h - ry;
    }
    *out_ry = (uint16_t)ry;
    *out_rh = (uint16_t)rh;
}

static void prv_table_draw(AkieGUI_Widget_T *widget, void *fb) {
    Table_Private *priv = (Table_Private *)widget->priv;
    pFONT *font = (pFONT *)widget->font;
    uint16_t header_ry, header_rh;

    if (widget->w == 0u || widget->h == 0u || priv->rows == 0u || priv->cols == 0u) {
        widget->dirty = 0u;
        return;
    }

    /* 1. 整体背景与表头底色 */
    akiegui_draw_rect(fb, widget->x, widget->y, widget->w, widget->h, widget->back_color);
    prv_table_row_span(widget, priv, 0u, &header_ry, &header_rh);
    if (header_rh > 0u) {
        akiegui_draw_rect(fb, widget->x, widget->y, widget->w, header_rh, priv->header_bg);
    }

    /* 2. 内部网格线 */
    for (uint8_t r = 1u; r < priv->rows; r++) {
        uint16_t ry, rh;
        prv_table_row_span(widget, priv, r, &ry, &rh);
        if (ry < widget->h) {
            akiegui_draw_rect(fb, widget->x, (uint16_t)(widget->y + ry),
                              widget->w, 1u, widget->border_color);
        }
    }
    for (uint8_t c = 1u; c < priv->cols; c++) {
        uint16_t rx, cw;
        prv_table_col_span(widget, priv, c, &rx, &cw);
        if (rx < widget->w) {
            akiegui_draw_rect(fb, (uint16_t)(widget->x + rx), widget->y,
                              1u, widget->h, widget->border_color);
        }
    }

    /* 3. 外边框 */
    akiegui_draw_border(fb, widget->x, widget->y, widget->w, widget->h,
                        widget->border_width, widget->border_color);

    /* 4. 单元格文字（左对齐 + 4px 内边距，超宽自动省略号） */
    if (font != NULL) {
        for (uint8_t r = 0u; r < priv->rows; r++) {
            uint16_t ry, rh;
            akiegui_color_t fg = (r == 0u) ? priv->header_fg : widget->forg_color;
            akiegui_color_t bg = (r == 0u) ? priv->header_bg : widget->back_color;

            prv_table_row_span(widget, priv, r, &ry, &rh);
            if (rh < font->Height) continue;

            for (uint8_t c = 0u; c < priv->cols; c++) {
                const char *raw = priv->cells[r][c];
                uint16_t rx, cw;
                uint16_t pad = 4u;

                if (raw[0] == '\0') continue;
                prv_table_col_span(widget, priv, c, &rx, &cw);
                if (cw <= pad * 2u) continue;
                akiegui_draw_string_ellipsis(fb,
                                             (uint16_t)(widget->x + rx + pad),
                                             (uint16_t)(widget->y + ry + (rh - font->Height) / 2u),
                                             (uint16_t)(cw - pad * 2u), 0u, raw,
                                             fg, bg, 1u, font);
            }
        }
    }

    widget->dirty = 0u;
}

AkieGUI_Widget_T* AkieGUI_Table_Create(
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    uint8_t  rows,
    uint8_t  cols,
    uint32_t text_color,
    uint32_t bg_color,
    uint32_t grid_color,
    pFONT   *font
) {
    AkieGUI_Widget_T *widget;
    Table_Private *priv;

    if (g_table_count >= AKIEGUI_MAX_TABLES ||
        rows == 0u || rows > AKIEGUI_TABLE_MAX_ROWS ||
        cols == 0u || cols > AKIEGUI_TABLE_MAX_COLS) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return NULL;
    }

    widget = &g_tables[g_table_count].widget;
    priv = &g_tables[g_table_count].priv;
    memset(widget, 0, sizeof(*widget));
    memset(priv, 0, sizeof(*priv));

    priv->rows = rows;
    priv->cols = cols;
    priv->header_bg = akiegui_argb888_to_native(0xFF1C2B3A);
    priv->header_fg = akiegui_argb888_to_native(0xFF81D4FA);

    widget->type = AKIEGUI_WIDGET_TABLE;
    widget->x = x;
    widget->y = y;
    widget->w = w;
    widget->h = h;
    widget->z_order = AKIEGUI_LAYER_DEFAULT;
    widget->state = AKIEGUI_STATE_VISIBLE | AKIEGUI_STATE_ENABLED;
    widget->forg_color = akiegui_argb888_to_native(text_color);
    widget->back_color = akiegui_argb888_to_native(bg_color);
    widget->border_color = akiegui_argb888_to_native(grid_color);
    widget->border_width = 1u;
    widget->font = font;
    widget->dirty = 1u;
    widget->draw = prv_table_draw;
    widget->priv = priv;

    g_table_count++;
    return widget;
}

void AkieGUI_Table_SetHeaderStyle(
    AkieGUI_Widget_T *table,
    uint32_t header_text_color,
    uint32_t header_bg
) {
    Table_Private *priv;
    if (!table || table->type != AKIEGUI_WIDGET_TABLE) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    priv = (Table_Private *)table->priv;
    priv->header_fg = akiegui_argb888_to_native(header_text_color);
    priv->header_bg = akiegui_argb888_to_native(header_bg);
    AkieGUI_Widget_MarkDirty(table);
}

void AkieGUI_Table_SetColWidths(
    AkieGUI_Widget_T *table,
    const uint16_t *widths,
    uint8_t count
) {
    Table_Private *priv;
    if (!table || table->type != AKIEGUI_WIDGET_TABLE) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    priv = (Table_Private *)table->priv;
    if (widths == NULL || count < priv->cols) {
        priv->has_custom_cols = 0u;
    } else {
        uint8_t valid = 1u;
        for (uint8_t i = 0u; i < priv->cols; i++) {
            if (widths[i] == 0u) {
                valid = 0u;
                break;
            }
        }
        if (!valid) {
            priv->has_custom_cols = 0u;
        } else {
            for (uint8_t i = 0u; i < priv->cols; i++) {
                priv->col_widths[i] = widths[i];
            }
            priv->has_custom_cols = 1u;
        }
    }
    AkieGUI_Widget_MarkDirty(table);
}

void AkieGUI_Table_SetCell(
    AkieGUI_Widget_T *table,
    uint8_t row,
    uint8_t col,
    const char *text
) {
    Table_Private *priv;
    char next_buf[AKIEGUI_TABLE_CELL_LEN];
    uint16_t rx, cw, ry, rh;

    if (!table || table->type != AKIEGUI_WIDGET_TABLE) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    priv = (Table_Private *)table->priv;
    if (row >= priv->rows || col >= priv->cols) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    if (text != NULL) {
        strncpy(next_buf, text, sizeof(next_buf) - 1u);
        next_buf[sizeof(next_buf) - 1u] = '\0';
    } else {
        next_buf[0] = '\0';
    }

    /* 内容无变化直接早退，避免高频监控表无效刷新 */
    if (strcmp(priv->cells[row][col], next_buf) == 0) {
        return;
    }

    memcpy(priv->cells[row][col], next_buf, sizeof(next_buf));

    /* 表格隐藏时仅更新数据不污染脏区；单元格不可见亦不标脏 */
    if (!(table->state & AKIEGUI_STATE_VISIBLE)) return;

    prv_table_col_span(table, priv, col, &rx, &cw);
    prv_table_row_span(table, priv, row, &ry, &rh);
    if (cw > 0u && rh > 0u) {
        AkieGUI_Widget_MarkRegionDirty((uint16_t)(table->x + rx),
                                       (uint16_t)(table->y + ry), cw, rh);
    }
}

void AkieGUI_Table_DeInit(void) {
    g_table_count = 0u;
}
