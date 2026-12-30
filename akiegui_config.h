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
 * 支持 16 / 24 / 32bpp；配置宏统一为全大写 AKIEGUI_*（保留旧驼峰宏名兼容）。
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
#if !defined(AKIEGUI_LCD_WIDTH) && defined(AkieGUI_LCD_WIDTH)
#define AKIEGUI_LCD_WIDTH   AkieGUI_LCD_WIDTH
#endif
#ifndef AKIEGUI_LCD_WIDTH
#define AKIEGUI_LCD_WIDTH   320        /* 显示屏宽度方向像素 */
#endif

#if !defined(AKIEGUI_LCD_HEIGHT) && defined(AkieGUI_LCD_HEIGHT)
#define AKIEGUI_LCD_HEIGHT  AkieGUI_LCD_HEIGHT
#endif
#ifndef AKIEGUI_LCD_HEIGHT
#define AKIEGUI_LCD_HEIGHT  240        /* 显示屏高度方向像素 */
#endif

#if !defined(AKIEGUI_LCD_BPP) && defined(AkieGUI_LCD_BPP)
#define AKIEGUI_LCD_BPP     AkieGUI_LCD_BPP
#endif
#ifndef AKIEGUI_LCD_BPP
#define AKIEGUI_LCD_BPP     16         /* 显示屏像素位深：16、24 或 32 */
#endif

#if (AKIEGUI_LCD_WIDTH < 1) || (AKIEGUI_LCD_HEIGHT < 1)
#error "AkieGUI: AKIEGUI_LCD_WIDTH/HEIGHT must be >= 1"
#endif

#if (AKIEGUI_LCD_BPP != 16) && (AKIEGUI_LCD_BPP != 24) && (AKIEGUI_LCD_BPP != 32)
#error "AkieGUI: AKIEGUI_LCD_BPP must be 16, 24, or 32"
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

/* ============= FreeRTOS 默认配置 ============= */
#if !defined(AKIEGUI_USE_FREERTOS) && defined(AkieGUI_USE_FREERTOS)
#define AKIEGUI_USE_FREERTOS AkieGUI_USE_FREERTOS
#endif
#ifndef AKIEGUI_USE_FREERTOS
#define AKIEGUI_USE_FREERTOS 0
#endif

/* ============= TE模式配置 ============= */
#ifndef AKIEGUI_KE_NO_TE
#define AKIEGUI_KE_NO_TE     0         /* 不等待TE，发送完即继续 */
#endif
#ifndef AKIEGUI_KE_TE_EN
#define AKIEGUI_KE_TE_EN     1         /* 等待TE，任何传输完成通知 */
#endif

#if !defined(AKIEGUI_TE_MODE) && defined(AkieGUI_TE_MODE)
#define AKIEGUI_TE_MODE      AkieGUI_TE_MODE
#endif
#ifndef AKIEGUI_TE_MODE
#define AKIEGUI_TE_MODE      AKIEGUI_KE_NO_TE /* 0=不等待, 1=等待 */
#endif

/* ============= 双缓冲模式配置 ============= */
#ifndef AKIEGUI_NO_DOUBLE_BUFFER
#define AKIEGUI_NO_DOUBLE_BUFFER    0  /* 使用单缓冲模式 */
#endif
#ifndef AKIEGUI_DOUBLE_BUFFER_EN
#define AKIEGUI_DOUBLE_BUFFER_EN    1  /* 使用双缓冲模式 */
#endif

#if !defined(AKIEGUI_DOUBLE_BUFFER_MODE) && defined(AkieGUI_DOUBLE_BUFFER_MODE)
#define AKIEGUI_DOUBLE_BUFFER_MODE  AkieGUI_DOUBLE_BUFFER_MODE
#endif
#ifndef AKIEGUI_DOUBLE_BUFFER_MODE
#define AKIEGUI_DOUBLE_BUFFER_MODE  AKIEGUI_NO_DOUBLE_BUFFER
#endif

