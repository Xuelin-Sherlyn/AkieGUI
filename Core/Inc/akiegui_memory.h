/* ============= akiegui_memory.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 内存管理器头文件
 *
 * 设计要点（v0.8.4 重写）：
 *   - 裸机使用一次性大块内存池，先适配后切分，释放时与相邻块合并；
 *   - 所有块按 AKIEGUI_MEM_ALIGN（32 字节）对齐，返回值天然满足 DMA 对齐；
 *   - MemAllocAlign 的 align 参数上限为 AKIEGUI_MEM_ALIGN；
 *   - 每个分配块前固定 32 字节块头，FreeRTOS 模式同样如此，释放时无需猜偏移。
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 * 修改部分: 量子白羊 <2829478110@qq.com>
 */
#ifndef __AKIEGUI_MEMORY_H__
#define __AKIEGUI_MEMORY_H__

#include "akiegui_config.h"
#include "akiegui_port.h"
#include <stdint.h>

/* 普通数据对齐（帧缓冲以外的数据） */
#if !defined(AKIEGUI_ALIGN) && defined(AkieGUI_ALIGN)
#define AKIEGUI_ALIGN AkieGUI_ALIGN
#endif
#ifndef AKIEGUI_ALIGN
#define AKIEGUI_ALIGN 16
#endif
#ifndef AkieGUI_ALIGN
#define AkieGUI_ALIGN AKIEGUI_ALIGN
#endif

/* 内存池统一对齐粒度：块头、块地址、返回指针都按该值对齐。
 * 帧缓冲 DMA 需要 32 字节对齐，因此取 32。 */
#ifndef AKIEGUI_MEM_ALIGN
#define AKIEGUI_MEM_ALIGN 32u
#endif

/* 每个分配块固定块头大小 */
#define AKIEGUI_MEM_HDR_SIZE 32u

/* 允许切分出的最小用户数据区；小于该值不再切分，整块返回 */
#define AKIEGUI_MEM_MIN_PAYLOAD ((uint32_t)AKIEGUI_ALIGN)

#define AKIEGUI_ALIGN_UP(x, align) \
    (((x) + (align) - 1) & ~((uintptr_t)(align) - 1))
#ifndef AkieGUI_ALIGN_UP
#define AkieGUI_ALIGN_UP(x, align) AKIEGUI_ALIGN_UP(x, align)
#endif

/* 块头：next 仅空闲块使用；magic 用于检测野指针/重复释放。
 * reserved 把 sizeof(块头) 固定为 AKIEGUI_MEM_HDR_SIZE（32 位/64 位均成立）。 */
typedef struct AkieGUI_Mem_Block {
    struct AkieGUI_Mem_Block *next;
    uint32_t size;      /* 用户数据区字节数 */
    uint32_t magic;
    uint32_t used;
    uint8_t reserved[AKIEGUI_MEM_HDR_SIZE - sizeof(void *) - 12u];
} AkieGUI_Mem_Block_T;

/* 内存管理器（裸机模式） */
typedef struct {
    uint8_t *pool_start;          /* 对齐后的池起始地址 */
    uint32_t pool_size;           /* 对齐后的池总字节数 */
    uint32_t free_size;           /* 所有空闲块“用户数据区”总字节数 */
    uint32_t used_size;           /* 所有已分配块“用户数据区”总字节数 */
    uint32_t block_count;         /* 已分配块数量 */
    AkieGUI_Mem_Block_T *free_list; /* 按地址升序的空闲链表 */
} AkieGUI_Mem_T;

/* 统一内存管理API
 *
 * AkieGUI_MemInit(start, size)：
 *   - start 可以是任意地址，内部会向上对齐到 32 字节；
 *   - 重复初始化返回 -1 并上报 AKIEGUI_ERR_INIT（不再静默成功）。
 * AkieGUI_MemAllocAlign(size, align)：
 *   - align 必须是 2 的幂且 <= AKIEGUI_MEM_ALIGN(32)，否则回退默认值/返回 NULL；
 *   - 返回指针始终按 32 字节对齐。
 */
int AkieGUI_MemInit(void *start, uint32_t size);
void* AkieGUI_MemAlloc(uint32_t size);
void* AkieGUI_MemAllocAlign(uint32_t size, uint32_t align);
void* AkieGUI_MemCalloc(uint32_t nmemb, uint32_t size);
void AkieGUI_MemFree(void *ptr);
uint32_t AkieGUI_MemGetFree(void);
uint32_t AkieGUI_MemGetUsed(void);

#endif
