/**
 * @file basic_file_sink_impl.hpp
 * @brief basic_file_sink_impl 声明。
 */

#ifndef ORIGIN_LOGGING_SINKS_DETAIL_BASIC_FILE_SINK_IMPL_HPP
#define ORIGIN_LOGGING_SINKS_DETAIL_BASIC_FILE_SINK_IMPL_HPP

#include <string>
#include <string_view>

#include "origin/filesystem/file_writer.h"

#include "origin/logging/log_msg.hpp"

#include "sinks/detail/sink_impl_base.hpp"

namespace origin::logging::detail {
class BasicFileSinkImpl : public SinkImplBase {
public:
    BasicFileSinkImpl();
    ~BasicFileSinkImpl() override = default;
    explicit BasicFileSinkImpl(std::string_view file, bool overwrite = true);

    [[nodiscard]] const std::string& file() const;

protected:
    BasicFileSinkImpl(std::string_view file, bool overwrite, std::string_view param_str);
    void log_it(const LogMsg& log_msg) override;
    void flush_it() override;
    void sink_it(std::string_view message);

    std::string file_;
    std::string directory_;
    std::string filename_;
    std::string filename_stem_;
    std::string extension_;
    filesystem::FileWriter file_writer_;
};

}  // namespace origin::logging::detail

#endif  // ORIGIN_LOGGING_SINKS_DETAIL_BASIC_FILE_SINK_IMPL_HPP
