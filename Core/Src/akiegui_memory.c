/* ============= akiegui_memory.c ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 内存管理器实现（v0.8.4 重写）
 *
 * 裸机模式：
 *   - 用户提供一块内存池，初始化时向上对齐到 32 字节；
 *   - 所有块地址、块头、返回指针均按 32 字节对齐；
 *   - 块头固定 32 字节，空闲链表按地址升序，释放时与前后块合并；
 *   - 只有首次适配（first-fit）切分，剩余部分不足一个最小块时整块返回。
 *
 * FreeRTOS 模式：
 *   - 使用 pvPortMalloc/vPortFree；
 *   - 始终在返回指针前保存 {raw, size, magic}，释放时校验 magic 后归还 raw，
 *     不再依赖“对齐偏移是否写过”的不确定状态。
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 * 修改部分: 量子白羊 <2829478110@qq.com>
 */
#include "akiegui_memory.h"
#include "akiegui_error.h"

#include <stddef.h>
#include <string.h>

#define AKIEGUI_MEM_MAGIC_FREE  0xDEADBEEFu
#define AKIEGUI_MEM_MAGIC_USED  0xFEEDBEEFu

/* 块头必须恰好占 AKIEGUI_MEM_HDR_SIZE 字节，否则对齐推导不成立 */
typedef char akiegui_mem_header_size_check[
    (sizeof(AkieGUI_Mem_Block_T) == AKIEGUI_MEM_HDR_SIZE) ? 1 : -1];

#if AKIEGUI_USE_FREERTOS
/* ================= FreeRTOS 堆 ================= */
#define AKIEGUI_FRTOS_MAGIC 0xA1C0BEEFu

typedef struct {
    void *raw;          /* pvPortMalloc 返回的原始地址 */
    uint32_t size;      /* 用户请求字节数 */
    uint32_t magic;     /* 校验已分配 */
} AkieGUI_Frtos_Header_T;

static uint32_t g_frtos_used = 0;

int AkieGUI_MemInit(void *start, uint32_t size) {
    uint32_t primask;
    (void)start;
    (void)size;

    AkieGUI_ENTER_CRITICAL(primask);
    if (g_frtos_used != 0u) {
        AkieGUI_EXIT_CRITICAL(primask);
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_INIT, AKIEGUI_ERR_CTX_TASK);
        return -1;
    }
    g_frtos_used = 0;
    AkieGUI_EXIT_CRITICAL(primask);
    return 0;
}

void* AkieGUI_MemAlloc(uint32_t size) {
    return AkieGUI_MemAllocAlign(size, AKIEGUI_MEM_ALIGN);
}

void* AkieGUI_MemAllocAlign(uint32_t size, uint32_t align) {
    size_t total;
    uint8_t *raw;
    uintptr_t start;
    uintptr_t aligned;
    AkieGUI_Frtos_Header_T *hdr;
    uint32_t primask;

    if (size == 0u) return NULL;

    if (align == 0u || (align & (align - 1u)) != 0u) {
        align = (uint32_t)AKIEGUI_ALIGN;
    }
    if (align > AKIEGUI_MEM_ALIGN) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return NULL;
    }
    if (align < (uint32_t)sizeof(void *)) {
        align = (uint32_t)sizeof(void *);
    }

    total = (size_t)size + (size_t)align - 1u + sizeof(AkieGUI_Frtos_Header_T);
    if (total > (size_t)0xFFFFFFFFu - sizeof(AkieGUI_Frtos_Header_T)) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_MEMORY, AKIEGUI_ERR_CTX_TASK);
        return NULL;
    }

    AkieGUI_ENTER_CRITICAL(primask);
    raw = (uint8_t *)pvPortMalloc(total);
    if (raw == NULL) {
        AkieGUI_EXIT_CRITICAL(primask);
        return NULL;
    }

    start = (uintptr_t)raw + sizeof(AkieGUI_Frtos_Header_T);
    aligned = (start + (uintptr_t)align - 1u) & ~((uintptr_t)align - 1u);
    hdr = (AkieGUI_Frtos_Header_T *)(aligned - sizeof(AkieGUI_Frtos_Header_T));
    hdr->raw = raw;
    hdr->size = size;
    hdr->magic = AKIEGUI_FRTOS_MAGIC;
    g_frtos_used += size;
    AkieGUI_EXIT_CRITICAL(primask);

    return (void *)aligned;
}

void* AkieGUI_MemCalloc(uint32_t nmemb, uint32_t size) {
    uint32_t total;
    void *ptr;

    if (nmemb != 0u && size > (0xFFFFFFFFu / nmemb)) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return NULL;
    }
    total = nmemb * size;
    ptr = AkieGUI_MemAlloc(total);
    if (ptr != NULL) {
        memset(ptr, 0, total);
    }
    return ptr;
}

