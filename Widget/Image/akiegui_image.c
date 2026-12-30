/* ============= akiegui_image.c ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 图像控件
 *
 * 绘制时先把目标矩形裁剪到屏幕范围，屏幕外的控件不会越界写帧缓冲。
 * 缩放使用整数步进（不再使用 float，M0/M3 上无软浮点开销）。
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 * 修改部分: 量子白羊 <2829478110@qq.com>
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
    AkieGUI_Image_Info_T img_info;      /* 原始 RGB888 信息 */
    uint8_t need_scale;                  /* 是否需要缩放（1=是，0=否）*/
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

/* 把控件矩形裁剪到当前绘制裁剪区（屏幕 ∩ clip） */
static int clip_pixel_rect(int32_t *x0, int32_t *y0, int32_t *x1, int32_t *y1) {
    uint16_t cx0, cy0, cx1, cy1;

    if (!akiegui_draw_get_clip(&cx0, &cy0, &cx1, &cy1)) return 0;
    if (*x0 < (int32_t)cx0) *x0 = (int32_t)cx0;
    if (*y0 < (int32_t)cy0) *y0 = (int32_t)cy0;
    if (*x1 > (int32_t)cx1) *x1 = (int32_t)cx1;
    if (*y1 > (int32_t)cy1) *y1 = (int32_t)cy1;
    return (*x1 > *x0) && (*y1 > *y0);
}

/**
  * @brief	绘制图片（不缩放，原尺寸居中），目标区域裁剪到屏幕内
  */
static void draw_image_no_scale(void *fb, AkieGUI_Widget_T *widget, Image_Private *priv) {
    AkieGUI_Image_Info_T *info = &priv->img_info;
    uint32_t fb_width = g_akiegui.fb_width;
    int32_t draw_w, draw_h, start_x, start_y;
    int32_t x0, y0, x1, y1;
    int32_t src_x0, src_y0;
    int32_t dx, dy;

    if (info->data == NULL || info->width == 0u || info->height == 0u) return;
    if (widget->w == 0u || widget->h == 0u) return;

    draw_w = (widget->w < info->width) ? (int32_t)widget->w : (int32_t)info->width;
    draw_h = (widget->h < info->height) ? (int32_t)widget->h : (int32_t)info->height;

    start_x = (int32_t)widget->x + ((int32_t)widget->w - draw_w) / 2;
    start_y = (int32_t)widget->y + ((int32_t)widget->h - draw_h) / 2;

    x0 = start_x;
    y0 = start_y;
    x1 = start_x + draw_w;
    y1 = start_y + draw_h;
    if (!clip_pixel_rect(&x0, &y0, &x1, &y1)) return;

    src_x0 = x0 - start_x;
    src_y0 = y0 - start_y;

#if AkieGUI_LCD_BPP == 16
    uint16_t *fb16 = (uint16_t *)fb;
    for (dy = 0; dy < (y1 - y0); dy++) {
        for (dx = 0; dx < (x1 - x0); dx++) {
            akiegui_color_t color = get_pixel(info->data,
                                              (uint16_t)(src_x0 + dx),
                                              (uint16_t)(src_y0 + dy),
                                              info->width);
            fb16[(uint32_t)(y0 + dy) * fb_width + (uint32_t)(x0 + dx)] = color;
        }
    }
#else
    uint32_t *fb32 = (uint32_t *)fb;
    for (dy = 0; dy < (y1 - y0); dy++) {
        for (dx = 0; dx < (x1 - x0); dx++) {
            akiegui_color_t color = get_pixel(info->data,
                                              (uint16_t)(src_x0 + dx),
                                              (uint16_t)(src_y0 + dy),
                                              info->width);
            uint32_t fb_idx = (uint32_t)(y0 + dy) * fb_width + (uint32_t)(x0 + dx);
#if AkieGUI_LCD_BPP == 32 && AKIEGUI_ENABLE_BLEND
            fb32[fb_idx] = alpha_blend(fb32[fb_idx], color);
#else
            fb32[fb_idx] = color;
#endif
        }
    }
#endif
}

/**
  * @brief	绘制图片（最近邻整数缩放），目标区域裁剪到屏幕内
  */
