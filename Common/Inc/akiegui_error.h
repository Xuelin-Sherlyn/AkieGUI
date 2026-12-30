/* ============= akiegui_error.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 退出与错误处理
 *
 * 提供两个用户钩子：
 *   - OnExit : 正常 UI 退出
 *   - OnError: 错误通知 / 终止性错误处理
 *
 * 编译期开关：
 *   - AKIEGUI_ERROR_TRACE == 0（默认）：仅传 code / ctx / fatal，零字符串开销；
 *   - AKIEGUI_ERROR_TRACE == 1：附加 file / func / line 源码位置，便于调试。
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 * 修改部分: 量子白羊 <2829478110@qq.com>
 */
#ifndef __AKIEGUI_ERROR_H__
#define __AKIEGUI_ERROR_H__

#include "akiegui_config.h"
#include <stddef.h>
#include <stdint.h>

/* 错误码 */
typedef enum {
    AKIEGUI_ERR_NONE = 0,
    AKIEGUI_ERR_PARAM,      /* 参数非法 */
    AKIEGUI_ERR_INIT,       /* 初始化失败 */
    AKIEGUI_ERR_MEMORY,     /* 内存失败（终止性） */
    AKIEGUI_ERR_ASSERT,     /* 内部断言/结构损坏 */
    AKIEGUI_ERR_FAULT,      /* HardFault / SIGSEGV / SEH（用户故障回调上报） */
    AKIEGUI_ERR_APP,        /* 应用自定义错误 */
} AkieGUI_ErrorCode;

/* 错误发生时的执行上下文 */
typedef enum {
    AKIEGUI_ERR_CTX_TASK = 0,   /* 任务/主循环，可有限使用 GUI */
    AKIEGUI_ERR_CTX_ISR,        /* 中断，不可调 GUI/阻塞 */
    AKIEGUI_ERR_CTX_FAULT,      /* fault/信号，只能 async-safe 操作 */
} AkieGUI_ErrorContext;

#if AKIEGUI_ERROR_TRACE
/* 错误发生位置（仅 AKIEGUI_ERROR_TRACE=1 时启用） */
typedef struct {
    const char *file;
    const char *func;
    int32_t     line;
} AkieGUI_ErrorSite;
#endif

/* 传给 OnError 的错误信息 */
typedef struct {
    AkieGUI_ErrorCode    code;
    AkieGUI_ErrorContext ctx;
    uint8_t              fatal; /* 1=库将终止/停机，0=仅通知 */
#if AKIEGUI_ERROR_TRACE
    AkieGUI_ErrorSite    site;  /* 源码位置；file == NULL 表示未提供 */
#endif
} AkieGUI_ErrorInfo;

/* 正常退出结果 */
typedef enum {
    AKIEGUI_EXIT_OK = 0,
    AKIEGUI_EXIT_NOT_READY,
    AKIEGUI_EXIT_BUSY,
} AkieGUI_ExitResult;

typedef void (*AkieGUI_ExitHandler)(void *user);
typedef void (*AkieGUI_ErrorHandler)(const AkieGUI_ErrorInfo *info, void *user);

/* 注册钩子；handler 为 NULL 时清除回调，user 置 NULL。 */
void AkieGUI_SetExitHandler(AkieGUI_ExitHandler handler, void *user);
void AkieGUI_SetErrorHandler(AkieGUI_ErrorHandler handler, void *user);

/* 正常退出：OnExit -> 内部清理 -> 返回结果。 */
AkieGUI_ExitResult AkieGUI_Exit(void);

/* 最近一次错误码与完整信息（下次错误会覆盖） */
AkieGUI_ErrorCode        AkieGUI_GetLastError(void);
const AkieGUI_ErrorInfo *AkieGUI_GetLastErrorInfo(void);

#if AKIEGUI_ERROR_TRACE

#ifndef AKIEGUI_ERROR_FILE
#if defined(__FILE_NAME__)
#define AKIEGUI_ERROR_FILE __FILE_NAME__
#else
#define AKIEGUI_ERROR_FILE __FILE__
#endif
#endif

#ifndef AKIEGUI_ERROR_FUNC
#if defined(_MSC_VER)
#define AKIEGUI_ERROR_FUNC __FUNCTION__
#else
#define AKIEGUI_ERROR_FUNC __func__
#endif
#endif

void AkieGUI_NotifyErrorAt(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx,
                           const char *file, const char *func, int32_t line);
void AkieGUI_FatalErrorAt(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx,
                          const char *file, const char *func, int32_t line);

#define AKIEGUI_NOTIFY_ERROR(code, ctx) \
    AkieGUI_NotifyErrorAt((code), (ctx), AKIEGUI_ERROR_FILE, AKIEGUI_ERROR_FUNC, __LINE__)

#define AKIEGUI_FATAL_ERROR(code, ctx) \
    AkieGUI_FatalErrorAt((code), (ctx), AKIEGUI_ERROR_FILE, AKIEGUI_ERROR_FUNC, __LINE__)

#else /* !AKIEGUI_ERROR_TRACE */

void AkieGUI_NotifyError(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx);
void AkieGUI_FatalError(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx);

#define AKIEGUI_NOTIFY_ERROR(code, ctx) \
    AkieGUI_NotifyError((code), (ctx))

#define AKIEGUI_FATAL_ERROR(code, ctx) \
    AkieGUI_FatalError((code), (ctx))

#endif /* AKIEGUI_ERROR_TRACE */

#endif /* __AKIEGUI_ERROR_H__ */
