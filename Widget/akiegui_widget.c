/* ============= akiegui_widget.c ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 控件管理器（DWM 风格 Z 序有序链表 + 脏矩形自底向上合成）
 *
 * 核心机制：
 *   1. 所有控件按 z_order 升序（同层按添加顺序）组织为侵入式单向链表；
 *   2. 每个控件记录上一次渲染的包围盒 (prev_x/y/w/h)，内容变更、尺寸缩小、
 *      移动或移除时自动将「旧区域 ∪ 新区域」并入全局脏矩形；
 *   3. 刷新时先将绘制裁剪区设为脏矩形，按优先级恢复背景，再按 Z 序自底向上
 *      重绘所有与脏矩形相交的可见控件，彻底消除透明控件与动态文本残影；
 *   4. HitTest 自顶向下（Z 序最高且最晚添加者优先）命中。
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 * 修改部分: 量子白羊 <2829478110@qq.com>
 */
#include "akiegui_widget.h"
#include "akiegui_core.h"
#include "akiegui_draw.h"
#include "akiegui_error.h"
#include <string.h>

/* ============= 内部状态 ============= */

static struct {
    AkieGUI_Widget_T *head;
    uint32_t          count;
} g_widget_list;

/* 全局脏矩形（半开区间 [min_x, max_x) x [min_y, max_y)） */
static struct {
    uint16_t min_x;
    uint16_t min_y;
    uint16_t max_x;
    uint16_t max_y;
} g_dirty;

/* DWM 背景恢复策略 */
static AkieGUI_BackgroundDraw_Fn g_bg_drawer = NULL;
static uint8_t                  *g_backup_fb = NULL;
static akiegui_color_t           g_desktop_color = 0;
static uint8_t                   g_desktop_color_set = 0;

/* ============= 内部辅助函数 ============= */

static void prv_dirty_reset(void) {
    g_dirty.min_x = 0xFFFFu;
    g_dirty.min_y = 0xFFFFu;
    g_dirty.max_x = 0u;
    g_dirty.max_y = 0u;
}

static int prv_dirty_is_empty(void) {
    return (g_dirty.min_x >= g_dirty.max_x) || (g_dirty.min_y >= g_dirty.max_y);
}

static void prv_dirty_union_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    uint32_t x1, y1;

    if (w == 0u || h == 0u) return;
    x1 = (uint32_t)x + w;
    y1 = (uint32_t)y + h;
    if (x1 > 0xFFFFu) x1 = 0xFFFFu;
    if (y1 > 0xFFFFu) y1 = 0xFFFFu;

    if (x < g_dirty.min_x) g_dirty.min_x = x;
    if (y < g_dirty.min_y) g_dirty.min_y = y;
    if ((uint16_t)x1 > g_dirty.max_x) g_dirty.max_x = (uint16_t)x1;
    if ((uint16_t)y1 > g_dirty.max_y) g_dirty.max_y = (uint16_t)y1;
}

static int prv_widget_intersects(const AkieGUI_Widget_T *w,
                                 uint16_t x0, uint16_t y0,
                                 uint16_t x1, uint16_t y1) {
    uint32_t wx1 = (uint32_t)w->x + w->w;
    uint32_t wy1 = (uint32_t)w->y + w->h;

    if (w->w == 0u || w->h == 0u) return 0;
    if (wx1 <= x0 || w->x >= x1) return 0;
    if (wy1 <= y0 || w->y >= y1) return 0;
    return 1;
}

static int prv_list_unlink(AkieGUI_Widget_T *target) {
    AkieGUI_Widget_T **pp = &g_widget_list.head;
    while (*pp != NULL) {
        if (*pp == target) {
            *pp = target->next;
            target->next = NULL;
            if (g_widget_list.count > 0u) {
                g_widget_list.count--;
            }
            return 1;
        }
        pp = &(*pp)->next;
    }
    return 0;
}

