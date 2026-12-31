/* ============= akiegui_number_input.c ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 数字输入 / 步进框控件实现
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#include "akiegui_number_input.h"
#include "akiegui_draw.h"
#include "akiegui_touch.h"
#include "akiegui_error.h"
#include <string.h>

#ifndef AKIEGUI_MAX_NUMBER_INPUTS
#define AKIEGUI_MAX_NUMBER_INPUTS 12
#endif

typedef struct {
    int32_t                 value;
    int32_t                 min_val;
    int32_t                 max_val;
    int32_t                 step;
    uint8_t                 decimals;
    char                    unit[8];
    akiegui_color_t         btn_bg_color;
    AkieGUI_NumberChange_Fn on_change;
} NumberInput_Private;

static struct {
    AkieGUI_Widget_T    widget;
    NumberInput_Private priv;
} g_num_inputs[AKIEGUI_MAX_NUMBER_INPUTS];

static uint8_t g_num_input_count = 0;

/* 计算左右步进按钮宽度 */
static uint16_t prv_btn_width(const AkieGUI_Widget_T *w) {
    uint16_t bw = w->h;
    if (bw > (uint16_t)(w->w / 4u)) {
        bw = (uint16_t)(w->w / 4u);
    }
    return bw;
}

/* 将定点数格式化为十进制字符串（纯整数，零 stdio/浮点依赖） */
static void prv_format_fixed(char *dst, size_t dst_size,
                             int32_t value, uint8_t decimals, const char *unit) {
    static const uint32_t pow10[4] = {1u, 10u, 100u, 1000u};
    char rev[12];
    size_t pos = 0u;
    size_t rev_len = 0u;
    uint32_t abs_val, int_part, frac_part;

    if (dst == NULL || dst_size == 0u) return;
    if (decimals > 3u) decimals = 3u;

    if (value < 0) {
        if (pos + 1u < dst_size) dst[pos++] = '-';
        abs_val = (uint32_t)(-(value + 1)) + 1u;
    } else {
        abs_val = (uint32_t)value;
    }

    int_part = abs_val / pow10[decimals];
    frac_part = abs_val % pow10[decimals];

    do {
        rev[rev_len++] = (char)('0' + (int_part % 10u));
        int_part /= 10u;
    } while (int_part > 0u && rev_len < sizeof(rev));

    while (rev_len > 0u && pos + 1u < dst_size) {
        dst[pos++] = rev[--rev_len];
    }

    if (decimals > 0u && pos + 1u < dst_size) {
        dst[pos++] = '.';
        for (int i = (int)decimals - 1; i >= 0 && pos + 1u < dst_size; i--) {
            dst[pos++] = (char)('0' + ((frac_part / pow10[i]) % 10u));
        }
    }

    if (unit && unit[0] != '\0' && pos + 2u < dst_size) {
        dst[pos++] = ' ';
        while (*unit != '\0' && pos + 1u < dst_size) {
            dst[pos++] = *unit++;
        }
    }
    dst[pos] = '\0';
}

static void prv_numinput_on_click(AkieGUI_Widget_T *widget) {
    uint16_t tx = 0, ty = 0;
    uint8_t pressed = 0;
    uint16_t bw;

    if (!widget || widget->type != AKIEGUI_WIDGET_NUMBER_INPUT) return;
    bw = prv_btn_width(widget);
    if (bw == 0u) return;

    akiegui_touch_read(&tx, &ty, &pressed);
    if (tx < widget->x || tx >= (uint32_t)widget->x + widget->w) return;
    if (ty < widget->y || ty >= (uint32_t)widget->y + widget->h) return;

    if (tx < (uint32_t)widget->x + bw) {
        AkieGUI_NumberInput_Step(widget, -1);
    } else if (tx >= (uint32_t)widget->x + widget->w - bw) {
        AkieGUI_NumberInput_Step(widget, 1);
    }
}

static void prv_numinput_draw(AkieGUI_Widget_T *widget, void *fb) {
    NumberInput_Private *priv = (NumberInput_Private *)widget->priv;
    pFONT *font = (pFONT *)widget->font;
    uint16_t bw = prv_btn_width(widget);

    /* 1. 底框与外边框 */
    akiegui_draw_rect(fb, widget->x, widget->y, widget->w, widget->h, widget->back_color);

    /* 2. 左右步进按钮背景与分隔线 */
    if (bw > 0u) {
        akiegui_draw_rect(fb, widget->x, widget->y, bw, widget->h, priv->btn_bg_color);
        akiegui_draw_rect(fb, (uint16_t)(widget->x + widget->w - bw), widget->y,
                          bw, widget->h, priv->btn_bg_color);
        akiegui_draw_rect(fb, (uint16_t)(widget->x + bw), widget->y,
                          1u, widget->h, widget->border_color);
        akiegui_draw_rect(fb, (uint16_t)(widget->x + widget->w - bw - 1u), widget->y,
                          1u, widget->h, widget->border_color);
    }

    akiegui_draw_border(fb, widget->x, widget->y, widget->w, widget->h,
                        widget->border_width, widget->border_color);

    /* 3. 按钮符号与中间数值文本 */
    if (font != NULL && font->Height <= widget->h) {
        uint16_t ty = (uint16_t)(widget->y + (widget->h - font->Height) / 2u);

        if (bw >= font->Width) {
            uint16_t minus_x = (uint16_t)(widget->x + (bw - font->Width) / 2u);
            uint16_t plus_x = (uint16_t)(widget->x + widget->w - bw + (bw - font->Width) / 2u);
            akiegui_draw_char(fb, minus_x, ty, '-', widget->forg_color, priv->btn_bg_color, 1u, font);
            akiegui_draw_char(fb, plus_x,  ty, '+', widget->forg_color, priv->btn_bg_color, 1u, font);
        }

        if (widget->w > (uint16_t)(bw * 2u + 4u)) {
            char buf[32];
            uint16_t mid_x = (uint16_t)(widget->x + bw + 2u);
            uint16_t mid_w = (uint16_t)(widget->w - bw * 2u - 4u);

            prv_format_fixed(buf, sizeof(buf), priv->value, priv->decimals, priv->unit);
            akiegui_draw_string_ellipsis(fb, mid_x, ty, mid_w, 1u, buf,
                                         widget->forg_color, widget->back_color, 1u, font);
        }
    }

    widget->dirty = 0u;
}

