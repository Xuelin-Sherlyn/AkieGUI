/* ============= akiegui_label.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 标签部分
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#ifndef __AKIEGUI_LABEL_H__
#define __AKIEGUI_LABEL_H__

#include "akiegui.h"
#include "akiegui_font.h"
#include "akiegui_widget.h"

/* 创建标签 */
AkieGUI_Widget_T* AkieGUI_Label_Create(    uint16_t x, uint16_t y,
    const char *text,
    uint32_t text_color,    /* ARGB8888 例如 0xFFFFFFFF */
    uint32_t bg_color,      /* ARGB8888，高 8 位 Alpha=0 表示透明（如 AKIEGUI_TRANSP） */
    pFONT *font
);

/* 创建中文标签 */
AkieGUI_Widget_T* AkieGUI_Label_Create_Chinese(
    uint16_t x, uint16_t y,
    const char *text,
    uint32_t text_color,
    uint32_t bg_color,
    pFONT *ascii_font,
    pFONT *ch_font
);

/* 设置标签文字 */
void AkieGUI_Label_SetText(AkieGUI_Widget_T *label, const char *text);

/* 设置标签文字(中文) */
void AkieGUI_Label_SetText_Chinese(AkieGUI_Widget_T *label, const char *text);

/* 设置标签颜色 */
void AkieGUI_Label_SetColor(AkieGUI_Widget_T *label, uint32_t text_color);

/* 设置标签背景色 */
void AkieGUI_Label_SetBgColor(AkieGUI_Widget_T *label, uint32_t bg_color);

/* 重置标签静态池（AkieGUI_Exit 内部使用） */
void AkieGUI_Label_DeInit(void);

#endif