/* 按 z_order 升序插入；同 z_order 插在末尾以保持 FIFO 叠加顺序 */
static void prv_list_insert_sorted(AkieGUI_Widget_T *widget) {
    AkieGUI_Widget_T **pp = &g_widget_list.head;
    while (*pp != NULL && (*pp)->z_order <= widget->z_order) {
        pp = &(*pp)->next;
    }
    widget->next = *pp;
    *pp = widget;
    g_widget_list.count++;
}

/* 将备份帧缓冲的指定矩形拷贝回 draw_fb（用于 DWM 脏区背景恢复） */
static void prv_restore_backup_to_fb(void *fb, uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    uint32_t fb_w = g_akiegui.fb_width;
    uint32_t bpp_bytes = g_akiegui.fb_bpp / 8u;
    uint32_t row_bytes = (uint32_t)w * bpp_bytes;
    uint8_t *dst = (uint8_t *)fb;
    uint16_t row;

    if (!g_backup_fb || !dst || bpp_bytes == 0u) return;

    for (row = 0u; row < h; row++) {
        uint32_t offset = ((uint32_t)(y + row) * fb_w + x) * bpp_bytes;
        memcpy(dst + offset, g_backup_fb + offset, row_bytes);
    }
}

/* 按优先级恢复脏区背景（调用前裁剪区已设为该脏矩形） */
static void prv_clear_dirty_background(void *fb, uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    if (g_bg_drawer != NULL) {
        g_bg_drawer(fb, x, y, w, h);
    } else if (g_backup_fb != NULL) {
        prv_restore_backup_to_fb(fb, x, y, w, h);
    } else if (g_desktop_color_set) {
        akiegui_draw_rect(fb, x, y, w, h, g_desktop_color);
    }
}

/* 收集所有标记了 dirty=1 的控件并入脏矩形，同时清零 dirty 防止隐藏/屏外控件死循环重绘 */
static void prv_collect_dirty_widgets(void) {
    AkieGUI_Widget_T *w = g_widget_list.head;
    while (w != NULL) {
        if (w->dirty) {
            if (w->has_prev) {
                prv_dirty_union_rect(w->prev_x, w->prev_y, w->prev_w, w->prev_h);
            }
            if ((w->state & AKIEGUI_STATE_VISIBLE) && w->draw != NULL &&
                w->w > 0u && w->h > 0u) {
                prv_dirty_union_rect(w->x, w->y, w->w, w->h);
            } else {
                w->has_prev = 0u;
            }
            w->dirty = 0u;
        }
        w = w->next;
    }
}

/* DWM 脏矩形自底向上合成：返回 1 表示有实际合成并输出了有效区域 */
static int prv_compose_dirty_region(uint16_t *out_x, uint16_t *out_y,
                                    uint16_t *out_w, uint16_t *out_h) {
    void *fb = AkieGUI_GetDrawFB();
    uint32_t fb_w = g_akiegui.fb_width;
    uint32_t fb_h = g_akiegui.fb_height;
    uint16_t x0, y0, x1, y1, dw, dh;
    AkieGUI_Widget_T *w;

    prv_collect_dirty_widgets();
    if (prv_dirty_is_empty() || fb == NULL || fb_w == 0u || fb_h == 0u) {
        prv_dirty_reset();
        return 0;
    }

    x0 = g_dirty.min_x;
    y0 = g_dirty.min_y;
    x1 = (g_dirty.max_x > fb_w) ? (uint16_t)fb_w : g_dirty.max_x;
    y1 = (g_dirty.max_y > fb_h) ? (uint16_t)fb_h : g_dirty.max_y;

    prv_dirty_reset();

    if (x0 >= x1 || y0 >= y1) return 0;

    dw = (uint16_t)(x1 - x0);
    dh = (uint16_t)(y1 - y0);

    akiegui_draw_set_clip(x0, y0, dw, dh);
    prv_clear_dirty_background(fb, x0, y0, dw, dh);

    for (w = g_widget_list.head; w != NULL; w = w->next) {
        if ((w->state & AKIEGUI_STATE_VISIBLE) && w->draw != NULL &&
            prv_widget_intersects(w, x0, y0, x1, y1)) {
            w->draw(w, fb);
            w->prev_x = w->x;
            w->prev_y = w->y;
            w->prev_w = w->w;
            w->prev_h = w->h;
            w->has_prev = 1u;
            w->dirty = 0u;
        }
    }

    akiegui_draw_reset_clip();

    if (out_x) *out_x = x0;
    if (out_y) *out_y = y0;
    if (out_w) *out_w = dw;
    if (out_h) *out_h = dh;
    return 1;
}

