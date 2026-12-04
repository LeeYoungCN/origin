/**
 * @file warnings.h
 * @brief 编译器警告控制宏。
 */
#ifndef COMMON_COMPILER_WARNINGS_H
#define COMMON_COMPILER_WARNINGS_H

#include "origin/common/macros/compiler.h"

// 警告级别由构建系统（target 级编译选项）控制；头文件不改变包含方的全局警告状态。
// 需要临时屏蔽警告时，在局部范围内成对使用：
//
//   ORIGIN_WARNINGS_PUSH
//   ...可能触发警告的声明...
//   ORIGIN_WARNINGS_POP
#if COMPILER_MSVC
#define ORIGIN_WARNINGS_PUSH _Pragma("warning(push, 4)")
#define ORIGIN_WARNINGS_POP  _Pragma("warning(pop)")
// MSVC 对导出类中的 STL/pImpl 成员误报“需要 DLL 接口”，pImpl 类局部屏蔽。
#define ORIGIN_WARNINGS_DISABLE_4251 _Pragma("warning(disable : 4251)")
#elif COMPILER_GCC || COMPILER_CLANG
#define ORIGIN_WARNINGS_PUSH _Pragma("GCC diagnostic push")
#define ORIGIN_WARNINGS_POP  _Pragma("GCC diagnostic pop")
#define ORIGIN_WARNINGS_DISABLE_4251
#else
#define ORIGIN_WARNINGS_PUSH
#define ORIGIN_WARNINGS_POP
#define ORIGIN_WARNINGS_DISABLE_4251
#endif

// 屏蔽"未使用变量"警告（用于必须定义但暂时不用的变量）
#define UNUSED(var) (void)(var)

#endif  // COMMON_COMPILER_WARNINGS_H