AkieGUI_Widget_T* AkieGUI_NumberInput_Create(
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    int32_t  value,
    int32_t  min_val,
    int32_t  max_val,
    int32_t  step,
    uint8_t  decimals,
    uint32_t text_color,
    uint32_t bg_color,
    uint32_t btn_bg_color,
    pFONT   *font
) {
    AkieGUI_Widget_T *widget;
    NumberInput_Private *priv;

    if (g_num_input_count >= AKIEGUI_MAX_NUMBER_INPUTS) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return NULL;
    }

    if (min_val > max_val) {
        int32_t tmp = min_val;
        min_val = max_val;
        max_val = tmp;
    }
    if (value < min_val) value = min_val;
    if (value > max_val) value = max_val;
    if (step <= 0) step = 1;
    if (decimals > 3u) decimals = 3u;

    widget = &g_num_inputs[g_num_input_count].widget;
    priv = &g_num_inputs[g_num_input_count].priv;
    memset(widget, 0, sizeof(*widget));
    memset(priv, 0, sizeof(*priv));

    priv->value = value;
    priv->min_val = min_val;
    priv->max_val = max_val;
    priv->step = step;
    priv->decimals = decimals;
    priv->btn_bg_color = akiegui_argb888_to_native(btn_bg_color);

    widget->type = AKIEGUI_WIDGET_NUMBER_INPUT;
    widget->x = x;
    widget->y = y;
    widget->w = w;
    widget->h = h;
    widget->z_order = AKIEGUI_LAYER_DEFAULT;
    widget->state = AKIEGUI_STATE_VISIBLE | AKIEGUI_STATE_ENABLED;
    widget->forg_color = akiegui_argb888_to_native(text_color);
    widget->back_color = akiegui_argb888_to_native(bg_color);
    widget->border_color = akiegui_argb888_to_native(0xFF37474F);
    widget->border_width = 1u;
    widget->font = font;
    widget->dirty = 1u;
    widget->on_click = prv_numinput_on_click;
    widget->draw = prv_numinput_draw;
    widget->priv = priv;

    g_num_input_count++;
    return widget;
}

void AkieGUI_NumberInput_SetValue(AkieGUI_Widget_T *widget, int32_t value) {
    NumberInput_Private *priv;

    if (!widget || widget->type != AKIEGUI_WIDGET_NUMBER_INPUT) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    priv = (NumberInput_Private *)widget->priv;
    if (value < priv->min_val) value = priv->min_val;
    if (value > priv->max_val) value = priv->max_val;
    if (priv->value == value) return;

    priv->value = value;
    AkieGUI_Widget_MarkDirty(widget);
    if (priv->on_change != NULL) {
        priv->on_change(widget, priv->value);
    }
}

int32_t AkieGUI_NumberInput_GetValue(const AkieGUI_Widget_T *widget) {
    if (!widget || widget->type != AKIEGUI_WIDGET_NUMBER_INPUT) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return 0;
    }
    return ((const NumberInput_Private *)widget->priv)->value;
}

void AkieGUI_NumberInput_Step(AkieGUI_Widget_T *widget, int32_t delta_steps) {
    NumberInput_Private *priv;
    int64_t next_val;

    if (!widget || widget->type != AKIEGUI_WIDGET_NUMBER_INPUT) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    priv = (NumberInput_Private *)widget->priv;
    next_val = (int64_t)priv->value + (int64_t)delta_steps * (int64_t)priv->step;
    if (next_val < priv->min_val) next_val = priv->min_val;
    if (next_val > priv->max_val) next_val = priv->max_val;

    AkieGUI_NumberInput_SetValue(widget, (int32_t)next_val);
}

void AkieGUI_NumberInput_SetUnit(AkieGUI_Widget_T *widget, const char *unit) {
    NumberInput_Private *priv;

    if (!widget || widget->type != AKIEGUI_WIDGET_NUMBER_INPUT) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    priv = (NumberInput_Private *)widget->priv;
    {
        char next_unit[sizeof(priv->unit)];
        if (unit != NULL) {
            strncpy(next_unit, unit, sizeof(next_unit) - 1u);
            next_unit[sizeof(next_unit) - 1u] = '\0';
        } else {
            next_unit[0] = '\0';
        }
        if (strcmp(priv->unit, next_unit) == 0) return;
        memcpy(priv->unit, next_unit, sizeof(next_unit));
    }
    AkieGUI_Widget_MarkDirty(widget);
}

void AkieGUI_NumberInput_SetOnChange(AkieGUI_Widget_T *widget, AkieGUI_NumberChange_Fn cb) {
    if (!widget || widget->type != AKIEGUI_WIDGET_NUMBER_INPUT) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }
    ((NumberInput_Private *)widget->priv)->on_change = cb;
}

void AkieGUI_NumberInput_DeInit(void) {
    g_num_input_count = 0u;
}
