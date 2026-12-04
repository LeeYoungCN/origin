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
    BasicFileSinkImpl(std::string_view file, bool overwrite, std::string_view paramStr);
    void log_it(const LogMsg& logMsg) override;
    void flush_it() override;
    void sink_it(std::string_view message);

    std::string _file;
    std::string _directory;
    std::string _filename;
    std::string _filenameStem;
    std::string _extension;
    filesystem::FileWriter _fileWriter;
};

}  // namespace origin::logging::detail

#endif  // ORIGIN_LOGGING_SINKS_DETAIL_BASIC_FILE_SINK_IMPL_HPP
