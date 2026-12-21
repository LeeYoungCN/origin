/**
 * @file basic_file_sink.cpp
 * @brief basic_file_sink 实现。
 */
#include "origin/logging/sinks/basic_file_sink.hpp"

#include <memory>
#include <string>
#include <string_view>

#include "origin/logging/sinks/sink_base.hpp"

#include "sinks/detail/basic_file_sink_impl.hpp"

namespace origin::logging {
using detail::BasicFileSinkImpl;

BasicFileSink::BasicFileSink() : SinkBase(std::make_unique<BasicFileSinkImpl>()) {}

BasicFileSink::BasicFileSink(const std::string_view file, const bool overwrite)
    : SinkBase(std::make_unique<BasicFileSinkImpl>(file, overwrite))
{
}

std::string BasicFileSink::file() const
{
    throw_if_pimpl_null();
    return dynamic_cast<const BasicFileSinkImpl*>(p_impl_.get())->file();
}

}  // namespace origin::logging
