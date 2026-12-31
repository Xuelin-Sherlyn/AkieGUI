/* ============= akiegui_panel.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 面板/卡片容器控件（默认位于 AKIEGUI_LAYER_PANEL 图层）
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#ifndef __AKIEGUI_PANEL_H__
#define __AKIEGUI_PANEL_H__

#include "akiegui_color.h"
#include "akiegui_widget.h"
#include "akiegui_font.h"

/**
 * @brief 创建面板控件（默认 z_order = AKIEGUI_LAYER_PANEL）
 * @param bg_color     背景色（ARGB8888；Alpha=0 如 AKIEGUI_TRANSP 表示透明）
 * @param border_color 边框色（ARGB8888）
 * @param border_width 边框宽度（像素，0 表示无边框）
 */
AkieGUI_Widget_T* AkieGUI_Panel_Create(
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    uint32_t bg_color,
    uint32_t border_color,
    uint8_t  border_width
);

/**
 * @brief 设置面板顶部标题（传 NULL 或空串可隐藏标题）
 */
void AkieGUI_Panel_SetTitle(
    AkieGUI_Widget_T *panel,
    const char *title,
    uint32_t text_color,
    pFONT *font
);

/**
 * @brief 更新面板背景色与边框样式
 */
void AkieGUI_Panel_SetColors(
    AkieGUI_Widget_T *panel,
    uint32_t bg_color,
    uint32_t border_color,
    uint8_t  border_width
);

/* 重置面板静态池（AkieGUI_Exit 内部使用） */
void AkieGUI_Panel_DeInit(void);

#endif
