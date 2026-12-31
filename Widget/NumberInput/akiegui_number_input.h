/* ============= akiegui_number_input.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 数字输入 / 步进框控件（纯整数定点数实现，无浮点依赖）
 *   - 布局：[ - ]  value [unit]  [ + ]
 *   - 点击左右步进区自动增减并触发 on_change 回调
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#ifndef __AKIEGUI_NUMBER_INPUT_H__
#define __AKIEGUI_NUMBER_INPUT_H__

#include "akiegui_color.h"
#include "akiegui_widget.h"
#include "akiegui_font.h"

typedef void (*AkieGUI_NumberChange_Fn)(AkieGUI_Widget_T *self, int32_t value);

/**
 * @brief 创建数字步进框（value/min/max/step 均为缩放 10^decimals 后的定点数）
 * @param decimals 小数位数（0~3；例如 decimals=1 时 value=55 显示为 "5.5"）
 */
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
);

/**
 * @brief 设置当前值（自动钳位到 [min, max]，无变化则早退不标脏）
 */
void    AkieGUI_NumberInput_SetValue(AkieGUI_Widget_T *widget, int32_t value);

/**
 * @brief 获取当前值
 */
int32_t AkieGUI_NumberInput_GetValue(const AkieGUI_Widget_T *widget);

/**
 * @brief 按步长增减（delta_steps 可正可负，防溢出并自动钳位）
 */
void    AkieGUI_NumberInput_Step(AkieGUI_Widget_T *widget, int32_t delta_steps);

/**
 * @brief 设置可选单位后缀（如 "deg"、"mm"，传 NULL 或 "" 清除）
 */
void    AkieGUI_NumberInput_SetUnit(AkieGUI_Widget_T *widget, const char *unit);

/**
 * @brief 设置数值变化回调
 */
void    AkieGUI_NumberInput_SetOnChange(AkieGUI_Widget_T *widget, AkieGUI_NumberChange_Fn cb);

/* 重置数字输入框静态池（AkieGUI_Exit 内部使用） */
void    AkieGUI_NumberInput_DeInit(void);

#endif
