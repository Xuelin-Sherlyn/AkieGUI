/* ============= akiegui_canvas.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 2D 自定义绘图画布与实时曲线辅助控件
 *   - 绘制回调执行前自动将裁剪区约束到画布内部区域，防止越界破坏外围 UI
 *   - 支持相对坐标点击回调（如 XY 视图点击设定目标点）
 *   - 提供纯整数多通道折线绘制辅助函数，零额外内存占用
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#ifndef __AKIEGUI_CANVAS_H__
#define __AKIEGUI_CANVAS_H__

#include "akiegui_color.h"
#include "akiegui_widget.h"

/* 画布内容绘制回调（x/y/w/h 为扣除边框后的内部可绘区，裁剪区已自动约束） */
typedef void (*AkieGUI_CanvasDraw_Fn)(
    AkieGUI_Widget_T *self,
    void *fb,
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h
);

/* 画布触摸回调（rel_x / rel_y 为相对于画布左上角的像素坐标） */
typedef void (*AkieGUI_CanvasTouch_Fn)(
    AkieGUI_Widget_T *self,
    uint16_t rel_x, uint16_t rel_y
);

/**
 * @brief 创建 2D 画布控件
 */
AkieGUI_Widget_T* AkieGUI_Canvas_Create(
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    uint32_t bg_color,
    uint32_t border_color,
    AkieGUI_CanvasDraw_Fn on_draw
);

/**
 * @brief 设置画布点击回调（自动转换为画布内相对坐标）
 */
void AkieGUI_Canvas_SetOnTouch(
    AkieGUI_Widget_T *canvas,
    AkieGUI_CanvasTouch_Fn on_touch
);

/**
 * @brief 纯整数多通道折线绘制辅助（可在 on_draw 中连续调用绘制多条曲线）
 * @param samples  采样值数组（长度为 count，count >= 2 时连线）
 * @param y_min    纵轴下限（映射到 y + h - 1）
 * @param y_max    纵轴上限（映射到 y）
 * @param color    曲线颜色（ARGB8888）
 * @param dashed   0=实线，非 0=虚线
 */
void AkieGUI_Canvas_DrawSeries(
    void *fb,
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    const int32_t *samples,
    uint16_t count,
    int32_t y_min,
    int32_t y_max,
    uint32_t color,
    uint8_t dashed
);

/* 重置画布静态池（AkieGUI_Exit 内部使用） */
void AkieGUI_Canvas_DeInit(void);

#endif
