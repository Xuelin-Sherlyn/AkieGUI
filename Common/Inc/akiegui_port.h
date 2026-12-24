/* ============= akiegui_port.h ============= */
/*
 * AkieGUI - 嵌入式极简图形库
 * Copyright (C) 2026 雪琳Sherlyn (Xuelin-Sherlyn)
 * 移植层
 *
 * 处理与硬件/操作系统相关的底层操作：
 *   - 中断控制（PRIMASK / mstatus）
 *   - 临界区保护（裸机/FreeRTOS）
 *
 * 移植方式（Issue 0003 修复后）：
 *   1. 定义 AkieGUI_GET_PRIMASK/SET_PRIMASK/DISABLE_IRQ/ENABLE_IRQ 四个宏或函数，
 *      在包含 akiegui.h 之前生效（桌面/测试端口即通过 -include 注入）；
 *   2. 或者使用 GCC/Clang 的 Cortex-M（__ARM_ARCH）或 RISC-V（__riscv）自动实现；
 *   3. 其他架构必须自行提供上述 4 个原语，否则编译期报错。
 *
 * 本文件不再包含任何厂商 CMSIS 头文件（旧版对所有 Cortex-M 包含
 * "stm32h7xx.h"，导致 RP2350/STM32F1 等目标无法编译）。
 *
 * 许可证: Apache 2.0
 * 联系方式: xuelin-sherlyn@outlook.com
 * B站: https://space.bilibili.com/1815675515
 * 修改部分: 量子白羊 <2829478110@qq.com>
 */
#ifndef __AKIEGUI_PORT_H__
#define __AKIEGUI_PORT_H__

#include "akiegui_config.h"
#include <stdint.h>

/* ===== 平台中断原语 ===== */
#if defined(AkieGUI_GET_PRIMASK) && defined(AkieGUI_SET_PRIMASK) && \
    defined(AkieGUI_DISABLE_IRQ) && defined(AkieGUI_ENABLE_IRQ)
    /* 用户/平台已提供全部 4 个原语（桌面、测试、RTOS 端口） */
    #define AKIEGUI_PORT_EXTERNAL 1
#elif defined(AkieGUI_GET_PRIMASK) || defined(AkieGUI_SET_PRIMASK) || \
      defined(AkieGUI_DISABLE_IRQ) || defined(AkieGUI_ENABLE_IRQ)
    #error "AkieGUI: define ALL of AkieGUI_GET_PRIMASK/AkieGUI_SET_PRIMASK/AkieGUI_DISABLE_IRQ/AkieGUI_ENABLE_IRQ, or none"
#elif defined(__ARM_ARCH_PROFILE) && (__ARM_ARCH_PROFILE == 'M')
    /* Cortex-M 全系列：MRS/MSR PRIMASK + CPSID/CPSIE，无需厂商头文件 */
    #define AKIEGUI_PORT_ARCH_ARM 1
    static inline uint32_t AkieGUI_GET_PRIMASK(void) {
        uint32_t primask;
        __asm volatile ("mrs %0, primask" : "=r" (primask));
        return primask;
    }
    static inline void AkieGUI_SET_PRIMASK(uint32_t primask) {
        __asm volatile ("msr primask, %0" :: "r" (primask) : "memory");
    }
    static inline void AkieGUI_DISABLE_IRQ(void) {
        __asm volatile ("cpsid i" ::: "memory");
    }
    static inline void AkieGUI_ENABLE_IRQ(void) {
        __asm volatile ("cpsie i" ::: "memory");
    }
#elif defined(__riscv)
    /* RISC-V：使用 mstatus.MIE（需要 Zicsr 扩展） */
    #define AKIEGUI_PORT_ARCH_RISCV 1
    static inline uint32_t AkieGUI_GET_PRIMASK(void) {
        uint32_t mstatus;
        __asm volatile ("csrr %0, mstatus" : "=r" (mstatus));
        return mstatus;
    }
    static inline void AkieGUI_SET_PRIMASK(uint32_t mstatus) {
        __asm volatile ("csrw mstatus, %0" :: "r" (mstatus) : "memory");
    }
    static inline void AkieGUI_DISABLE_IRQ(void) {
        __asm volatile ("csrci mstatus, 8" ::: "memory");
    }
    static inline void AkieGUI_ENABLE_IRQ(void) {
        __asm volatile ("csrsi mstatus, 8" ::: "memory");
    }
#else
    #error "AkieGUI: Please implement AkieGUI_GET_PRIMASK(), AkieGUI_SET_PRIMASK(), AkieGUI_DISABLE_IRQ(), AkieGUI_ENABLE_IRQ() for your platform"
#endif

/* ===== 终止性错误的停机点 =====
 * 默认关中断后等待中断/死循环；桌面/测试端口可预先定义 AkieGUI_HALT() 覆盖。
 */
#ifndef AkieGUI_HALT
#if defined(AKIEGUI_PORT_ARCH_ARM) || defined(AKIEGUI_PORT_ARCH_RISCV)
    #define AkieGUI_HALT() \
        do { AkieGUI_DISABLE_IRQ(); for (;;) { __asm volatile ("wfi"); } } while (0)
#else
    #define AkieGUI_HALT() do { for (;;) { } } while (0)
#endif
#endif

/* ===== 终止性错误的停机点 =====
 * 默认关中断后死循环；桌面/测试端口可在强制包含的头文件里
 * 预先定义 AkieGUI_HALT() 覆盖它。
 */
#ifndef AkieGUI_HALT
#if defined(AkieGUI_ARCH_ARM)
    #define AkieGUI_HALT() do { AkieGUI_DISABLE_IRQ(); for (;;) { __WFI(); } } while (0)
#else
    #define AkieGUI_HALT() do { for (;;) { } } while (0)
#endif
#endif

/* ===== 临界区保护 ===== */
#if AkieGUI_USE_FREERTOS
    /* FreeRTOS：使用 OS 自带的临界区 */
    #include "FreeRTOS.h"
    #include "task.h"

    #define AkieGUI_ENTER_CRITICAL(primask_save) \
        do { \
            (void)(primask_save); /* 防止未使用警告 */ \
            taskENTER_CRITICAL(); \
        } while(0)

    #define AkieGUI_EXIT_CRITICAL(primask_save) \
        do { \
            (void)(primask_save); \
            taskEXIT_CRITICAL(); \
        } while(0)

#else
    /* 裸机：保存并恢复 PRIMASK。
     * 注意：出口只恢复保存值，绝不能再无条件开中断（旧实现会破坏嵌套临界区）。 */
    #define AkieGUI_ENTER_CRITICAL(primask_save) \
        do { \
            (primask_save) = AkieGUI_GET_PRIMASK(); \
            AkieGUI_DISABLE_IRQ(); \
        } while (0)

    #define AkieGUI_EXIT_CRITICAL(primask_save) \
        do { \
            AkieGUI_SET_PRIMASK(primask_save); \
        } while (0)
#endif

#endif /* __AKIEGUI_PORT_H__ */