static void draw_image_scaled(void *fb, AkieGUI_Widget_T *widget, Image_Private *priv) {
    AkieGUI_Image_Info_T *info = &priv->img_info;
    uint32_t fb_width = g_akiegui.fb_width;
    int32_t x0, y0, x1, y1;
    int32_t dx, dy;
    uint32_t src_w, src_h;

    if (info->data == NULL || info->width == 0u || info->height == 0u) return;
    if (widget->w == 0u || widget->h == 0u) return;

    x0 = (int32_t)widget->x;
    y0 = (int32_t)widget->y;
    x1 = x0 + (int32_t)widget->w;
    y1 = y0 + (int32_t)widget->h;
    if (!clip_pixel_rect(&x0, &y0, &x1, &y1)) return;

    src_w = info->width;
    src_h = info->height;

#if AkieGUI_LCD_BPP == 16
    uint16_t *fb16 = (uint16_t *)fb;
    for (dy = y0; dy < y1; dy++) {
        uint32_t sy = ((uint32_t)(dy - (int32_t)widget->y) * src_h) / widget->h;
        if (sy >= src_h) sy = src_h - 1u;
        for (dx = x0; dx < x1; dx++) {
            uint32_t sx = ((uint32_t)(dx - (int32_t)widget->x) * src_w) / widget->w;
            akiegui_color_t color;
            if (sx >= src_w) sx = src_w - 1u;
            color = get_pixel(info->data, (uint16_t)sx, (uint16_t)sy, info->width);
            fb16[(uint32_t)dy * fb_width + (uint32_t)dx] = color;
        }
    }
#else
    uint32_t *fb32 = (uint32_t *)fb;
    for (dy = y0; dy < y1; dy++) {
        uint32_t sy = ((uint32_t)(dy - (int32_t)widget->y) * src_h) / widget->h;
        if (sy >= src_h) sy = src_h - 1u;
        for (dx = x0; dx < x1; dx++) {
            uint32_t sx = ((uint32_t)(dx - (int32_t)widget->x) * src_w) / widget->w;
            akiegui_color_t color;
            uint32_t fb_idx;
            if (sx >= src_w) sx = src_w - 1u;
            color = get_pixel(info->data, (uint16_t)sx, (uint16_t)sy, info->width);
            fb_idx = (uint32_t)dy * fb_width + (uint32_t)dx;
#if AkieGUI_LCD_BPP == 32 && AKIEGUI_ENABLE_BLEND
            fb32[fb_idx] = alpha_blend(fb32[fb_idx], color);
#else
            fb32[fb_idx] = color;
#endif
        }
    }
#endif
}

/**
  * @brief	图片绘制函数
  */
static void image_draw(AkieGUI_Widget_T *widget, void *fb) {
    Image_Private *priv = (Image_Private *)widget->priv;

    widget->dirty = 0;
    if (priv->img_info.data == NULL) return;  /* 没有图片数据 */

    if (priv->need_scale) {
        draw_image_scaled(fb, widget, priv);
    } else {
        draw_image_no_scale(fb, widget, priv);
    }
}

/**
  * @brief	创建图片控件
  */
AkieGUI_Widget_T* AkieGUI_Image_Create(
    uint16_t x, uint16_t y,
    uint16_t w, uint16_t h,
    AkieGUI_Image_Info_T *img_info
) {
    AkieGUI_Widget_T *widget;
    Image_Private *priv;

    if (g_image_count >= MAX_IMAGES) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return NULL;
    }

    widget = &g_images[g_image_count].widget;
    priv = &g_images[g_image_count].priv;

    memset(widget, 0, sizeof(AkieGUI_Widget_T));
    memset(priv, 0, sizeof(Image_Private));

    if (img_info) {
        memcpy(&priv->img_info, img_info, sizeof(AkieGUI_Image_Info_T));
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
  */
void AkieGUI_Image_SetData(
    AkieGUI_Widget_T *widget,
    AkieGUI_Image_Info_T *img_info
) {
    Image_Private *priv;

    if (!widget || widget->type != AKIEGUI_WIDGET_IMAGE || !img_info) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    priv = (Image_Private *)widget->priv;
    memcpy(&priv->img_info, img_info, sizeof(AkieGUI_Image_Info_T));

    priv->need_scale = 0;
    if (img_info->width != widget->w || img_info->height != widget->h) {
        priv->need_scale = 1;
    }

    widget->dirty = 1;
}

void AkieGUI_Image_DeInit(void) {
    g_image_count = 0;
}
