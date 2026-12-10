/* ============= akiegui_error.c ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 *
 * 退出与错误处理
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 * 修改部分: 量子白羊 <2829478110@qq.com>
 */
#include "akiegui.h"
#include "akiegui_error.h"
#include "akiegui_core.h"
#include "akiegui_widget.h"

/* 默认实现：用户不注册时也必须可用 */
static void default_exit_handler(void *user) {
    (void)user;
}

static void default_error_handler(const AkieGUI_ErrorInfo *info, void *user) {
    (void)info;
    (void)user;
}

static AkieGUI_ExitHandler  g_exit_handler  = default_exit_handler;
static AkieGUI_ErrorHandler g_error_handler = default_error_handler;

static void *g_exit_user  = NULL;
static void *g_error_user = NULL;

static AkieGUI_ErrorCode g_last_error = AKIEGUI_ERR_NONE;
static AkieGUI_ErrorInfo g_last_info;
static uint8_t g_exiting = 0;

/* 把 __FILE__ 的完整路径转换成文件名部分。
 * 同一文件的所有错误共享一次缓存；不保证线程安全（与错误钩子本身一致）。
 */
static const char *error_basename(const char *path) {
    static const char *cached_path = NULL;
    static const char *cached_name = NULL;
    const char *p;
    const char *name;

    if (path == NULL) return NULL;
    if (path == cached_path) return cached_name;

    name = path;
    for (p = path; *p != '\0'; ++p) {
        if ((*p == '/' || *p == '\\') && p[1] != '\0') {
            name = p + 1;
        }
    }
    cached_path = path;
    cached_name = name;
    return name;
}

static void report_error(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx,
                         const AkieGUI_ErrorSite *site, const char *msg,
                         uint8_t fatal) {
    g_last_error = code;

    g_last_info.code = code;
    g_last_info.ctx = ctx;
    g_last_info.fatal = fatal;
    g_last_info.msg = msg;

    if (site != NULL) {
        g_last_info.site.file = site->file;
        g_last_info.site.func = site->func;
        g_last_info.site.expr = site->expr;
        g_last_info.site.line = site->line;
        g_last_info.site.file_name =
            (site->file != NULL) ? error_basename(site->file) : NULL;
    } else {
        g_last_info.site.file = NULL;
        g_last_info.site.file_name = NULL;
        g_last_info.site.func = NULL;
        g_last_info.site.expr = NULL;
        g_last_info.site.line = 0;
    }

    if (g_error_handler) {
        g_error_handler(&g_last_info, g_error_user);
    }
}

void AkieGUI_SetExitHandler(AkieGUI_ExitHandler handler, void *user) {
    g_exit_handler = handler ? handler : default_exit_handler;
    g_exit_user = handler ? user : NULL;
}

void AkieGUI_SetErrorHandler(AkieGUI_ErrorHandler handler, void *user) {
    g_error_handler = handler ? handler : default_error_handler;
    g_error_user = handler ? user : NULL;
}

AkieGUI_ErrorCode AkieGUI_GetLastError(void) {
    return g_last_error;
}

const AkieGUI_ErrorInfo *AkieGUI_GetLastErrorInfo(void) {
    return &g_last_info;
}

/* 终止性错误的统一收尾：任务上下文可安全清控件，然后停机。 */
static void fatal_cleanup(AkieGUI_ErrorContext ctx) {
    if (ctx == AKIEGUI_ERR_CTX_TASK) {
        AkieGUI_Widget_RemoveAll();
    }
    AkieGUI_HALT();
}

void AkieGUI_NotifyError(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx) {
    if (code == AKIEGUI_ERR_NONE) return;
    report_error(code, ctx, NULL, NULL, 0u);
}

void AkieGUI_NotifyErrorEx(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx,
                           const AkieGUI_ErrorSite *site, const char *msg) {
    if (code == AKIEGUI_ERR_NONE) return;
    report_error(code, ctx, site, msg, 0u);
}

void AkieGUI_FatalError(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx) {
    report_error(code, ctx, NULL, NULL, 1u);
    fatal_cleanup(ctx);
}

void AkieGUI_FatalErrorEx(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx,
                          const AkieGUI_ErrorSite *site, const char *msg) {
    report_error(code, ctx, site, msg, 1u);
    fatal_cleanup(ctx);
}

AkieGUI_ExitResult AkieGUI_Exit(void) {
    if (g_exiting) {
        return AKIEGUI_EXIT_BUSY;
    }
    g_exiting = 1;

    const uint8_t was_ready = (g_akiegui.fb1 != NULL);

    /* 正常退出钩子：在资源释放前执行，便于用户保存状态 */
    if (was_ready && g_exit_handler) {
        g_exit_handler(g_exit_user);
    }

    /* 内部释放：等上一帧传输结束，再释放控件和帧缓冲 */
    AkieGUI_WaitTE();
    AkieGUI_Label_DeInit();
    AkieGUI_Button_DeInit();
    AkieGUI_Image_DeInit();
    AkieGUI_Progress_DeInit();
    AkieGUI_Widget_DeInit();
    AkieGUI_FBDeInit();

    g_akiegui.send_frame = NULL;
    g_akiegui.send_region = NULL;
    g_akiegui.user_data = NULL;

    g_exiting = 0;
    return was_ready ? AKIEGUI_EXIT_OK : AKIEGUI_EXIT_NOT_READY;
}
