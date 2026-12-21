/**
 * @file log_file_utils.hpp
 * @brief log_file_utils 声明。
 */
#ifndef ORIGIN_LOGGING_DETAIL_LOG_FILE_UTILS_HPP
#define ORIGIN_LOGGING_DETAIL_LOG_FILE_UTILS_HPP

#include <cstdint>
#include <string>
#include <string_view>

#include "origin/common/types/error_code_types.h"

namespace origin::logging::detail {
[[nodiscard]] ErrorCode get_default_log_file(std::string_view suffix, std::string& out);
std::string get_default_log_file(std::string_view suffix = "log");

bool delete_file_retry(std::string_view file, uint32_t max_retry, uint32_t interval_ms);

bool rename_file_retry(std::string_view src,
                       std::string_view dest,
                       bool overwrite,
                       uint32_t max_retry,
                       uint32_t interval_ms);

}  // namespace origin::logging::detail

#endif  // ORIGIN_LOGGING_DETAIL_LOG_FILE_UTILS_HPP
