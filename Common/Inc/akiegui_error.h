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
 * 错误上下文（v0.8.5 起）：
 *   OnError 收到的 AkieGUI_ErrorInfo 包含源码位置（文件/行/函数/表达式）
 *   和一条可选的、面向用户的消息。库内部统一使用 AKIEGUI_NOTIFY_ERROR /
 *   AKIEGUI_FATAL_ERROR 宏，宏会在调用点捕获位置；外部代码也可使用
 *   AkieGUI_NotifyErrorEx / AkieGUI_FatalErrorEx 显式传入位置与消息。
 *
 * 典型用法：
 *   static void on_error(const AkieGUI_ErrorInfo *info, void *user) {
 *       log_info("%s:%ld %s(): %s",
 *                info->site.file_name ? info->site.file_name : "?",
 *                (long)info->site.line,
 *                info->site.func ? info->site.func : "?",
 *                info->msg ? info->msg : "");
 *   }
 *
 *   AKIEGUI_CHECK_MSG(fp != NULL, AKIEGUI_ERR_APP, "打开文件失败");
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 * 修改部分: 量子白羊 <2829478110@qq.com>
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

/* 错误发生位置：由宏在调用点捕获，或由调用方显式填写。
 *   file      : 源文件（GCC/Clang 优先使用 __FILE_NAME__）
 *   func      : 所在函数
 *   expr      : 失败的表达式 / 自定义上下文，可为 NULL
 *   line      : 源行号，0 表示未知
 *   file_name : 文件名部分；由库在通知前计算并填入（只读）
 */
typedef struct {
    const char *file;
    const char *func;
    const char *expr;
    int32_t line;
    const char *file_name;
} AkieGUI_ErrorSite;

/* 传给 OnError 的错误信息；字符串指针只在回调期间有效，回调不得保存。
 * msg 是面向用户的一句话（可为 NULL），file/func/expr 面向开发/日志。
 */
typedef struct {
    AkieGUI_ErrorCode code;
    AkieGUI_ErrorContext ctx;
    uint8_t fatal;              /* 1=库将终止/停机，0=仅通知 */
    AkieGUI_ErrorSite site;     /* 源码位置；file == NULL 表示未提供 */
    const char *msg;            /* 面向用户的消息，可为 NULL */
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
 * 这是“不带源码位置”的既有入口，保留给已有调用方；
 * 新代码建议使用下方的 AKIEGUI_NOTIFY_ERROR / AKIEGUI_CHECK 宏。
 */
void AkieGUI_NotifyError(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx);

/* 终止性错误：通知 OnError(fatal=1)，内部清理，然后停机。
 * 这是“不带源码位置”的既有入口，保留给已有调用方；
 * 新代码建议使用 AKIEGUI_FATAL_ERROR 宏。
 * ctx=FAULT 时不得调用 OnExit，也不得尝试绘制错误页；
 * 该回调必须满足 async-safe 约束。
 */
void AkieGUI_FatalError(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx);

/* 带源码位置/用户消息的版本；site 可为 NULL，msg 可为 NULL。
 * 回调期间 info.site.file 与 info.site.file_name 均可读。
 */
void AkieGUI_NotifyErrorEx(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx,
                           const AkieGUI_ErrorSite *site, const char *msg);
void AkieGUI_FatalErrorEx(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx,
                          const AkieGUI_ErrorSite *site, const char *msg);

/* 最近一次错误码（Normal 通知也会更新） */
AkieGUI_ErrorCode AkieGUI_GetLastError(void);

/* 最近一次完整错误信息（含位置/消息）。
 * 返回内部静态对象，下次错误会被覆盖；字符串指针属于调用方/库，不要释放。
 */
const AkieGUI_ErrorInfo *AkieGUI_GetLastErrorInfo(void);

/* ---- 位置捕获宏 ---- */

/* 文件名：GCC 12+/Clang 的 __FILE_NAME__ 只给文件名；其他编译器用 __FILE__。 */
#ifndef AKIEGUI_ERROR_FILE
#if defined(__FILE_NAME__)
#define AKIEGUI_ERROR_FILE __FILE_NAME__
#else
#define AKIEGUI_ERROR_FILE __FILE__
#endif
#endif

/* 函数名：MSVC 用 __FUNCTION__，其他用标准 __func__。 */
#ifndef AKIEGUI_ERROR_FUNC
#if defined(_MSC_VER)
#define AKIEGUI_ERROR_FUNC __FUNCTION__
#else
#define AKIEGUI_ERROR_FUNC __func__
#endif
#endif

#define AKIEGUI_ERROR_SITE_AT(file_, func_, expr_, line_) \
    (&(AkieGUI_ErrorSite){ (file_), (func_), (expr_), (int32_t)(line_), NULL })

#define AKIEGUI_ERROR_SITE() \
    AKIEGUI_ERROR_SITE_AT(AKIEGUI_ERROR_FILE, AKIEGUI_ERROR_FUNC, NULL, __LINE__)

/* 库内部/应用推荐使用的错误上报宏：自动带上文件、行号、函数名。 */
#define AKIEGUI_NOTIFY_ERROR(code, ctx) \
    AkieGUI_NotifyErrorEx((code), (ctx), AKIEGUI_ERROR_SITE(), NULL)

#define AKIEGUI_NOTIFY_ERROR_MSG(code, ctx, msg) \
    AkieGUI_NotifyErrorEx((code), (ctx), AKIEGUI_ERROR_SITE(), (msg))

#define AKIEGUI_FATAL_ERROR(code, ctx) \
    AkieGUI_FatalErrorEx((code), (ctx), AKIEGUI_ERROR_SITE(), NULL)

#define AKIEGUI_FATAL_ERROR_MSG(code, ctx, msg) \
    AkieGUI_FatalErrorEx((code), (ctx), AKIEGUI_ERROR_SITE(), (msg))

/* 条件检查：失败时上报参数错误（不终止），expr 会作为上下文传入。 */
#define AKIEGUI_CHECK(expr, code) \
    do { \
        if (!(expr)) { \
            AkieGUI_NotifyErrorEx((code), AKIEGUI_ERR_CTX_TASK, \
                AKIEGUI_ERROR_SITE_AT(AKIEGUI_ERROR_FILE, AKIEGUI_ERROR_FUNC, \
                                      #expr, __LINE__), \
                NULL); \
        } \
    } while (0)

#define AKIEGUI_CHECK_MSG(expr, code, msg) \
    do { \
        if (!(expr)) { \
            AkieGUI_NotifyErrorEx((code), AKIEGUI_ERR_CTX_TASK, \
                AKIEGUI_ERROR_SITE_AT(AKIEGUI_ERROR_FILE, AKIEGUI_ERROR_FUNC, \
                                      #expr, __LINE__), \
                (msg)); \
        } \
    } while (0)

/* 库内部断言：失败即终止性错误。ISR 中请直接调 AkieGUI_FatalError。 */
#define AKIEGUI_ASSERT(cond) \
    do { \
        if (!(cond)) { \
            AkieGUI_FatalErrorEx(AKIEGUI_ERR_ASSERT, AKIEGUI_ERR_CTX_TASK, \
                AKIEGUI_ERROR_SITE_AT(AKIEGUI_ERROR_FILE, AKIEGUI_ERROR_FUNC, \
                                      #cond, __LINE__), \
                NULL); \
        } \
    } while (0)

#endif /* __AKIEGUI_ERROR_H__ */
