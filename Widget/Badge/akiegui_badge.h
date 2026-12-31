/* ============= akiegui_badge.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 状态指示点 / 胶囊徽标控件
 *   - 传空文本时：居中绘制纯状态圆点
 *   - 传非空文本时：左侧状态圆点（若 dot_color 不透明）+ 右侧文字
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#ifndef __AKIEGUI_BADGE_H__
#define __AKIEGUI_BADGE_H__

#include "akiegui_color.h"
#include "akiegui_widget.h"
#include "akiegui_font.h"

/**
 * @brief 创建状态点 / 徽标控件
 * @param text       标签文本（NULL 或 "" 表示纯状态圆点模式）
 * @param dot_color  圆点颜色（ARGB8888；Alpha=0 表示不画圆点）
 * @param text_color 文字颜色（ARGB8888）
 * @param bg_color   背景色（ARGB8888；Alpha=0 表示透明背景）
 * @param font       字体指针（纯圆点模式可传 NULL）
 */
AkieGUI_Widget_T* AkieGUI_Badge_Create(
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    const char *text,
    uint32_t dot_color,
    uint32_t text_color,
    uint32_t bg_color,
    pFONT *font
);

/**
 * @brief 快速更新状态点颜色与文字（text 为 NULL 时保持原文字不变）
 */
void AkieGUI_Badge_SetState(
    AkieGUI_Widget_T *badge,
    uint32_t dot_color,
    const char *text
);

/**
 * @brief 更新徽标全部颜色
 */
void AkieGUI_Badge_SetColors(
    AkieGUI_Widget_T *badge,
    uint32_t dot_color,
    uint32_t text_color,
    uint32_t bg_color
);

/* 重置徽标静态池（AkieGUI_Exit 内部使用） */
void AkieGUI_Badge_DeInit(void);

#endif
