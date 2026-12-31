/* ============= akiegui_table.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 轻量数据表格控件（固定静态网格，零动态堆分配，支持单元格局部标脏）
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#ifndef __AKIEGUI_TABLE_H__
#define __AKIEGUI_TABLE_H__

#include "akiegui_color.h"
#include "akiegui_widget.h"
#include "akiegui_font.h"

#ifndef AKIEGUI_TABLE_MAX_ROWS
#define AKIEGUI_TABLE_MAX_ROWS 6
#endif

#ifndef AKIEGUI_TABLE_MAX_COLS
#define AKIEGUI_TABLE_MAX_COLS 4
#endif

#ifndef AKIEGUI_TABLE_CELL_LEN
#define AKIEGUI_TABLE_CELL_LEN 16
#endif

/**
 * @brief 创建轻量数据表格控件（第 0 行为默认表头行）
 */
AkieGUI_Widget_T* AkieGUI_Table_Create(
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    uint8_t  rows,
    uint8_t  cols,
    uint32_t text_color,
    uint32_t bg_color,
    uint32_t grid_color,
    pFONT   *font
);

/**
 * @brief 设置表头（第 0 行）文字色与背景色（与全库一致：先前景后背景）
 */
void AkieGUI_Table_SetHeaderStyle(
    AkieGUI_Widget_T *table,
    uint32_t header_text_color,
    uint32_t header_bg
);

/**
 * @brief 可选自定义每列像素宽度（传 NULL、数量不足或任一列宽为 0 时整表恢复等宽均分）
 */
void AkieGUI_Table_SetColWidths(
    AkieGUI_Widget_T *table,
    const uint16_t *widths,
    uint8_t count
);

/**
 * @brief 更新指定单元格文本（内容无变化早退，变化时仅标脏该单元格区域）
 */
void AkieGUI_Table_SetCell(
    AkieGUI_Widget_T *table,
    uint8_t row,
    uint8_t col,
    const char *text
);

/* 重置表格静态池（AkieGUI_Exit 内部使用） */
void AkieGUI_Table_DeInit(void);

#endif
