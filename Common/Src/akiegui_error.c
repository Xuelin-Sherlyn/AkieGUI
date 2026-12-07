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
static uint8_t g_exiting = 0;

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

void AkieGUI_NotifyError(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx) {
    if (code == AKIEGUI_ERR_NONE) return;

    g_last_error = code;

    AkieGUI_ErrorInfo info = {
        .code = code,
        .ctx = ctx,
        .fatal = 0
    };
    if (g_error_handler) {
        g_error_handler(&info, g_error_user);
    }
}

void AkieGUI_FatalError(AkieGUI_ErrorCode code, AkieGUI_ErrorContext ctx) {
    g_last_error = code;

    AkieGUI_ErrorInfo info = {
        .code = code,
        .ctx = ctx,
        .fatal = 1
    };
    if (g_error_handler) {
        g_error_handler(&info, g_error_user);
    }

    /* 只有任务上下文可以安全碰控件链表；ISR/FAULT 只记录并停机 */
    if (ctx == AKIEGUI_ERR_CTX_TASK) {
        AkieGUI_Widget_RemoveAll();
    }

    AkieGUI_HALT();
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