void AkieGUI_MemFree(void *ptr) {
    AkieGUI_Frtos_Header_T *hdr;
    uint32_t primask;

    if (ptr == NULL) return;

    AkieGUI_ENTER_CRITICAL(primask);
    hdr = (AkieGUI_Frtos_Header_T *)((uint8_t *)ptr - sizeof(AkieGUI_Frtos_Header_T));
    if (hdr->magic != AKIEGUI_FRTOS_MAGIC) {
        AkieGUI_EXIT_CRITICAL(primask);
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }
    hdr->magic = 0u;
    if (hdr->size <= g_frtos_used) {
        g_frtos_used -= hdr->size;
    } else {
        g_frtos_used = 0;
    }
    vPortFree(hdr->raw);
    AkieGUI_EXIT_CRITICAL(primask);
}

uint32_t AkieGUI_MemGetUsed(void) {
    uint32_t primask;
    uint32_t used;

    AkieGUI_ENTER_CRITICAL(primask);
    used = g_frtos_used;
    AkieGUI_EXIT_CRITICAL(primask);
    return used;
}

uint32_t AkieGUI_MemGetFree(void) {
    uint32_t used = AkieGUI_MemGetUsed();
#if defined(configTOTAL_HEAP_SIZE)
    return ((uint32_t)configTOTAL_HEAP_SIZE > used)
               ? ((uint32_t)configTOTAL_HEAP_SIZE - used)
               : 0u;
#else
    return 0xFFFFFFFFu - used;
#endif
}

#else /* !AKIEGUI_USE_FREERTOS */
/* ================= 裸机静态内存池 ================= */

static AkieGUI_Mem_T g_mem;
static uint8_t g_mem_inited = 0;

static void mem_insert_free(AkieGUI_Mem_Block_T *block) {
    AkieGUI_Mem_Block_T *prev = NULL;
    AkieGUI_Mem_Block_T *cur = g_mem.free_list;

    /* 按地址升序定位插入点，便于与相邻块合并 */
    while (cur != NULL && (uintptr_t)cur < (uintptr_t)block) {
        prev = cur;
        cur = cur->next;
    }

    block->magic = AKIEGUI_MEM_MAGIC_FREE;
    block->used = 0u;
    block->next = cur;
    if (prev != NULL) {
        prev->next = block;
    } else {
        g_mem.free_list = block;
    }
    g_mem.free_size += block->size;

    /* 与后一个空闲块合并 */
    if (cur != NULL &&
        (uint8_t *)block + AKIEGUI_MEM_HDR_SIZE + block->size == (uint8_t *)cur) {
        block->size += AKIEGUI_MEM_HDR_SIZE + cur->size;
        block->next = cur->next;
        g_mem.free_size += AKIEGUI_MEM_HDR_SIZE;
    }

    /* 与前一个空闲块合并 */
    if (prev != NULL &&
        (uint8_t *)prev + AKIEGUI_MEM_HDR_SIZE + prev->size == (uint8_t *)block) {
        prev->size += AKIEGUI_MEM_HDR_SIZE + block->size;
        prev->next = block->next;
        g_mem.free_size += AKIEGUI_MEM_HDR_SIZE;
    }
}

int AkieGUI_MemInit(void *start, uint32_t size) {
    uintptr_t raw;
    uintptr_t aligned;
    uint32_t overhead;
    uint32_t usable;
    AkieGUI_Mem_Block_T *first;
    uint32_t primask;

    if (start == NULL) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_INIT, AKIEGUI_ERR_CTX_TASK);
        return -1;
    }
    if (g_mem_inited) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_INIT, AKIEGUI_ERR_CTX_TASK);
        return -1;
    }

    raw = (uintptr_t)start;
    aligned = (raw + ((uintptr_t)AKIEGUI_MEM_ALIGN - 1u)) &
              ~((uintptr_t)AKIEGUI_MEM_ALIGN - 1u);
    overhead = (uint32_t)(aligned - raw);
    if (size <= overhead) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_INIT, AKIEGUI_ERR_CTX_TASK);
        return -1;
    }

    usable = size - overhead;
    usable &= ~(AKIEGUI_MEM_ALIGN - 1u);
    if (usable < AKIEGUI_MEM_HDR_SIZE + AKIEGUI_MEM_MIN_PAYLOAD) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_INIT, AKIEGUI_ERR_CTX_TASK);
        return -1;
    }

    AkieGUI_ENTER_CRITICAL(primask);

    g_mem.pool_start = (uint8_t *)aligned;
    g_mem.pool_size = usable;
    g_mem.used_size = 0u;
    g_mem.block_count = 0u; /* 已分配块数量 */

    first = (AkieGUI_Mem_Block_T *)aligned;
    first->next = NULL;
    first->size = usable - AKIEGUI_MEM_HDR_SIZE;
    first->magic = AKIEGUI_MEM_MAGIC_FREE;
    first->used = 0u;

    g_mem.free_list = first;
    g_mem.free_size = first->size;
    g_mem_inited = 1u;

    AkieGUI_EXIT_CRITICAL(primask);
    return 0;
}

void* AkieGUI_MemAlloc(uint32_t size) {
    return AkieGUI_MemAllocAlign(size, (uint32_t)AKIEGUI_ALIGN);
}

