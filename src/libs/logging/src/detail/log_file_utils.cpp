/**
 * @file log_file_utils.cpp
 * @brief log_file_utils 实现。
 */
#include "detail/log_file_utils.hpp"

#include <cstdint>
#include <string>
#include <string_view>

#include "origin/common/common_error_code.h"
#include "origin/common/debug/debug_logger.h"
#include "origin/common/types/error_code_types.h"

#include "origin/date_time/date_time.h"
#include "origin/filesystem/filesystem.h"
#include "origin/process/process.h"
#include "origin/utils/utils_error_code.h"

namespace origin::logging::detail {
using namespace origin::filesystem;
using namespace origin::process;
using namespace origin::date_time;

ErrorCode get_default_log_file(const std::string_view suffix, std::string& out)
{
    std::string process;
    if (const auto errc = get_executable_path(process); errc != ERR_COMM_SUCCESS) {
        ORIGIN_DEBUG_ERR("Get default log file failed. msg: \"{}\".", get_utils_err_msg(errc));
        out.clear();
        return errc;
    }

    out = join_paths(
        {get_parent_path(process), "logs", get_stem(process) + "." + std::string(suffix)});
    if (out.empty()) {
        ORIGIN_DEBUG_ERR("Get default log file failed. Process path: \"{}\".", process);
        return ERR_COMM_PARAM_EMPTY;
    }

    return ERR_COMM_SUCCESS;
}

std::string get_default_log_file(const std::string_view suffix)
{
    std::string out;
    (void)get_default_log_file(suffix, out);
    return out;
}

bool delete_file_retry(const std::string_view file,
                       const uint32_t max_retry,
                       const uint32_t interval_ms)
{
    for (uint32_t i = 0; i < max_retry; i++) {
        if (delete_file(file) == ERR_COMM_SUCCESS) {
            ORIGIN_DEBUG_TRACE("Delete file success. file: \"{}\".", file);
            return true;
        }
        sleep_ms(interval_ms);
    }

    ORIGIN_DEBUG_ERR("Delete file failed. file: \"{}\".", file);
    return false;
}

bool rename_file_retry(const std::string_view src,
                       std::string_view dest,
                       const bool overwrite,
                       const uint32_t max_retry,
                       const uint32_t interval_ms)
{
    for (uint32_t i = 0; i < max_retry; i++) {
        if (rename_file(src, dest, overwrite) == ERR_COMM_SUCCESS) {
            ORIGIN_DEBUG_TRACE("Rename file success. file: \"{}\".", dest);
            return true;
        }
        sleep_ms(interval_ms);
    }

    ORIGIN_DEBUG_ERR("Rename file failed. file: \"{}\".", dest);
    return false;
}
}  // namespace origin::logging::detail
