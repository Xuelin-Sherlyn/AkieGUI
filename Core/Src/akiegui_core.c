/* ============= akiegui_core.c ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 图形核心实现
 * 
 * 实现帧缓冲的初始化：
 *   - 计算缓冲区大小
 *   - 分配内存（通过memory层）
 *   - 设置双缓冲/单缓冲模式
 * 
 * 其他操作都在头文件中内联实现
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 * 修改部分: 量子白羊 <2829478110@qq.com>
 */
#include "akiegui.h"
#include "akiegui_core.h"
#include "akiegui_config.h"
#include "akiegui_memory.h"
#include "akiegui_touch.h"
#include "stdint.h"
#include "stddef.h"

/* 全局实例定义 */
AkieGUI_T g_akiegui = {
#if AKIEGUI_TE_MODE == AKIEGUI_KE_TE_EN
    .te_pending = 0,
#endif
    .send_frame = NULL,
    .send_region = NULL,
    .fb1 = NULL,
    .fb2 = NULL,
    .draw_fb = NULL,
    .disp_fb = NULL,
    .fb_width = 0,
    .fb_height = 0,
    .fb_bpp = 0,
    .fb_size = 0,
    .double_buffer = 0,
    .screen_width = 0,
    .screen_height = 0,
    .screen_bpp = 0,
    .user_data = NULL
};

static AkieGUI_Widget_T *g_touch_down_widget = NULL;
static uint8_t g_fb_owned = 0;   /* 帧缓冲是否由 FBInit 分配 */

/**
 * @brief 初始化帧缓冲
 * @retval 0成功；负值失败
 */
int AkieGUI_FBInit(void) {
    if (g_akiegui.fb1) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_INIT, AKIEGUI_ERR_CTX_TASK);
        return -3;  /* 已初始化，避免重复分配 */
    }

    /* 计算帧缓冲大小 */
    uint32_t bytes_per_pixel = AKIEGUI_LCD_BPP / 8;
    if (bytes_per_pixel == 0) bytes_per_pixel = 2;  /* 默认RGB565 */
    
    uint32_t fb_size = AKIEGUI_LCD_WIDTH * AKIEGUI_LCD_HEIGHT * bytes_per_pixel;
    fb_size = AKIEGUI_ALIGN_UP(fb_size, AKIEGUI_ALIGN);
    
    /* 分配缓冲区1 */
    g_akiegui.fb1 = (uint8_t*)AkieGUI_MemAllocAlign(fb_size, 32);
    if (!g_akiegui.fb1) {
        AKIEGUI_FATAL_ERROR(AKIEGUI_ERR_MEMORY, AKIEGUI_ERR_CTX_TASK);
        return -1;
    }
    
    /* 分配缓冲区2（如果需要）*/
    if (AKIEGUI_DOUBLE_BUFFER_MODE) {
        g_akiegui.fb2 = (uint8_t*)AkieGUI_MemAllocAlign(fb_size, 32);
        if (!g_akiegui.fb2) {
            AkieGUI_MemFree(g_akiegui.fb1);
            g_akiegui.fb1 = NULL;
            AKIEGUI_FATAL_ERROR(AKIEGUI_ERR_MEMORY, AKIEGUI_ERR_CTX_TASK);
            return -2;
        }
        g_akiegui.draw_fb = g_akiegui.fb1;
        g_akiegui.disp_fb = g_akiegui.fb2;
    } else {
        g_akiegui.fb2 = NULL;
        g_akiegui.draw_fb = g_akiegui.fb1;
        g_akiegui.disp_fb = g_akiegui.fb1;
    }
    
    /* 保存参数 */
    g_akiegui.fb_width = AKIEGUI_LCD_WIDTH;
    g_akiegui.fb_height = AKIEGUI_LCD_HEIGHT;
    g_akiegui.fb_bpp = AKIEGUI_LCD_BPP;
    g_akiegui.fb_size = fb_size;
    g_akiegui.double_buffer = AKIEGUI_DOUBLE_BUFFER_MODE;
    g_akiegui.screen_width = AKIEGUI_LCD_WIDTH;
    g_akiegui.screen_height = AKIEGUI_LCD_HEIGHT;
    g_akiegui.screen_bpp = AKIEGUI_LCD_BPP;
    g_fb_owned = 1;
    
    return 0;
}

/**
 * @brief 释放帧缓冲并清空显示状态
 */
int AkieGUI_FBDeInit(void) {
    if (g_fb_owned) {
        if (g_akiegui.fb1) AkieGUI_MemFree(g_akiegui.fb1);
        if (g_akiegui.fb2) AkieGUI_MemFree(g_akiegui.fb2);
    }

    g_akiegui.fb1 = NULL;
    g_akiegui.fb2 = NULL;
    g_akiegui.draw_fb = NULL;
    g_akiegui.disp_fb = NULL;
    g_akiegui.fb_width = 0;
    g_akiegui.fb_height = 0;
    g_akiegui.fb_bpp = 0;
    g_akiegui.fb_size = 0;
    g_akiegui.double_buffer = 0;
    g_akiegui.screen_width = 0;
    g_akiegui.screen_height = 0;
    g_akiegui.screen_bpp = 0;
    g_touch_down_widget = NULL;
    g_fb_owned = 0;
    return 0;
}

void AkieGUI_ProcessTouch(void) {
    uint16_t x, y;
    uint8_t pressed;
    static uint8_t last_pressed = 0;

    akiegui_touch_read(&x, &y, &pressed);

    if (pressed && !last_pressed) {
        // 按下：记录命中的控件
        g_touch_down_widget = AkieGUI_Widget_HitTest(x, y);
        if (g_touch_down_widget) {
            g_touch_down_widget->state |= AKIEGUI_STATE_PRESSED;
            AkieGUI_Widget_MarkDirty(g_touch_down_widget);
            AkieGUI_Widget_RedrawDirtyRegion();   // 或只刷新脏控件
            if(g_touch_down_widget->on_click)
            {
                g_touch_down_widget->on_click(g_touch_down_widget);
            }
        }
    } else if(!pressed && last_pressed) {
        // 抬起：触发 click（如果按下和抬起是同一个控件）
        if (g_touch_down_widget) {
            if (g_touch_down_widget->on_release) {
                g_touch_down_widget->on_release(g_touch_down_widget);
            }
            g_touch_down_widget->state &= ~AKIEGUI_STATE_PRESSED;
            AkieGUI_Widget_MarkDirty(g_touch_down_widget);
            AkieGUI_Widget_RedrawDirtyRegion();
            g_touch_down_widget = NULL;
        }
    }else {
        return;
    }
    last_pressed = pressed;
}
