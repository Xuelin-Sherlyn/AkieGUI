/* ============= akiegui_widget.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 控件管理器（支持 DWM 风格 Z 序图层与脏矩形自底向上合成）
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 * 修改部分: 量子白羊 <2829478110@qq.com>
 */
#ifndef __AKIEGUI_WIDGET_H__
#define __AKIEGUI_WIDGET_H__

#include "akiegui_core.h"
#include "akiegui_color.h"

/* 控件类型 */
typedef enum {
    AKIEGUI_WIDGET_NONE = 0,
    AKIEGUI_WIDGET_BUTTON,
    AKIEGUI_WIDGET_LABEL,
    AKIEGUI_WIDGET_IMAGE,
    AKIEGUI_WIDGET_PROGRESS,
    AKIEGUI_WIDGET_PANEL,
    AKIEGUI_WIDGET_BADGE,
    AKIEGUI_WIDGET_NUMBER_INPUT,
    AKIEGUI_WIDGET_TABLE,
    AKIEGUI_WIDGET_CANVAS,
} AkieGUI_Widget_Type;

/* 控件状态 */
#define AKIEGUI_STATE_VISIBLE      (1u << 0)
#define AKIEGUI_STATE_ENABLED      (1u << 1)
#define AKIEGUI_STATE_PRESSED      (1u << 2)
#define AKIEGUI_STATE_FOCUSED      (1u << 3)

/* 常用图层 Z 序预设（数值越大越靠前，同层按添加顺序由底向上） */
#define AKIEGUI_LAYER_BACKGROUND   (-100)
#define AKIEGUI_LAYER_PANEL        (-10)
#define AKIEGUI_LAYER_DEFAULT      (0)
#define AKIEGUI_LAYER_OVERLAY      (100)
#define AKIEGUI_LAYER_MODAL        (200)

/* 背景区域重绘回调（DWM 合成脏区前调用，裁剪区已预设为脏矩形） */
typedef void (*AkieGUI_BackgroundDraw_Fn)(
    void *fb, uint16_t x, uint16_t y, uint16_t w, uint16_t h
);

/* 通用控件结构体 */
typedef struct AkieGUI_Widget {
    AkieGUI_Widget_Type type;
    uint16_t x, y;
    uint16_t w, h;
    uint8_t  state;

    /* 图层 Z 序与侵入式有序链表节点（由控件管理器维护） */
    int16_t  z_order;
    struct AkieGUI_Widget *next;

    /* 上一次渲染的包围盒（用于文本变短/控件移动或缩小时的残影擦除） */
    uint16_t prev_x, prev_y;
    uint16_t prev_w, prev_h;
    uint8_t  has_prev;

    /* 颜色 */
    akiegui_color_t forg_color;
    akiegui_color_t back_color;
    akiegui_color_t border_color;
    uint8_t border_width;

    /* 字体（指向 pFONT） */
    void *font;

    /* 脏标记 - 只在需要重绘时更新 */
    uint8_t dirty;

    /* 回调 */
    void (*on_click)(struct AkieGUI_Widget *self);
    void (*on_release)(struct AkieGUI_Widget *self);
    void *user_data;

    /* 绘制函数 */
    void (*draw)(struct AkieGUI_Widget *self, void *fb);

    /* 私有数据 */
    void *priv;
} AkieGUI_Widget_T;

/* 控件管理器生命周期 */
void AkieGUI_Widget_Init(void);
void AkieGUI_Widget_DeInit(void);

/* 控件增删与图层 Z 序管理 */
void     AkieGUI_Widget_Add(AkieGUI_Widget_T *widget);
void     AkieGUI_Widget_Remove(AkieGUI_Widget_T *widget);
void     AkieGUI_Widget_RemoveAll(void);
void     AkieGUI_Widget_SetZOrder(AkieGUI_Widget_T *widget, int16_t z_order);
int16_t  AkieGUI_Widget_GetZOrder(const AkieGUI_Widget_T *widget);
uint32_t AkieGUI_Widget_GetCount(void);

/* DWM 背景策略（三选一，优先级：背景回调 > 备份缓冲 > 桌面底色） */
void AkieGUI_Widget_SetBackgroundDrawer(AkieGUI_BackgroundDraw_Fn fn);
void AkieGUI_Widget_SetDesktopColor(akiegui_color_t color);
void AkieGUI_BackupBackground(void);
void AkieGUI_RestoreBackgroundArea(uint16_t x, uint16_t y, uint16_t w, uint16_t h);

/* DWM 脏矩形管理与合成刷新 */
void AkieGUI_Widget_MarkDirty(AkieGUI_Widget_T *widget);
void AkieGUI_Widget_MarkRegionDirty(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void AkieGUI_Widget_ClearDirtyRegion(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void AkieGUI_Widget_DrawDirtyAll(void);
void AkieGUI_Widget_RedrawAll(void);
void AkieGUI_Widget_RedrawDirtyRegion(void);

/* 交互与几何变换 */
AkieGUI_Widget_T* AkieGUI_Widget_HitTest(uint16_t x, uint16_t y);
void AkieGUI_Widget_Move(AkieGUI_Widget_T *widget, uint16_t new_x, uint16_t new_y);

#endif
