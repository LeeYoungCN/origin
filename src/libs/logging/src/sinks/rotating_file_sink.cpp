/**
 * @file rotating_file_sink.cpp
 * @brief rotating_file_sink 实现。
 */
#include "origin/logging/sinks/rotating_file_sink.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "origin/logging/sinks/sink_base.hpp"

#include "sinks/detail/rotating_file_sink_impl.hpp"

namespace origin::logging {
using namespace origin::filesystem;
using detail::RotatingFileSinkImpl;

RotatingFileSink::RotatingFileSink() : SinkBase(std::make_unique<RotatingFileSinkImpl>()) {}

RotatingFileSink::RotatingFileSink(const std::string_view file, const bool rotate_on_open)
    : SinkBase(std::make_unique<RotatingFileSinkImpl>(file, rotate_on_open))
{
}

RotatingFileSink::RotatingFileSink(const std::string_view file,
                                   const uint32_t max_file_size,
                                   const uint32_t max_files,
                                   const bool rotate_on_open)
    : SinkBase(
          std::make_unique<RotatingFileSinkImpl>(file, max_file_size, max_files, rotate_on_open))
{
}

std::string RotatingFileSink::file() const
{
    throw_if_pimpl_null();
    return dynamic_cast<const RotatingFileSinkImpl*>(p_impl_.get())->file();
}

std::vector<std::string> RotatingFileSink::get_file_list() const
{
    throw_if_pimpl_null();
    return dynamic_cast<RotatingFileSinkImpl*>(p_impl_.get())->get_file_list();
}

void RotatingFileSink::set_max_file_size(uint32_t max_file_size) const
{
    throw_if_pimpl_null();
    dynamic_cast<RotatingFileSinkImpl*>(p_impl_.get())->set_max_file_size(max_file_size);
}

uint32_t RotatingFileSink::max_file_size() const
{
    throw_if_pimpl_null();
    return dynamic_cast<RotatingFileSinkImpl*>(p_impl_.get())->max_file_size();
}

void RotatingFileSink::set_max_files(const uint32_t max_files) const
{
    throw_if_pimpl_null();
    return dynamic_cast<RotatingFileSinkImpl*>(p_impl_.get())->set_max_files(max_files);
}

uint32_t RotatingFileSink::max_files() const
{
    throw_if_pimpl_null();
    return dynamic_cast<RotatingFileSinkImpl*>(p_impl_.get())->max_files();
}

}  // namespace origin::logging
