/**
 * @file common_api.h
 * @brief Common 组件导出宏。
 */
#ifndef COMMON_COMMON_API_H
#define COMMON_COMMON_API_H
#include "origin/common/macros/compiler.h"

#if COMPILER_MSVC
#ifdef COMMON_BUILD_SHARED
#define COMMON_API __declspec(dllexport)
#else
#define COMMON_API __declspec(dllimport)
#endif
#else
#define COMMON_API __attribute__((visibility("default")))
#endif

#endif  // COMMON_COMMON_API_H
