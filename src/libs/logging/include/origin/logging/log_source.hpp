/**
 * @file log_source.hpp
 * @brief 日志来源位置。
 */
#ifndef ORIGIN_LOGGING_LOG_SOURCE_HPP
#define ORIGIN_LOGGING_LOG_SOURCE_HPP

#include <string>

namespace origin::logging {
/**
 * @brief 日志来源，记录“在哪个文件的哪一行、哪个函数里”写的日志。
 *
 * 通常由 `LOG_SRC_LOCAL` 在调用点生成，也可显式构造；带来源参数的入口（如
 * `create_log_msg`）会把它一起带进 `LogMsg`。
 * 成员都是普通字符串，拷贝成本随 `LogMsg` 走，跨动态库边界安全。
 */
struct LogSource {
    std::string file;  // 源文件名，通常由 __FILE__ 填入，可能为空
    int line{0};       // 源文件行号，0 表示未知
    std::string func;  // 函数名，通常由 __FUNCTION__ 填入，可能为空
};
}  // namespace origin::logging

/**
 * @brief 生成当前调用点的 LogSource（`__FILE__` / `__LINE__` / `__FUNCTION__`）。
 *
 * 只能在源文件里使用；不要把它存起来跨 DLL 传递（字符串内容本身是拷贝，安全）。
 */
#define LOG_SRC_LOCAL                    \
    origin::logging::LogSource           \
    {                                    \
        __FILE__, __LINE__, __FUNCTION__ \
    }
/**
 * @brief 生成空的 LogSource（file/func 为空、line 为 0），用于没有调用点信息的场景。
 */
#define LOG_SRC_EMPTY origin::logging::LogSource()

#endif  // ORIGIN_LOGGING_LOG_SOURCE_HPP