/* ============= 显存位置配置（仅供用户驱动层参考，库内部不直接使用） ============= */
#ifndef AKIEGUI_MEM_INTERNAL
#define AKIEGUI_MEM_INTERNAL        0  /* 内部RAM（参考常量） */
#endif
#ifndef AKIEGUI_MEM_EXTERNAL
#define AKIEGUI_MEM_EXTERNAL        1  /* 外部SDRAM（参考常量） */
#endif

#if !defined(AKIEGUI_MEM_TYPE) && defined(AkieGUI_MEM_TYPE)
#define AKIEGUI_MEM_TYPE            AkieGUI_MEM_TYPE
#endif
#ifndef AKIEGUI_MEM_TYPE
#define AKIEGUI_MEM_TYPE            AKIEGUI_MEM_INTERNAL /* 0=内部RAM, 1=外部SDRAM（仅供驱动参考） */
#endif

#if AKIEGUI_MEM_TYPE == AKIEGUI_MEM_EXTERNAL
#if !defined(AKIEGUI_MEM_ADDR) && defined(AkieGUI_MEM_ADDR)
#define AKIEGUI_MEM_ADDR            AkieGUI_MEM_ADDR
#endif
#ifndef AKIEGUI_MEM_ADDR
#define AKIEGUI_MEM_ADDR            0xC0000000 /* 外部显存基址（仅供用户驱动参考） */
#endif
#endif

/* ============= 旧驼峰宏名兼容别名 ============= */
#ifndef AkieGUI_LCD_WIDTH
#define AkieGUI_LCD_WIDTH           AKIEGUI_LCD_WIDTH
#endif
#ifndef AkieGUI_LCD_HEIGHT
#define AkieGUI_LCD_HEIGHT          AKIEGUI_LCD_HEIGHT
#endif
#ifndef AkieGUI_LCD_BPP
#define AkieGUI_LCD_BPP             AKIEGUI_LCD_BPP
#endif
#ifndef AkieGUI_USE_FREERTOS
#define AkieGUI_USE_FREERTOS        AKIEGUI_USE_FREERTOS
#endif
#ifndef AkieGUI_KE_NO_TE
#define AkieGUI_KE_NO_TE            AKIEGUI_KE_NO_TE
#endif
#ifndef AkieGUI_KE_TE_EN
#define AkieGUI_KE_TE_EN            AKIEGUI_KE_TE_EN
#endif
#ifndef AkieGUI_TE_MODE
#define AkieGUI_TE_MODE             AKIEGUI_TE_MODE
#endif
#ifndef AkieGUI_NO_DOUBLE_BUFFER
#define AkieGUI_NO_DOUBLE_BUFFER    AKIEGUI_NO_DOUBLE_BUFFER
#endif
#ifndef AkieGUI_DOUBLE_BUFFER_EN
#define AkieGUI_DOUBLE_BUFFER_EN    AKIEGUI_DOUBLE_BUFFER_EN
#endif
#ifndef AkieGUI_DOUBLE_BUFFER_MODE
#define AkieGUI_DOUBLE_BUFFER_MODE  AKIEGUI_DOUBLE_BUFFER_MODE
#endif
#ifndef AkieGUI_MEM_INTERNAL
#define AkieGUI_MEM_INTERNAL        AKIEGUI_MEM_INTERNAL
#endif
#ifndef AkieGUI_MEM_EXTERNAL
#define AkieGUI_MEM_EXTERNAL        AKIEGUI_MEM_EXTERNAL
#endif
#ifndef AkieGUI_MEM_TYPE
#define AkieGUI_MEM_TYPE            AKIEGUI_MEM_TYPE
#endif
#if (AKIEGUI_MEM_TYPE == AKIEGUI_MEM_EXTERNAL) && !defined(AkieGUI_MEM_ADDR)
#define AkieGUI_MEM_ADDR            AKIEGUI_MEM_ADDR
#endif

#endif
