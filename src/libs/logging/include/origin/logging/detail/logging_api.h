/**
 * @file logging_api.h
 * @brief Logging 组件导出宏。
 */
#ifndef ORIGIN_LOGGING_DETAIL_LOGGING_API_H
#define ORIGIN_LOGGING_DETAIL_LOGGING_API_H

#include "origin/common/macros/compiler.h"

// 默认编译动态库：LOGGING_STATIC 下为空；Windows + MSVC 动态库用
// dllexport/dllimport（由 LOGGING_BUILD_SHARED 区分构建方与使用方）；其余平台用
// visibility("default") 导出符号。
#ifdef LOGGING_STATIC
#define LOGGING_API
#else  // LOGGING_STATIC
#if OS_WINDOWS && COMPILER_MSVC
#ifdef LOGGING_BUILD_SHARED
#define LOGGING_API __declspec(dllexport)
#else  // LOGGING_BUILD_SHARED
#define LOGGING_API __declspec(dllimport)
#endif  // LOGGING_BUILD_SHARED
#else   // OS_WINDOWS && COMPILER_MSVC
#define LOGGING_API __attribute__((visibility("default")))
#endif  // OS_WINDOWS && COMPILER_MSVC
#endif  // LOGGING_STATIC

#endif  //  ORIGIN_LOGGING_DETAIL_LOGGING_API_H