/* ============= 公开 API ============= */

/**
 * @brief 初始化控件管理器
 */
void AkieGUI_Widget_Init(void) {
    g_widget_list.head = NULL;
    g_widget_list.count = 0u;
    g_bg_drawer = NULL;
    g_backup_fb = NULL;
    g_desktop_color = 0;
    g_desktop_color_set = 0u;
    akiegui_draw_reset_clip();
    prv_dirty_reset();
}

/**
 * @brief 反初始化控件管理器：释放背景备份并清空控件链表
 */
void AkieGUI_Widget_DeInit(void) {
    if (g_backup_fb != NULL) {
        AkieGUI_MemFree(g_backup_fb);
        g_backup_fb = NULL;
    }
    AkieGUI_Widget_RemoveAll();
    g_bg_drawer = NULL;
    g_desktop_color = 0;
    g_desktop_color_set = 0u;
    prv_dirty_reset();
}

/**
 * @brief 注册背景区域绘制回调（DWM 合成脏区前调用）
 */
void AkieGUI_Widget_SetBackgroundDrawer(AkieGUI_BackgroundDraw_Fn fn) {
    g_bg_drawer = fn;
}

/**
 * @brief 设置桌面默认底色（无背景回调且无背景备份时用于清空脏区）
 */
void AkieGUI_Widget_SetDesktopColor(akiegui_color_t color) {
    g_desktop_color = color;
    g_desktop_color_set = 1u;
}

/**
 * @brief 添加控件到管理器（按 z_order 升序插入，同层 FIFO）
 */
void AkieGUI_Widget_Add(AkieGUI_Widget_T *widget) {
    if (!widget) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    (void)prv_list_unlink(widget);

    widget->next = NULL;
    prv_list_insert_sorted(widget);
    AkieGUI_Widget_MarkDirty(widget);
}

/**
 * @brief 调整控件图层 Z 序（若已在管理器中则自动重排并标脏）
 */
void AkieGUI_Widget_SetZOrder(AkieGUI_Widget_T *widget, int16_t z_order) {
    if (!widget) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }
    if (widget->z_order == z_order) return;

    widget->z_order = z_order;
    if (prv_list_unlink(widget)) {
        prv_list_insert_sorted(widget);
        AkieGUI_Widget_MarkDirty(widget);
    }
}

/**
 * @brief 获取控件当前 Z 序
 */
int16_t AkieGUI_Widget_GetZOrder(const AkieGUI_Widget_T *widget) {
    return widget ? widget->z_order : 0;
}

/**
 * @brief 获取当前管理器中的控件总数
 */
uint32_t AkieGUI_Widget_GetCount(void) {
    return g_widget_list.count;
}

/**
 * @brief 备份当前 draw_fb 作为静态背景
 */
void AkieGUI_BackupBackground(void) {
    void *fb = AkieGUI_GetDrawFB();
    if (fb == NULL || g_akiegui.fb_size == 0u) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }
    if (g_backup_fb != NULL) {
        AkieGUI_MemFree(g_backup_fb);
        g_backup_fb = NULL;
    }
    g_backup_fb = (uint8_t *)AkieGUI_MemAlloc(g_akiegui.fb_size);
    if (!g_backup_fb) {
        AKIEGUI_FATAL_ERROR(AKIEGUI_ERR_MEMORY, AKIEGUI_ERR_CTX_TASK);
        return;
    }
    memcpy(g_backup_fb, fb, g_akiegui.fb_size);
}