void* AkieGUI_MemAllocAlign(uint32_t size, uint32_t align) {
    AkieGUI_Mem_Block_T *prev;
    AkieGUI_Mem_Block_T *cur;
    AkieGUI_Mem_Block_T *rest;
    uint32_t need;
    uint32_t primask;

    if (size == 0u) return NULL;

    if (align == 0u || (align & (align - 1u)) != 0u) {
        align = (uint32_t)AKIEGUI_ALIGN;
    }
    if (align > AKIEGUI_MEM_ALIGN) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return NULL;
    }
    if (!g_mem_inited) return NULL;

    if (size > 0xFFFFFFFFu - AKIEGUI_MEM_ALIGN) return NULL;
    need = (size + AKIEGUI_MEM_ALIGN - 1u) & ~(AKIEGUI_MEM_ALIGN - 1u);

    AkieGUI_ENTER_CRITICAL(primask);

    prev = NULL;
    cur = g_mem.free_list;
    while (cur != NULL) {
        if (cur->magic != AKIEGUI_MEM_MAGIC_FREE || cur->used != 0u) {
            AkieGUI_EXIT_CRITICAL(primask);
            AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_ASSERT, AKIEGUI_ERR_CTX_TASK);
            return NULL;
        }
        if (cur->size >= need) break;
        prev = cur;
        cur = cur->next;
    }

    if (cur == NULL) {
        AkieGUI_EXIT_CRITICAL(primask);
        return NULL;
    }

    /* 从空闲链表摘除当前块 */
    if (prev != NULL) {
        prev->next = cur->next;
    } else {
        g_mem.free_list = cur->next;
    }
    g_mem.free_size -= cur->size;

    /* 剩余空间足够时切分；否则整块返回（避免产生碎片化的小尾巴） */
    if (cur->size >= need + AKIEGUI_MEM_HDR_SIZE + AKIEGUI_MEM_MIN_PAYLOAD) {
        rest = (AkieGUI_Mem_Block_T *)((uint8_t *)cur + AKIEGUI_MEM_HDR_SIZE + need);
        rest->size = cur->size - need - AKIEGUI_MEM_HDR_SIZE;
        cur->size = need;
        mem_insert_free(rest);
    }

    cur->magic = AKIEGUI_MEM_MAGIC_USED;
    cur->used = 1u;
    cur->next = NULL;
    g_mem.used_size += cur->size;
    g_mem.block_count++;

    AkieGUI_EXIT_CRITICAL(primask);
    return (void *)(cur + 1);
}

void* AkieGUI_MemCalloc(uint32_t nmemb, uint32_t size) {
    uint32_t total;
    void *ptr;

    if (nmemb != 0u && size > (0xFFFFFFFFu / nmemb)) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return NULL;
    }
    total = nmemb * size;
    ptr = AkieGUI_MemAlloc(total);
    if (ptr != NULL) {
        memset(ptr, 0, total);
    }
    return ptr;
}

void AkieGUI_MemFree(void *ptr) {
    AkieGUI_Mem_Block_T *block;
    uintptr_t block_addr;
    uintptr_t pool_start;
    uintptr_t pool_end;
    uint32_t primask;

    if (ptr == NULL) return;
    if (!g_mem_inited) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    block = (AkieGUI_Mem_Block_T *)ptr - 1;
    block_addr = (uintptr_t)block;
    pool_start = (uintptr_t)g_mem.pool_start;
    pool_end = pool_start + g_mem.pool_size;

    /* 指针是否落在本内存池内（不信任调用者） */
    if (block_addr < pool_start ||
        block_addr + AKIEGUI_MEM_HDR_SIZE > pool_end) {
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    AkieGUI_ENTER_CRITICAL(primask);
    if (block->magic != AKIEGUI_MEM_MAGIC_USED || block->used != 1u ||
        block->size == 0u || block->size > g_mem.pool_size ||
        block_addr + AKIEGUI_MEM_HDR_SIZE + block->size > pool_end) {
        AkieGUI_EXIT_CRITICAL(primask);
        AKIEGUI_NOTIFY_ERROR(AKIEGUI_ERR_PARAM, AKIEGUI_ERR_CTX_TASK);
        return;
    }

    g_mem.used_size -= block->size;
    g_mem.block_count--;
    mem_insert_free(block);

    AkieGUI_EXIT_CRITICAL(primask);
}

uint32_t AkieGUI_MemGetFree(void) {
    uint32_t free_size;
    uint32_t primask;

    AkieGUI_ENTER_CRITICAL(primask);
    free_size = g_mem.free_size;
    AkieGUI_EXIT_CRITICAL(primask);
    return free_size;
}

uint32_t AkieGUI_MemGetUsed(void) {
    uint32_t used_size;
    uint32_t primask;

    AkieGUI_ENTER_CRITICAL(primask);
    used_size = g_mem.used_size;
    AkieGUI_EXIT_CRITICAL(primask);
    return used_size;
}

#endif /* AKIEGUI_USE_FREERTOS */
