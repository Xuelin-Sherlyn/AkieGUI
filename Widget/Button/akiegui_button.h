/* ============= akiegui_button.h ============= */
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
#ifndef __AKIEGUI_BUTTON_H__
#define __AKIEGUI_BUTTON_H__

#include "akiegui_color.h"
#include "akiegui_widget.h"
#include "akiegui_font_ascii.h"
#include <string.h>

/* 按钮数据 */
typedef struct {
    char text[32];
    akiegui_color_t text_color;     /* 文字颜色 */
    akiegui_color_t bg_color;       /* 背景色 */
    akiegui_color_t press_color;    /* 按下颜色 */
    pFONT *font;             /* 字体指针 - 直接用你的pFONT */
} Button_Private;

AkieGUI_Widget_T* AkieGUI_Button_Create(uint16_t x, uint16_t y, 
                                        uint16_t w, uint16_t h, 
                                        const char *text, 
                                        uint32_t text_color,    /* RGB888 例如 0xFFFFFF */
                                        uint32_t bg_color,      /* RGB888 例如 0x0000FF */
                                        uint32_t press_color    /* RGB888 例如 0x000080 */);
void AkieGUI_Button_SetFont(AkieGUI_Widget_T *btn, pFONT *font);
void AkieGUI_Button_SetText(AkieGUI_Widget_T *btn, const char *text);
void AkieGUI_Button_SetColors(AkieGUI_Widget_T *btn,
                              uint32_t text_color,
                              uint32_t bg_color,
                              uint32_t press_color
);

/* 重置按钮静态池（AkieGUI_Exit 内部使用） */
void AkieGUI_Button_DeInit(void);

#endif