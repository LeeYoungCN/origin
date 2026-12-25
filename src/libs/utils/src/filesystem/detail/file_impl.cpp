/**
 * @file file_impl.cpp
 * @brief 内部文件操作的实现。
 */
#include "filesystem/detail/file_impl.hpp"

#include <filesystem>
#include <string>
#include <string_view>

#include "origin/common/error/error_codes.h"
#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "filesystem/detail/entry_type_impl.hpp"
#include "filesystem/detail/log_format.hpp"

namespace origin::filesystem::detail {

ErrorCode is_file(const std::filesystem::path& fs_path, bool& out, std::string_view param)
{
    const std::string context =
        param.empty() ? format_path_field("file", fs_path) : std::string(param);
    EntryType type = EntryType::Unknown;
    if (const ErrorCode err_code = get_entry_type(fs_path, type, context);
        err_code != ERR_COMM_SUCCESS) {
        return err_code;
    }
    out = type == EntryType::File;
    return ERR_COMM_SUCCESS;
}

}  // namespace origin::filesystem::detail
