/* ============= akiegui_image.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 图像控件
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#ifndef __AKIEGUI_IMAGE_H__
#define __AKIEGUI_IMAGE_H__

#include "akiegui_widget.h"
#include "akiegui_color.h"

/* 图片信息结构体 - 数据格式固定为 ARGB8888 (A,R,G,B 字节顺序，每像素 4 字节) */
typedef struct {
    uint16_t width;
    uint16_t height;
    const void* data;           /* ARGB8888 数据指针 (A,R,G,B 顺序) */
    uint32_t data_size;         /* 数据大小（字节，至少 width * height * 4） */
} AkieGUI_Image_Info_T;

/* 创建图片控件 */
AkieGUI_Widget_T* AkieGUI_Image_Create(
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    AkieGUI_Image_Info_T *img_info
);

/* 更新图片内容 */
void AkieGUI_Image_SetData(
    AkieGUI_Widget_T *img,
    AkieGUI_Image_Info_T *img_info
);

/* 重置图片静态池（AkieGUI_Exit 内部使用） */
void AkieGUI_Image_DeInit(void);

#endif