/**
 * @brief 恢复背景区域到屏幕（保留兼容旧接口）
 */
void AkieGUI_RestoreBackgroundArea(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    uint32_t fb_width;
    uint32_t fb_height;
    uint32_t x1, y1;
    uint32_t bytes_per_pixel;
    uint32_t offset;

    if (!g_backup_fb) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    fb_width = g_akiegui.fb_width;
    fb_height = g_akiegui.fb_height;
    if (fb_width == 0u || fb_height == 0u || w == 0u || h == 0u) return;
    if (x >= fb_width || y >= fb_height) return;

    x1 = (uint32_t)x + w;
    y1 = (uint32_t)y + h;
    if (x1 > fb_width) x1 = fb_width;
    if (y1 > fb_height) y1 = fb_height;
    if (x1 <= x || y1 <= y) return;

    bytes_per_pixel = g_akiegui.fb_bpp / 8u;
    offset = ((uint32_t)y * fb_width + x) * bytes_per_pixel;
    AkieGUI_SendRegion(x, y, (uint16_t)(x1 - x), (uint16_t)(y1 - y),
                       g_backup_fb + offset);
}

/**
 * @brief 从管理器移除控件（保持其余控件 Z 序稳定，并将旧区域标脏以便擦除）
 */
void AkieGUI_Widget_Remove(AkieGUI_Widget_T *widget) {
    if (!widget) return;

    if (prv_list_unlink(widget)) {
        if (widget->has_prev) {
            prv_dirty_union_rect(widget->prev_x, widget->prev_y,
                                 widget->prev_w, widget->prev_h);
        } else {
            prv_dirty_union_rect(widget->x, widget->y, widget->w, widget->h);
        }
        widget->dirty = 0u;
        widget->has_prev = 0u;
    }
}

/**
 * @brief 从管理器移除所有控件（将旧区域标脏以便擦除，保留控件自身 VISIBLE 状态）
 */
void AkieGUI_Widget_RemoveAll(void) {
    AkieGUI_Widget_T *cur = g_widget_list.head;
    while (cur != NULL) {
        AkieGUI_Widget_T *next = cur->next;
        if (cur->has_prev) {
            prv_dirty_union_rect(cur->prev_x, cur->prev_y, cur->prev_w, cur->prev_h);
        } else {
            prv_dirty_union_rect(cur->x, cur->y, cur->w, cur->h);
        }
        cur->next = NULL;
        cur->dirty = 0u;
        cur->has_prev = 0u;
        cur = next;
    }
    g_widget_list.head = NULL;
    g_widget_list.count = 0u;
}

/**
 * @brief 标记控件脏，并将「旧包围盒 ∪ 当前包围盒」并入全局脏矩形
 */
void AkieGUI_Widget_MarkDirty(AkieGUI_Widget_T *widget) {
    if (!widget) return;

    widget->dirty = 1u;
    if (widget->has_prev) {
        prv_dirty_union_rect(widget->prev_x, widget->prev_y,
                             widget->prev_w, widget->prev_h);
    }
    prv_dirty_union_rect(widget->x, widget->y, widget->w, widget->h);
}

/**
 * @brief 手动扩展全局脏矩形
 */
void AkieGUI_Widget_MarkRegionDirty(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    prv_dirty_union_rect(x, y, w, h);
}

/**
 * @brief 清除全局脏矩形（当清除区域完全覆盖脏矩形时重置）
 */
