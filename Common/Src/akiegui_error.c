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

static AkieGUI_ExitHandler  g_exit_handler  = NULL;
static AkieGUI_ErrorHandler g_error_handler = NULL;
static void                *g_exit_user     = NULL;
static void                *g_error_user    = NULL;

static AkieGUI_ErrorInfo g_last_info;
static uint8_t           g_exiting = 0;

static void fatal_cleanup(AkieGUI_ErrorContext ctx) {
    if (ctx == AKIEGUI_ERR_CTX_TASK) {
        AkieGUI_Widget_RemoveAll();
    }
    AkieGUI_HALT();
}

void AkieGUI_SetExitHandler(AkieGUI_ExitHandler handler, void *user) {
    g_exit_handler = handler;
    g_exit_user = handler ? user : NULL;
}

void AkieGUI_SetErrorHandler(AkieGUI_ErrorHandler handler, void *user) {
    g_error_handler = handler;
    g_error_user = handler ? user : NULL;
}

AkieGUI_ErrorCode AkieGUI_GetLastError(void) {
    return g_last_info.code;
}

const AkieGUI_ErrorInfo *AkieGUI_GetLastErrorInfo(void) {
    return &g_last_info;
}

#if AKIEGUI_ERROR_TRACE

static void report_error(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx,
                         const char *file, const char *func, int32_t line,
                         uint8_t fatal) {
    g_last_info.code = code;
    g_last_info.ctx = ctx;
    g_last_info.fatal = fatal;
    g_last_info.site.file = file;
    g_last_info.site.func = func;
    g_last_info.site.line = line;

    if (g_error_handler) {
        g_error_handler(&g_last_info, g_error_user);
    }
}

void AkieGUI_NotifyErrorAt(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx,
                           const char *file, const char *func, int32_t line) {
    if (code == AKIEGUI_ERR_NONE) return;
    report_error(code, ctx, file, func, line, 0u);
}

void AkieGUI_FatalErrorAt(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx,
                          const char *file, const char *func, int32_t line) {
    report_error(code, ctx, file, func, line, 1u);
    fatal_cleanup(ctx);
}

#else /* !AKIEGUI_ERROR_TRACE */

static void report_error(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx,
                         uint8_t fatal) {
    g_last_info.code = code;
    g_last_info.ctx = ctx;
    g_last_info.fatal = fatal;

    if (g_error_handler) {
        g_error_handler(&g_last_info, g_error_user);
    }
}

void AkieGUI_NotifyError(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx) {
    if (code == AKIEGUI_ERR_NONE) return;
    report_error(code, ctx, 0u);
}

void AkieGUI_FatalError(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx) {
    report_error(code, ctx, 1u);
    fatal_cleanup(ctx);
}

#endif /* AKIEGUI_ERROR_TRACE */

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
    AkieGUI_Panel_DeInit();
    AkieGUI_Badge_DeInit();
    AkieGUI_NumberInput_DeInit();
    AkieGUI_Table_DeInit();
    AkieGUI_Canvas_DeInit();
    AkieGUI_Widget_DeInit();
    AkieGUI_FBDeInit();

    g_akiegui.send_frame = NULL;
    g_akiegui.send_region = NULL;
    g_akiegui.user_data = NULL;

    g_exiting = 0;
    return was_ready ? AKIEGUI_EXIT_OK : AKIEGUI_EXIT_NOT_READY;
}
