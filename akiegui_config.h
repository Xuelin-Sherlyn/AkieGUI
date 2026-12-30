/* ============= akiegui_config.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 用户配置文件
 *
 * 在这里配置：
 *   - 屏幕参数（宽/高/色深）
 *   - 功能开关（FreeRTOS/TE/双缓冲）
 *   - 硬件布局（内部RAM/外部SDRAM）
 *
 * 所有配置项均可用 `-D` 编译选项覆盖（Issue 0004）。
 * 注意：AkieGUI 当前只支持 16/32bpp；24bpp 会编译期报错，避免静默写越界。
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 * 修改部分: 量子白羊 <2829478110@qq.com>
 */
#ifndef __AKIEGUI_CONFIG_H__
#define __AKIEGUI_CONFIG_H__

/*======== 把外置配置的头文件在这引用 ========*/

/*==========================================*/

/* ============= 显示屏参数配置 ============= */
#ifndef AkieGUI_LCD_WIDTH
#define AkieGUI_LCD_WIDTH   320        /* 显示屏宽度方向像素 */
#endif
#ifndef AkieGUI_LCD_HEIGHT
#define AkieGUI_LCD_HEIGHT  240        /* 显示屏高度方向像素 */
#endif
#ifndef AkieGUI_LCD_BPP
#define AkieGUI_LCD_BPP     16         /* 显示屏像素位深：16 或 32 */
#endif

#if (AkieGUI_LCD_WIDTH < 1) || (AkieGUI_LCD_HEIGHT < 1)
#error "AkieGUI: AkieGUI_LCD_WIDTH/HEIGHT must be >= 1"
#endif

#if (AkieGUI_LCD_BPP != 16) && (AkieGUI_LCD_BPP != 32)
#error "AkieGUI: AkieGUI_LCD_BPP must be 16 or 32 (24bpp is not supported yet)"
#endif

/* ============= 错误位置追踪配置 ============= */
/* 0=精简模式（默认，零文件/函数名字符串开销，适合小 Flash MCU）
 * 1=追踪模式（OnError 附带 file / func / line 源码位置，适合调试） */
#ifndef AKIEGUI_ERROR_TRACE
#define AKIEGUI_ERROR_TRACE 0
#endif

/* ============= 颜色混合模式配置 ============= */
#ifndef AKIEGUI_ENABLE_BLEND
#define AKIEGUI_ENABLE_BLEND 0
#endif

/* FreeRTOS 默认配置 */
#ifndef AkieGUI_USE_FREERTOS
#define AkieGUI_USE_FREERTOS 0
#endif

/* ============= TE模式配置 ============= */
#ifndef AkieGUI_KE_NO_TE
#define AkieGUI_KE_NO_TE     0        /* 不等待TE，发送完即继续 */
#endif
#ifndef AkieGUI_KE_TE_EN
#define AkieGUI_KE_TE_EN     1        /* 等待TE，任何传输完成通知 */
#endif

/* 默认无TE模式，用户可在编译选项覆盖 */
#ifndef AkieGUI_TE_MODE
#define AkieGUI_TE_MODE     AkieGUI_KE_NO_TE        /* 0=不等待, 1=等待 */
#endif

/* ============= 双缓冲模式配置 ============= */
#ifndef AkieGUI_NO_DOUBLE_BUFFER
#define AkieGUI_NO_DOUBLE_BUFFER    0 /* 使用单缓冲模式 */
#endif
#ifndef AkieGUI_DOUBLE_BUFFER_EN
#define AkieGUI_DOUBLE_BUFFER_EN    1 /* 使用双缓冲模式 */
#endif

/* 默认单缓冲模式，用户可在编译选项覆盖 */
#ifndef AkieGUI_DOUBLE_BUFFER_MODE
#define AkieGUI_DOUBLE_BUFFER_MODE    AkieGUI_NO_DOUBLE_BUFFER
#endif

/* ============= 显存位置配置 ============= */
#ifndef AkieGUI_MEM_INTERNAL
#define AkieGUI_MEM_INTERNAL    0    /* 内部RAM */
#endif
#ifndef AkieGUI_MEM_EXTERNAL
#define AkieGUI_MEM_EXTERNAL    1    /* 外部SDRAM */
#endif

#ifndef AkieGUI_MEM_TYPE
#define AkieGUI_MEM_TYPE    AkieGUI_MEM_INTERNAL    /* 0=内部RAM, 1=外部SDRAM */
#endif

#if AkieGUI_MEM_TYPE == AkieGUI_MEM_EXTERNAL
#ifndef AkieGUI_MEM_ADDR
#define AkieGUI_MEM_ADDR 0xC0000000
#endif
#endif

#endif