void AkieGUI_Widget_ClearDirtyRegion(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    uint32_t clear_right, clear_bottom;

    if (w == 0u || h == 0u || prv_dirty_is_empty()) return;

    clear_right = (uint32_t)x + w;
    clear_bottom = (uint32_t)y + h;

    if (clear_right <= g_dirty.min_x || x >= g_dirty.max_x) return;
    if (clear_bottom <= g_dirty.min_y || y >= g_dirty.max_y) return;

    if (x <= g_dirty.min_x && clear_right >= g_dirty.max_x &&
        y <= g_dirty.min_y && clear_bottom >= g_dirty.max_y) {
        AkieGUI_Widget_T *w;
        for (w = g_widget_list.head; w != NULL; w = w->next) {
            if (w->dirty && prv_widget_intersects(w, x, y,
                    (uint16_t)(clear_right > 0xFFFFu ? 0xFFFFu : clear_right),
                    (uint16_t)(clear_bottom > 0xFFFFu ? 0xFFFFu : clear_bottom))) {
                w->dirty = 0u;
            }
        }
        prv_dirty_reset();
    }
}

/**
 * @brief DWM 脏区合成并提交整帧
 */
void AkieGUI_Widget_DrawDirtyAll(void) {
    if (prv_compose_dirty_region(NULL, NULL, NULL, NULL)) {
        AkieGUI_Commit();
    }
}

/**
 * @brief 强制全屏按 Z 序重绘所有可见控件并提交
 */
void AkieGUI_Widget_RedrawAll(void) {
    void *fb = AkieGUI_GetDrawFB();
    uint16_t fb_w = (uint16_t)g_akiegui.fb_width;
    uint16_t fb_h = (uint16_t)g_akiegui.fb_height;
    AkieGUI_Widget_T *w;

    if (fb == NULL || fb_w == 0u || fb_h == 0u) return;

    akiegui_draw_reset_clip();
    prv_clear_dirty_background(fb, 0u, 0u, fb_w, fb_h);

    for (w = g_widget_list.head; w != NULL; w = w->next) {
        if ((w->state & AKIEGUI_STATE_VISIBLE) && w->draw != NULL &&
            w->w > 0u && w->h > 0u) {
            w->draw(w, fb);
            w->prev_x = w->x;
            w->prev_y = w->y;
            w->prev_w = w->w;
            w->prev_h = w->h;
            w->has_prev = 1u;
            w->dirty = 0u;
        } else {
            w->dirty = 0u;
            w->has_prev = 0u;
        }
    }

    prv_dirty_reset();
    AkieGUI_Commit();
}

/**
 * @brief DWM 脏区合成并仅提交脏矩形区域到屏幕
 */
void AkieGUI_Widget_RedrawDirtyRegion(void) {
    uint16_t dx, dy, dw, dh;
    if (prv_compose_dirty_region(&dx, &dy, &dw, &dh)) {
        AkieGUI_CommitRegion(dx, dy, dw, dh);
    }
}

/**
 * @brief 控件点击测试（按 Z 序自顶向下命中：最上层可见且有回调的控件优先）
 */
AkieGUI_Widget_T* AkieGUI_Widget_HitTest(uint16_t x, uint16_t y) {
    AkieGUI_Widget_T *w = g_widget_list.head;
    AkieGUI_Widget_T *hit = NULL;

    while (w != NULL) {
        if ((w->state & AKIEGUI_STATE_VISIBLE) &&
            (w->state & AKIEGUI_STATE_ENABLED) &&
            w->on_click != NULL) {
            if (x >= w->x && x < (uint32_t)w->x + w->w &&
                y >= w->y && y < (uint32_t)w->y + w->h) {
                hit = w; /* 链表按 Z 序升序，后匹配者层级更高 */
            }
        }
        w = w->next;
    }
    return hit;
}

/**
 * @brief 移动控件（自动将旧位置与新位置并入脏矩形）
 */
void AkieGUI_Widget_Move(AkieGUI_Widget_T *widget, uint16_t new_x, uint16_t new_y) {
    if (!widget) return;

    if (widget->has_prev) {
        prv_dirty_union_rect(widget->prev_x, widget->prev_y,
                             widget->prev_w, widget->prev_h);
    } else {
        prv_dirty_union_rect(widget->x, widget->y, widget->w, widget->h);
    }

    widget->x = new_x;
    widget->y = new_y;
    AkieGUI_Widget_MarkDirty(widget);
}
