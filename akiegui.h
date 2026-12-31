/* ============= akiegui.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 主头文件
 * 
 * 包含全部API：
 *   - 内存管理
 *   - 帧缓冲操作
 *   - TE同步控制
 *   - 退出与错误处理
 * 
 * 用户程序只需 #include "akiegui.h"
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 * 修改部分: 量子白羊 <2829478110@qq.com>
 */
#ifndef __AKIEGUI_H__
#define __AKIEGUI_H__

#ifdef __cplusplus
extern "C" {
#endif

/* 单头文件包含全部 */
#include "akiegui_config.h"
#include "akiegui_memory.h"
#include "akiegui_error.h"
#include "akiegui_core.h"
#include "akiegui_font.h"
#include "akiegui_color.h"
#include "akiegui_draw.h"
#include "akiegui_widget.h"
#include "akiegui_button.h"
#include "akiegui_image.h"
#include "akiegui_label.h"
#include "akiegui_progress.h"
#include "akiegui_panel.h"
#include "akiegui_badge.h"
#include "akiegui_number_input.h"
#include "akiegui_table.h"
#include "akiegui_canvas.h"

#ifdef __cplusplus
}
#endif

/* 版本信息 */
#define AKIEGUI_VERSION_MAJOR    0
#define AKIEGUI_VERSION_MINOR    9
#define AKIEGUI_VERSION_PATCH    0

#endif
