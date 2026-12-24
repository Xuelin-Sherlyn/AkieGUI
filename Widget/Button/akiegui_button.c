/* ============= akiegui_button.c ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 按钮部分
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#include "akiegui_button.h"
#include "akiegui_error.h"
#include "akiegui_color.h"
#include "akiegui_draw.h"
#include "akiegui_font_ascii.h"
#include <string.h>

#define MAX_BUTTONS 10  /* 最大按钮数量 */

/* 按钮私有数据 - 静态数组 */
static struct {
    AkieGUI_Widget_T btn;
    Button_Private priv;
} g_buttons[MAX_BUTTONS];

static uint8_t g_button_count = 0;

/**
  * @brief	按钮绘制
  *	@param	btn: 按钮句柄
  *	@param	fb: 绘制缓冲区
*/
static void button_draw(AkieGUI_Widget_T *widget, void *fb) {
    Button_Private *priv = (Button_Private*)widget->priv;
    
    /* 选择背景色 */
    akiegui_color_t bg = priv->bg_color;
    if (widget->state & AKIEGUI_STATE_PRESSED) {
        bg = priv->press_color;
    }
    
    /* 绘制背景 */
    akiegui_draw_rect(fb, widget->x, widget->y, widget->w, widget->h, bg);
    
    /* 绘制边框 */
    if (widget->border_width > 0) {
        akiegui_draw_rect(fb, widget->x, widget->y, widget->w, widget->border_width, widget->border_color);
        akiegui_draw_rect(fb, widget->x, widget->y + widget->h - widget->border_width, 
                         widget->w, widget->border_width, widget->border_color);
        akiegui_draw_rect(fb, widget->x, widget->y, widget->border_width, widget->h, widget->border_color);
        akiegui_draw_rect(fb, widget->x + widget->w - widget->border_width, widget->y, 
                         widget->border_width, widget->h, widget->border_color);
    }
    
    /* 绘制文字 - 居中；放不下时截断并加 ... */
    if (priv->text[0] != '\0' && priv->font) {
        uint16_t text_w = akiegui_text_width(priv->text, priv->font);
        uint16_t text_h = priv->font->Height;
        const char *text = priv->text;
        char fitted[sizeof(priv->text) + 4];

        if (text_h > widget->h) {
            widget->dirty = 0;
            return;
        }
        if (text_w > widget->w) {
            text_w = akiegui_text_ellipsis(fitted, sizeof(fitted), priv->text, widget->w, priv->font);
            if (text_w == 0) {
                widget->dirty = 0;
                return;
            }
            text = fitted;
        }

        uint16_t start_x = widget->x + (widget->w - text_w) / 2;
        uint16_t start_y = widget->y + (widget->h - text_h) / 2;
        
        akiegui_draw_string(fb, start_x, start_y, text,
                           priv->text_color, bg, 1, priv->font);
    }
    
    widget->dirty = 0;
}

/**
  * @brief	按钮创建
  *	@param	x: 按钮坐标 X
  *	@param	y: 按钮坐标 Y
  * @param  w: 按钮宽度
  * @param  h: 按钮高度
  *	@param	text: 按钮的文本
  *	@param	text_color: 按钮文本颜色
  *	@param	bg_color: 按钮的颜色
  *	@param	press_color: 按钮按下后的颜色
  * @retval	AkieGUI_Widget_T实例
*/
AkieGUI_Widget_T* AkieGUI_Button_Create(
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    const char *text,
    uint32_t text_color,
    uint32_t bg_color,
    uint32_t press_color
) {
    if (g_button_count >= MAX_BUTTONS) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return NULL;
    }
    
    AkieGUI_Widget_T *widget = &g_buttons[g_button_count].btn;
    Button_Private *priv = &g_buttons[g_button_count].priv;
    
    memset(widget, 0, sizeof(AkieGUI_Widget_T));
    memset(priv, 0, sizeof(Button_Private));
    
    if (text) strncpy(priv->text, text, sizeof(priv->text) - 1);
    
    /* 颜色转换 */
    priv->text_color = akiegui_argb888_to_native(text_color);
    priv->bg_color = akiegui_argb888_to_native(bg_color);
    priv->press_color = akiegui_argb888_to_native(press_color);
    priv->font = &ASCII_8x16;
    
    widget->type = AKIEGUI_WIDGET_BUTTON;
    widget->x = x;
    widget->y = y;
    widget->w = w;
    widget->h = h;
    widget->state = AKIEGUI_STATE_VISIBLE | AKIEGUI_STATE_ENABLED;
    widget->border_color = akiegui_argb888_to_native(0xFF000000);
    widget->border_width = 1;
    widget->dirty = 1;
    widget->draw = button_draw;
    widget->priv = priv;
    
    g_button_count++;
    return widget;
}

/**
  * @brief	设置按钮字体
  *	@param	btn: 按钮句柄
  *	@param	font: 要使用的字体
*/
void AkieGUI_Button_SetFont(AkieGUI_Widget_T *widget, pFONT *font) {
    if (!widget || widget->type != AKIEGUI_WIDGET_BUTTON || !font) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }
    
    Button_Private *priv = (Button_Private*)widget->priv;
    priv->font = font;
    widget->dirty = 1;  /* 标记需要重绘 */
}

/**
  * @brief	设置按钮文本
  *	@param	btn: 按钮句柄
  *	@param	text: 目标按钮要修改到的文本
*/
void AkieGUI_Button_SetText(AkieGUI_Widget_T *widget, const char *text) {
    if (!widget || widget->type != AKIEGUI_WIDGET_BUTTON || !text) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }
    
    Button_Private *priv = (Button_Private*)widget->priv;
    strncpy(priv->text, text, sizeof(priv->text) - 1);
    priv->text[sizeof(priv->text) - 1] = '\0';  /* 确保结尾有\0 */
    widget->dirty = 1;  /* 标记需要重绘 */
}

/**
  * @brief	设置按钮颜色
  *	@param	btn: 按钮句柄
  *	@param	text_color: 按钮文本颜色
  *	@param	bg_color: 按钮的颜色
  *	@param	press_color: 按钮按下后的颜色
*/
void AkieGUI_Button_SetColors(
    AkieGUI_Widget_T *widget,
    uint32_t text_color,
    uint32_t bg_color,
    uint32_t press_color
) {
    if (!widget || widget->type != AKIEGUI_WIDGET_BUTTON) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }
    
    Button_Private *priv = (Button_Private*)widget->priv;
    priv->text_color = akiegui_argb888_to_native(text_color);
    priv->bg_color = akiegui_argb888_to_native(bg_color);
    priv->press_color = akiegui_argb888_to_native(press_color);
    widget->dirty = 1;
}

void AkieGUI_Button_DeInit(void) {
    g_button_count = 0;
}