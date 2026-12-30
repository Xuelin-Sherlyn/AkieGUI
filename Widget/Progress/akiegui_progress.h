/* ============= akiegui_progress.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 进度条部分
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#ifndef __AKIEGUI_PROGRESS_H__
#define __AKIEGUI_PROGRESS_H__

#include "akiegui_color.h"
#include "akiegui_widget.h"
#include "akiegui_font_ascii.h"

/* 进度条私有数据（通用样式复用 AkieGUI_Widget_T 的 forg/back/border/font） */
typedef struct {
    uint16_t value;
    uint16_t max;
    akiegui_color_t bar_color;
    uint8_t show_percent;
} Progress_Private;

AkieGUI_Widget_T* AkieGUI_Progress_Create(
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    uint16_t max,
    uint32_t bg_color,    /* ARGB8888 */
    uint32_t bar_color    /* ARGB8888 */
);

void AkieGUI_Progress_SetValue(AkieGUI_Widget_T *widget, uint16_t value);
void AkieGUI_Progress_SetMax(AkieGUI_Widget_T *widget, uint16_t max);
void AkieGUI_Progress_SetColor(AkieGUI_Widget_T *widget, uint32_t bar_color);
void AkieGUI_Progress_ShowPercent(AkieGUI_Widget_T *widget,
                                  uint8_t enable,
                                  pFONT *font,
                                  uint32_t text_color);

/* 重置进度条静态池（AkieGUI_Exit 内部使用） */
void AkieGUI_Progress_DeInit(void);

#endif