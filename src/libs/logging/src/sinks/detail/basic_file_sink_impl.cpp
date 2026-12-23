/**
 * @file basic_file_sink_impl.cpp
 * @brief basic_file_sink_impl 实现。
 */
#include "sinks/detail/basic_file_sink_impl.hpp"

#include <format>
#include <stdexcept>
#include <string>
#include <string_view>

#include "origin/common/error/error_codes.h"
#include "origin/common/error/error_message.h"

#include "origin/filesystem/file_writer.h"
#include "origin/filesystem/filesystem.h"

#include "origin/logging/log_msg.hpp"

#include "sinks/detail/sink_impl_base.hpp"

namespace origin::logging::detail {
using namespace origin::filesystem;

BasicFileSinkImpl::BasicFileSinkImpl(const std::string_view file, const bool overwrite)
    : BasicFileSinkImpl(
          file,
          overwrite,
          std::format(
              "BasicFileSinkImpl. file: \"{}\", mode: {}.", file, get_file_mode_str(overwrite)))
{
}

BasicFileSinkImpl::BasicFileSinkImpl(const std::string_view file,
                                     const bool overwrite,
                                     const std::string_view param_str)
    : SinkImplBase(param_str), file_writer_(file, overwrite)
{
    file_ = file_writer_.full_path();

    directory_ = get_parent_path(file_);
    filename_ = get_filename(file_);
    filename_stem_ = get_stem(file_);
    extension_ = get_extension(file_);
}

const std::string& BasicFileSinkImpl::file() const
{
    return file_;
}

void BasicFileSinkImpl::log_it(const LogMsg& log_msg)
{
    std::string content;
    formatter_->format(log_msg, content);
    sink_it(content);
}

void BasicFileSinkImpl::sink_it(const std::string_view message)
{
    if (const auto errc = file_writer_.write_line(message); errc != ERR_COMM_SUCCESS) {
        throw std::runtime_error("Failed to write log: " + std::string(get_error_message(errc)));
    }
}

void BasicFileSinkImpl::flush_it()
{
    if (const auto errc = file_writer_.flush(); errc != ERR_COMM_SUCCESS) {
        throw std::runtime_error("Failed to flush log: " + std::string(get_error_message(errc)));
    }
}

}  // namespace origin::logging::detail
