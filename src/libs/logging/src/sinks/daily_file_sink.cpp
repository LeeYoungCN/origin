/**
 * @file daily_file_sink.cpp
 * @brief daily_file_sink 实现。
 */
#include "origin/logging/sinks/daily_file_sink.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "origin/logging/sinks/sink_base.hpp"

#include "sinks/detail/daily_file_sink_impl.hpp"

namespace origin::logging {
using detail::DailyFileSinkImpl;

DailyFileSink::DailyFileSink() : SinkBase(std::make_unique<DailyFileSinkImpl>()) {}

DailyFileSink::DailyFileSink(const std::string_view file, const bool overwrite)
    : SinkBase(std::make_unique<DailyFileSinkImpl>(file, overwrite))
{
}

DailyFileSink::DailyFileSink(const std::string_view file,
                             const uint32_t hour,
                             const uint32_t minute,
                             const bool overwrite)
    : SinkBase(std::make_unique<DailyFileSinkImpl>(file, hour, minute, overwrite))
{
}

DailyFileSink::DailyFileSink(const std::string_view file,
                             const uint32_t hour,
                             const uint32_t minute,
                             const uint32_t max_files,
                             const bool overwrite)
    : SinkBase(std::make_unique<DailyFileSinkImpl>(file, hour, minute, max_files, overwrite))

{
}

std::string DailyFileSink::file() const
{
    throw_if_pimpl_null();
    return dynamic_cast<const DailyFileSinkImpl*>(p_impl_.get())->file();
}

std::vector<std::string> DailyFileSink::get_file_list() const
{
    throw_if_pimpl_null();
    return dynamic_cast<DailyFileSinkImpl*>(p_impl_.get())->get_file_list();
}

void DailyFileSink::set_max_files(const uint32_t max_files)
{
    throw_if_pimpl_null();
    return dynamic_cast<DailyFileSinkImpl*>(p_impl_.get())->set_max_files(max_files);
}

uint32_t DailyFileSink::max_files() const
{
    throw_if_pimpl_null();
    return dynamic_cast<DailyFileSinkImpl*>(p_impl_.get())->max_files();
}

}  // namespace origin::logging
