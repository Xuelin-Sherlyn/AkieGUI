/* ============= akiegui_canvas.c ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 2D 自定义绘图画布与实时曲线辅助实现
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#include "akiegui_canvas.h"
#include "akiegui_draw.h"
#include "akiegui_touch.h"
#include "akiegui_error.h"
#include <string.h>

#ifndef AKIEGUI_MAX_CANVASES
#define AKIEGUI_MAX_CANVASES 8
#endif

typedef struct {
    AkieGUI_CanvasDraw_Fn  on_draw;
    AkieGUI_CanvasTouch_Fn on_touch;
    uint8_t                transparent;
} Canvas_Private;

static struct {
    AkieGUI_Widget_T widget;
    Canvas_Private   priv;
} g_canvases[AKIEGUI_MAX_CANVASES];

static uint8_t g_canvas_count = 0;

static void prv_canvas_on_click(AkieGUI_Widget_T *widget) {
    Canvas_Private *priv;
    uint16_t tx = 0, ty = 0;
    uint8_t pressed = 0;

    if (!widget || widget->type != AKIEGUI_WIDGET_CANVAS) return;
    priv = (Canvas_Private *)widget->priv;
    if (priv->on_touch == NULL) return;

    akiegui_touch_read(&tx, &ty, &pressed);
    if (tx >= widget->x && tx < (uint32_t)widget->x + widget->w &&
        ty >= widget->y && ty < (uint32_t)widget->y + widget->h) {
        priv->on_touch(widget, (uint16_t)(tx - widget->x), (uint16_t)(ty - widget->y));
    }
}

static void prv_canvas_draw(AkieGUI_Widget_T *widget, void *fb) {
    Canvas_Private *priv = (Canvas_Private *)widget->priv;
    uint16_t bw = widget->border_width;

    if (fb == NULL) return;

    if (!priv->transparent) {
        akiegui_draw_rect(fb, widget->x, widget->y, widget->w, widget->h, widget->back_color);
    }
    akiegui_draw_border(fb, widget->x, widget->y, widget->w, widget->h,
                        widget->border_width, widget->border_color);

    if (priv->on_draw != NULL && widget->w > bw * 2u && widget->h > bw * 2u) {
        uint16_t saved_x0 = 0, saved_y0 = 0, saved_x1 = 0, saved_y1 = 0;
        int was_enabled = akiegui_draw_is_clip_enabled();

        if (akiegui_draw_get_clip(&saved_x0, &saved_y0, &saved_x1, &saved_y1)) {
            uint32_t ix0 = (uint32_t)widget->x + bw;
            uint32_t iy0 = (uint32_t)widget->y + bw;
            uint32_t ix1 = (uint32_t)widget->x + widget->w - bw;
            uint32_t iy1 = (uint32_t)widget->y + widget->h - bw;
            uint32_t cx0 = (ix0 > saved_x0) ? ix0 : saved_x0;
            uint32_t cy0 = (iy0 > saved_y0) ? iy0 : saved_y0;
            uint32_t cx1 = (ix1 < saved_x1) ? ix1 : saved_x1;
            uint32_t cy1 = (iy1 < saved_y1) ? iy1 : saved_y1;

            if (cx1 > cx0 && cy1 > cy0) {
                akiegui_draw_set_clip((uint16_t)cx0, (uint16_t)cy0,
                                      (uint16_t)(cx1 - cx0), (uint16_t)(cy1 - cy0));
                priv->on_draw(widget, fb,
                              (uint16_t)ix0, (uint16_t)iy0,
                              (uint16_t)(ix1 - ix0), (uint16_t)(iy1 - iy0));

                /* 精确恢复调用前的裁剪状态，避免泄漏 enabled=1 */
                if (was_enabled) {
                    akiegui_draw_set_clip(saved_x0, saved_y0,
                                          (uint16_t)(saved_x1 - saved_x0),
                                          (uint16_t)(saved_y1 - saved_y0));
                } else {
                    akiegui_draw_reset_clip();
                }
            }
        }
    }

    widget->dirty = 0u;
}

