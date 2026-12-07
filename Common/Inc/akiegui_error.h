/* ============= akiegui_error.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 退出与错误处理
 *
 * 提供两个用户钩子：
 *   - OnExit : 正常 UI 退出
 *   - OnError: 错误通知/终止性错误处理
 *
 * 约定：
 *   - 有返回值的 API 用 NULL/负值表示参数或初始化失败；
 *   - void API 无法返回错误码，只通过 OnError(fatal=0) 通知；
 *   - 错误页不由库绘制，是否尝试绘制由 OnError 自行决定。
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 */
#ifndef __AKIEGUI_ERROR_H__
#define __AKIEGUI_ERROR_H__

#include "akiegui_config.h"
#include <stdint.h>

/* 错误码 */
typedef enum {
    AKIEGUI_ERR_NONE = 0,
    AKIEGUI_ERR_PARAM,      /* 参数非法 */
    AKIEGUI_ERR_INIT,       /* 初始化失败 */
    AKIEGUI_ERR_MEMORY,     /* 内存失败（终止性） */
    AKIEGUI_ERR_ASSERT,     /* 断言失败（终止性） */
    AKIEGUI_ERR_FAULT,      /* HardFault / SIGSEGV / SEH（终止性） */
    AKIEGUI_ERR_APP,        /* 应用自定义错误 */
} AkieGUI_ErrorCode;

/* 错误发生时的执行上下文 */
typedef enum {
    AKIEGUI_ERR_CTX_TASK = 0,   /* 任务/主循环，可有限使用 GUI */
    AKIEGUI_ERR_CTX_ISR,        /* 中断，不可调 GUI/阻塞 */
    AKIEGUI_ERR_CTX_FAULT,      /* fault/信号，只能 async-safe 操作 */
} AkieGUI_ErrorContext;

/* 传给 OnError 的错误信息；回调不得保存该指针 */
typedef struct {
    AkieGUI_ErrorCode code;
    AkieGUI_ErrorContext ctx;
    uint8_t fatal;              /* 1=库将终止/停机，0=仅通知 */
} AkieGUI_ErrorInfo;

/* 正常退出结果 */
typedef enum {
    AKIEGUI_EXIT_OK = 0,
    AKIEGUI_EXIT_NOT_READY,
    AKIEGUI_EXIT_BUSY,
    AKIEGUI_EXIT_ERROR,
} AkieGUI_ExitResult;

/* 用户钩子。未注册时使用内部默认实现。
 * 建议在 AkieGUI_MemInit()/AkieGUI_FBInit() 之前注册，
 * 否则初始化失败只能走默认实现。
 */
typedef void (*AkieGUI_ExitHandler)(void *user);
typedef void (*AkieGUI_ErrorHandler)(const AkieGUI_ErrorInfo *info, void *user);

/* 注册钩子；handler 为 NULL 时恢复默认实现，user 置 NULL。
 * 钩子应在初始化前注册，运行期不要并发修改。
 */
void AkieGUI_SetExitHandler(AkieGUI_ExitHandler handler, void *user);
void AkieGUI_SetErrorHandler(AkieGUI_ErrorHandler handler, void *user);

/* 正常退出：OnExit -> 内部清理 -> 返回结果。不做取消/确认。
 * 取消/确认由应用在调用本函数之前完成。
 */
AkieGUI_ExitResult AkieGUI_Exit(void);

/* 非终止性错误：通知 OnError(fatal=0)，然后返回。
 * 参数错误/初始化失败使用这个入口；库不会退出。
 */
void AkieGUI_NotifyError(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx);

/* 终止性错误：通知 OnError(fatal=1)，内部清理，然后停机。
 * ctx=FAULT 时不得调用 OnExit，也不得尝试绘制错误页；
 * 该回调必须满足 async-safe 约束。
 *
 * HardFault/SIGSEGV 集成示例（应用侧）：
 *   void HardFault_Handler(void) {
 *       AkieGUI_FatalError(AKIEGUI_ERR_FAULT, AKIEGUI_ERR_CTX_FAULT);
 *   }
 * 不要从 fault handler 调用 AkieGUI_Exit()。
 */
void AkieGUI_FatalError(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx);

/* 最近一次错误码（Normal 通知也会更新） */
AkieGUI_ErrorCode AkieGUI_GetLastError(void);

/* 库内部断言：失败即终止性错误。ISR 中请直接调 AkieGUI_FatalError。 */
#define AKIEGUI_ASSERT(cond) \
    do { \
        if (!(cond)) { \
            AkieGUI_FatalError(AKIEGUI_ERR_ASSERT, AKIEGUI_ERR_CTX_TASK); \
        } \
    } while (0)

#endif /* __AKIEGUI_ERROR_H__ */
