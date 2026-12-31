/* ============= akiegui_panel.c ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 面板/卡片容器控件实现
 * 通用样式（背景色、边框色、边框宽、标题色、字体）全部复用 AkieGUI_Widget_T。
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#include "akiegui_panel.h"
#include "akiegui_draw.h"
#include "akiegui_error.h"
#include <string.h>

#ifndef AKIEGUI_MAX_PANELS
#define AKIEGUI_MAX_PANELS 12
#endif

typedef struct {
    char    title[32];
    uint8_t transparent;
} Panel_Private;

static struct {
    AkieGUI_Widget_T widget;
    Panel_Private    priv;
} g_panels[AKIEGUI_MAX_PANELS];

static uint8_t g_panel_count = 0;

static void prv_panel_draw(AkieGUI_Widget_T *widget, void *fb) {
    Panel_Private *priv = (Panel_Private *)widget->priv;
    pFONT *font = (pFONT *)widget->font;

    if (!priv->transparent) {
        akiegui_draw_rect(fb, widget->x, widget->y, widget->w, widget->h, widget->back_color);
    }

    akiegui_draw_border(fb, widget->x, widget->y, widget->w, widget->h,
                        widget->border_width, widget->border_color);

    /* 可选标题与底部分隔线 */
    if (priv->title[0] != '\0' && font != NULL) {
        uint16_t pad_x = (uint16_t)(widget->border_width + 6u);
        uint16_t pad_y = (uint16_t)(widget->border_width + 4u);

        if (widget->w > pad_x * 2u && widget->h > pad_y + font->Height) {
            uint16_t max_w = (uint16_t)(widget->w - pad_x * 2u);
            akiegui_draw_string_ellipsis(fb,
                                         (uint16_t)(widget->x + pad_x),
                                         (uint16_t)(widget->y + pad_y),
                                         max_w, 0u, priv->title,
                                         widget->forg_color, widget->back_color, 1u, font);

            /* 标题下方 1px 分隔线（使用相对坐标避免 uint16_t 加法回绕） */
            {
                uint32_t rel_sep_y = (uint32_t)pad_y + font->Height + 3u;
                if (widget->border_width > 0u &&
                    (uint32_t)widget->border_width * 2u < widget->w &&
                    rel_sep_y + widget->border_width < widget->h) {
                    akiegui_draw_rect(fb,
                                      (uint16_t)(widget->x + widget->border_width),
                                      (uint16_t)(widget->y + rel_sep_y),
                                      (uint16_t)(widget->w - widget->border_width * 2u), 1u,
                                      widget->border_color);
                }
            }
        }
    }

    widget->dirty = 0u;
}

AkieGUI_Widget_T* AkieGUI_Panel_Create(
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    uint32_t bg_color,
    uint32_t border_color,
    uint8_t  border_width
) {
    AkieGUI_Widget_T *widget;
    Panel_Private *priv;

    if (g_panel_count >= AKIEGUI_MAX_PANELS) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return NULL;
    }

    widget = &g_panels[g_panel_count].widget;
    priv = &g_panels[g_panel_count].priv;
    memset(widget, 0, sizeof(*widget));
    memset(priv, 0, sizeof(*priv));

    priv->transparent = ((bg_color >> 24) == 0u) ? 1u : 0u;

    widget->type = AKIEGUI_WIDGET_PANEL;
    widget->x = x;
    widget->y = y;
    widget->w = w;
    widget->h = h;
    widget->z_order = AKIEGUI_LAYER_PANEL;
    widget->state = AKIEGUI_STATE_VISIBLE | AKIEGUI_STATE_ENABLED;
    widget->back_color = akiegui_argb888_to_native(bg_color);
    widget->border_color = akiegui_argb888_to_native(border_color);
    widget->border_width = border_width;
    widget->dirty = 1u;
    widget->draw = prv_panel_draw;
    widget->priv = priv;

    g_panel_count++;
    return widget;
}

void AkieGUI_Panel_SetTitle(
    AkieGUI_Widget_T *panel,
    const char *title,
    uint32_t text_color,
    pFONT *font
) {
    Panel_Private *priv;

    if (!panel || panel->type != AKIEGUI_WIDGET_PANEL) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    priv = (Panel_Private *)panel->priv;
    if (title != NULL) {
        strncpy(priv->title, title, sizeof(priv->title) - 1u);
        priv->title[sizeof(priv->title) - 1u] = '\0';
    } else {
        priv->title[0] = '\0';
    }

    panel->forg_color = akiegui_argb888_to_native(text_color);
    if (font != NULL) {
        panel->font = font;
    }
    AkieGUI_Widget_MarkDirty(panel);
}

void AkieGUI_Panel_SetColors(
    AkieGUI_Widget_T *panel,
    uint32_t bg_color,
    uint32_t border_color,
    uint8_t  border_width
) {
    Panel_Private *priv;

    if (!panel || panel->type != AKIEGUI_WIDGET_PANEL) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    priv = (Panel_Private *)panel->priv;
    priv->transparent = ((bg_color >> 24) == 0u) ? 1u : 0u;
    panel->back_color = akiegui_argb888_to_native(bg_color);
    panel->border_color = akiegui_argb888_to_native(border_color);
    panel->border_width = border_width;
    AkieGUI_Widget_MarkDirty(panel);
}

void AkieGUI_Panel_DeInit(void) {
    g_panel_count = 0u;
}