AkieGUI_Widget_T* AkieGUI_Canvas_Create(
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    uint32_t bg_color,
    uint32_t border_color,
    AkieGUI_CanvasDraw_Fn on_draw
) {
    AkieGUI_Widget_T *widget;
    Canvas_Private *priv;

    if (g_canvas_count >= AKIEGUI_MAX_CANVASES) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return NULL;
    }

    widget = &g_canvases[g_canvas_count].widget;
    priv = &g_canvases[g_canvas_count].priv;
    memset(widget, 0, sizeof(*widget));
    memset(priv, 0, sizeof(*priv));

    priv->on_draw = on_draw;
    priv->transparent = ((bg_color >> 24) == 0u) ? 1u : 0u;

    widget->type = AKIEGUI_WIDGET_CANVAS;
    widget->x = x;
    widget->y = y;
    widget->w = w;
    widget->h = h;
    widget->z_order = AKIEGUI_LAYER_DEFAULT;
    widget->state = AKIEGUI_STATE_VISIBLE | AKIEGUI_STATE_ENABLED;
    widget->back_color = akiegui_argb888_to_native(bg_color);
    widget->border_color = akiegui_argb888_to_native(border_color);
    widget->border_width = ((border_color >> 24) != 0u) ? 1u : 0u;
    widget->dirty = 1u;
    widget->draw = prv_canvas_draw;
    widget->priv = priv;

    g_canvas_count++;
    return widget;
}

void AkieGUI_Canvas_SetOnTouch(
    AkieGUI_Widget_T *canvas,
    AkieGUI_CanvasTouch_Fn on_touch
) {
    Canvas_Private *priv;
    if (!canvas || canvas->type != AKIEGUI_WIDGET_CANVAS) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    priv = (Canvas_Private *)canvas->priv;
    priv->on_touch = on_touch;
    canvas->on_click = (on_touch != NULL) ? prv_canvas_on_click : NULL;
}

void AkieGUI_Canvas_DrawSeries(
    void *fb,
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    const int32_t *samples,
    uint16_t count,
    int32_t y_min,
    int32_t y_max,
    uint32_t color,
    uint8_t dashed
) {
    akiegui_color_t native_color;
    int64_t range;
    int32_t prev_px = 0, prev_py = 0;

    if (fb == NULL || samples == NULL || count < 2u || w < 2u || h < 2u) return;
    if (y_max <= y_min) return;

    native_color = akiegui_argb888_to_native(color);
    range = (int64_t)y_max - (int64_t)y_min;

    for (uint16_t i = 0u; i < count; i++) {
        int64_t v = samples[i];
        int32_t px, py;

        if (v < y_min) v = y_min;
        if (v > y_max) v = y_max;

        px = (int32_t)x + (int32_t)(((uint32_t)i * (uint32_t)(w - 1u)) / (uint32_t)(count - 1u));
        if (range <= 0xFFFF) {
            /* 常见范围走 32 位运算，避免 Cortex-M0 触发 64 位除法 */
            uint32_t dv = (uint32_t)(v - (int64_t)y_min);
            py = (int32_t)y + (int32_t)(h - 1u) - (int32_t)((dv * (uint32_t)(h - 1u)) / (uint32_t)range);
        } else {
            py = (int32_t)y + (int32_t)(h - 1u) -
                 (int32_t)(((v - (int64_t)y_min) * (int64_t)(h - 1u)) / range);
        }

        if (i > 0u) {
            akiegui_draw_line(fb, prev_px, prev_py, px, py, native_color, dashed);
        }
        prev_px = px;
        prev_py = py;
    }
}

void AkieGUI_Canvas_DeInit(void) {
    g_canvas_count = 0u;
}
