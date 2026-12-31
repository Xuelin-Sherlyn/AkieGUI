/* ============= akiegui_badge.c ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 状态指示点 / 胶囊徽标控件实现
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#include "akiegui_badge.h"
#include "akiegui_draw.h"
#include "akiegui_error.h"
#include <string.h>

#ifndef AKIEGUI_MAX_BADGES
#define AKIEGUI_MAX_BADGES 12
#endif

typedef struct {
    char            text[24];
    akiegui_color_t dot_color;
    uint8_t         has_dot;
    uint8_t         transparent;
} Badge_Private;

static struct {
    AkieGUI_Widget_T widget;
    Badge_Private    priv;
} g_badges[AKIEGUI_MAX_BADGES];

static uint8_t g_badge_count = 0;

static void prv_badge_draw(AkieGUI_Widget_T *widget, void *fb) {
    Badge_Private *priv = (Badge_Private *)widget->priv;
    pFONT *font = (pFONT *)widget->font;

    if (!priv->transparent) {
        akiegui_draw_rect(fb, widget->x, widget->y, widget->w, widget->h, widget->back_color);
    }
    akiegui_draw_border(fb, widget->x, widget->y, widget->w, widget->h,
                        widget->border_width, widget->border_color);

    /* 模式 1：纯状态圆点 */
    if (priv->text[0] == '\0') {
        if (priv->has_dot && widget->w > 0u && widget->h > 0u) {
            uint16_t min_dim = (widget->w < widget->h) ? widget->w : widget->h;
            uint16_t radius = (min_dim > 2u) ? (uint16_t)((min_dim - 2u) / 2u) : 0u;
            akiegui_draw_circle(fb,
                                (int32_t)widget->x + (int32_t)(widget->w / 2u),
                                (int32_t)widget->y + (int32_t)(widget->h / 2u),
                                radius, priv->dot_color, 1u);
        }
        widget->dirty = 0u;
        return;
    }

    /* 模式 2：可选圆点 + 文字（使用相对偏移 rel_x 避免 uint16_t 回绕） */
    {
        uint16_t pad = 4u;
        uint16_t rel_x = pad;
        uint8_t drew_dot = 0u;

        if (priv->has_dot && widget->h >= 6u) {
            uint16_t r = (uint16_t)(widget->h / 5u);
            if (r < 2u) r = 2u;
            if (r > 4u) r = 4u;

            if (widget->w > (uint16_t)(pad + r * 2u)) {
                akiegui_draw_circle(fb,
                                    (int32_t)widget->x + (int32_t)rel_x + (int32_t)r,
                                    (int32_t)widget->y + (int32_t)(widget->h / 2u),
                                    r, priv->dot_color, 1u);
                rel_x = (uint16_t)(rel_x + r * 2u + 4u);
                drew_dot = 1u;
            }
        }

        if (font != NULL && font->Height <= widget->h && rel_x + pad < widget->w) {
            uint16_t avail_w = (uint16_t)(widget->w - rel_x - pad);
            uint16_t ty = (uint16_t)(widget->y + (widget->h - font->Height) / 2u);
            akiegui_draw_string_ellipsis(fb,
                                         (uint16_t)(widget->x + rel_x), ty,
                                         avail_w, drew_dot ? 0u : 1u, priv->text,
                                         widget->forg_color, widget->back_color, 1u, font);
        }
    }

    widget->dirty = 0u;
}

AkieGUI_Widget_T* AkieGUI_Badge_Create(
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    const char *text,
    uint32_t dot_color,
    uint32_t text_color,
    uint32_t bg_color,
    pFONT *font
) {
    AkieGUI_Widget_T *widget;
    Badge_Private *priv;

    if (g_badge_count >= AKIEGUI_MAX_BADGES) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return NULL;
    }

    widget = &g_badges[g_badge_count].widget;
    priv = &g_badges[g_badge_count].priv;
    memset(widget, 0, sizeof(*widget));
    memset(priv, 0, sizeof(*priv));

    if (text != NULL) {
        strncpy(priv->text, text, sizeof(priv->text) - 1u);
        priv->text[sizeof(priv->text) - 1u] = '\0';
    }
    priv->dot_color = akiegui_argb888_to_native(dot_color);
    priv->has_dot = ((dot_color >> 24) != 0u) ? 1u : 0u;
    priv->transparent = ((bg_color >> 24) == 0u) ? 1u : 0u;

    widget->type = AKIEGUI_WIDGET_BADGE;
    widget->x = x;
    widget->y = y;
    widget->w = w;
    widget->h = h;
    widget->z_order = AKIEGUI_LAYER_DEFAULT;
    widget->state = AKIEGUI_STATE_VISIBLE | AKIEGUI_STATE_ENABLED;
    widget->forg_color = akiegui_argb888_to_native(text_color);
    widget->back_color = akiegui_argb888_to_native(bg_color);
    widget->border_color = akiegui_argb888_to_native(0xFF37474F);
    widget->border_width = priv->transparent ? 0u : 1u;
    widget->font = font;
    widget->dirty = 1u;
    widget->draw = prv_badge_draw;
    widget->priv = priv;

    g_badge_count++;
    return widget;
}

void AkieGUI_Badge_SetState(
    AkieGUI_Widget_T *badge,
    uint32_t dot_color,
    const char *text
) {
    Badge_Private *priv;

    if (!badge || badge->type != AKIEGUI_WIDGET_BADGE) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    priv = (Badge_Private *)badge->priv;
    {
        akiegui_color_t new_dot = akiegui_argb888_to_native(dot_color);
        uint8_t new_has_dot = ((dot_color >> 24) != 0u) ? 1u : 0u;
        char next_text[sizeof(priv->text)];
        int text_same = 1;

        if (text != NULL) {
            strncpy(next_text, text, sizeof(next_text) - 1u);
            next_text[sizeof(next_text) - 1u] = '\0';
            text_same = (strcmp(priv->text, next_text) == 0);
        }

        if (priv->dot_color == new_dot && priv->has_dot == new_has_dot && text_same) {
            return;
        }

        priv->dot_color = new_dot;
        priv->has_dot = new_has_dot;
        if (text != NULL) {
            memcpy(priv->text, next_text, sizeof(next_text));
        }
    }

    AkieGUI_Widget_MarkDirty(badge);
}

void AkieGUI_Badge_SetColors(
    AkieGUI_Widget_T *badge,
    uint32_t dot_color,
    uint32_t text_color,
    uint32_t bg_color
) {
    Badge_Private *priv;

    if (!badge || badge->type != AKIEGUI_WIDGET_BADGE) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    priv = (Badge_Private *)badge->priv;
    priv->dot_color = akiegui_argb888_to_native(dot_color);
    priv->has_dot = ((dot_color >> 24) != 0u) ? 1u : 0u;
    priv->transparent = ((bg_color >> 24) == 0u) ? 1u : 0u;
    badge->forg_color = akiegui_argb888_to_native(text_color);
    badge->back_color = akiegui_argb888_to_native(bg_color);
    badge->border_width = priv->transparent ? 0u : 1u;

    AkieGUI_Widget_MarkDirty(badge);
}

void AkieGUI_Badge_DeInit(void) {
    g_badge_count = 0u;
}
