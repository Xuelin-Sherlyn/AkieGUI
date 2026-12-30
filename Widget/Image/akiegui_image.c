/* ============= akiegui_image.c ============= */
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
#include "akiegui_image.h"
#include "akiegui_error.h"
#include "akiegui_color.h"
#include "akiegui_draw.h"
#include <string.h>

#define MAX_IMAGES 10

/**
  * @brief	图片控件私有数据
  */
typedef struct {
    AkieGUI_Image_Info_T img_info;      /* 原始 ARGB8888 信息 */
    uint8_t need_scale;                 /* 是否需要缩放（1=是，0=否）*/
} Image_Private;

/* 静态图片池 */
static struct {
    AkieGUI_Widget_T widget;
    Image_Private priv;
} g_images[MAX_IMAGES];

static uint8_t g_image_count = 0;

/**
  * @brief	获取 ARGB8888 像素并转换为本地颜色格式
  */
static inline akiegui_color_t get_pixel(const uint8_t *data, uint16_t x, uint16_t y, uint16_t width) {
    uint32_t idx = ((uint32_t)y * width + x) * 4u;
    uint32_t argb = ((uint32_t)data[idx] << 24) |
                    ((uint32_t)data[idx + 1] << 16) |
                    ((uint32_t)data[idx + 2] << 8) |
                    (uint32_t)data[idx + 3];
    return akiegui_argb888_to_native(argb);
}

static void draw_image_no_scale(void *fb, AkieGUI_Widget_T *widget, Image_Private *priv) {
    AkieGUI_Image_Info_T *info = &priv->img_info;
    uint32_t fb_width = g_akiegui.fb_width;
    uint32_t fb_height = g_akiegui.fb_height;
    uint16_t draw_w = (widget->w < info->width) ? widget->w : info->width;
    uint16_t draw_h = (widget->h < info->height) ? widget->h : info->height;
    uint16_t start_x = widget->x + (widget->w - draw_w) / 2;
    uint16_t start_y = widget->y + (widget->h - draw_h) / 2;

    if (fb_width == 0u || fb_height == 0u || start_x >= fb_width || start_y >= fb_height) return;
    if ((uint32_t)start_x + draw_w > fb_width) draw_w = (uint16_t)(fb_width - start_x);
    if ((uint32_t)start_y + draw_h > fb_height) draw_h = (uint16_t)(fb_height - start_y);

    for (uint16_t y = 0; y < draw_h; y++) {
        for (uint16_t x = 0; x < draw_w; x++) {
            akiegui_color_t color = get_pixel(info->data, x, y, info->width);
            uint32_t fb_idx = (uint32_t)(start_y + y) * fb_width + (uint32_t)(start_x + x);
            akiegui_fb_put_pixel(fb, fb_idx, color);
        }
    }
}

static void draw_image_scaled(void *fb, AkieGUI_Widget_T *widget, Image_Private *priv) {
    AkieGUI_Image_Info_T *info = &priv->img_info;
    uint32_t fb_width = g_akiegui.fb_width;
    uint32_t fb_height = g_akiegui.fb_height;
    uint16_t draw_w, draw_h;

    if (fb_width == 0u || fb_height == 0u || widget->w == 0u || widget->h == 0u) return;
    if (widget->x >= fb_width || widget->y >= fb_height) return;

    draw_w = ((uint32_t)widget->x + widget->w > fb_width) ? (uint16_t)(fb_width - widget->x) : widget->w;
    draw_h = ((uint32_t)widget->y + widget->h > fb_height) ? (uint16_t)(fb_height - widget->y) : widget->h;

    for (uint16_t y = 0; y < draw_h; y++) {
        uint32_t src_y = ((uint32_t)y * info->height) / widget->h;
        if (src_y >= info->height) src_y = info->height - 1u;

        for (uint16_t x = 0; x < draw_w; x++) {
            uint32_t src_x = ((uint32_t)x * info->width) / widget->w;
            if (src_x >= info->width) src_x = info->width - 1u;

            akiegui_color_t color = get_pixel(info->data, (uint16_t)src_x, (uint16_t)src_y, info->width);
            uint32_t fb_idx = (uint32_t)(widget->y + y) * fb_width + (uint32_t)(widget->x + x);
            akiegui_fb_put_pixel(fb, fb_idx, color);
        }
    }
}

static void image_draw(AkieGUI_Widget_T *widget, void *fb) {
    Image_Private *priv = (Image_Private*)widget->priv;
    uint32_t min_bytes;

    widget->dirty = 0;
    if (!priv->img_info.data || priv->img_info.width == 0u || priv->img_info.height == 0u) return;
    min_bytes = (uint32_t)priv->img_info.width * (uint32_t)priv->img_info.height * 4u;
    if (priv->img_info.data_size != 0u && priv->img_info.data_size < min_bytes) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    if (priv->need_scale) {
        draw_image_scaled(fb, widget, priv);
    } else {
        draw_image_no_scale(fb, widget, priv);
    }
}

/**
  * @brief	创建图片控件
  * @param	x: 图片控件左上角 X 坐标
  * @param	y: 图片控件左上角 Y 坐标
  * @param  w: 图片控件宽度
  * @param  h: 图片控件高度
  * @param	img_info: 图片信息指针
  * @retval	AkieGUI_Widget_T实例，失败返回NULL
  */
AkieGUI_Widget_T* AkieGUI_Image_Create(
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    AkieGUI_Image_Info_T *img_info
) {
    if (g_image_count >= MAX_IMAGES) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return NULL;
    }
    
    AkieGUI_Widget_T *widget = &g_images[g_image_count].widget;
    Image_Private *priv = &g_images[g_image_count].priv;
    
    memset(widget, 0, sizeof(AkieGUI_Widget_T));
    memset(priv, 0, sizeof(Image_Private));
    
    if (img_info) {
        memcpy(&priv->img_info, img_info, sizeof(AkieGUI_Image_Info_T));
    }
    
    /* 判断是否需要缩放 */
    if (img_info) {
        if (img_info->width != w || img_info->height != h) {
            priv->need_scale = 1;
        }
    }
    
    widget->type = AKIEGUI_WIDGET_IMAGE;
    widget->x = x;
    widget->y = y;
    widget->w = w;
    widget->h = h;
    widget->state = AKIEGUI_STATE_VISIBLE | AKIEGUI_STATE_ENABLED;
    widget->dirty = 1;
    widget->draw = image_draw;
    widget->priv = priv;
    
    g_image_count++;
    return widget;
}

/**
  * @brief	更新图片内容
  * @param	img: 图片控件指针
  * @param	img_info: 新的图片信息指针
  * @retval	无
  */
void AkieGUI_Image_SetData(
    AkieGUI_Widget_T *widget,
    AkieGUI_Image_Info_T *img_info
) {
    if (!widget || widget->type != AKIEGUI_WIDGET_IMAGE || !img_info) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }
    
    Image_Private *priv = (Image_Private*)widget->priv;
    memcpy(&priv->img_info, img_info, sizeof(AkieGUI_Image_Info_T));
    
    /* 重新判断是否需要缩放 */
    priv->need_scale = 0;
    if (img_info->width != widget->w || img_info->height != widget->h) {
        priv->need_scale = 1;
    }
    
    AkieGUI_Widget_MarkDirty(widget);
}

void AkieGUI_Image_DeInit(void) {
    g_image_count = 0;
}