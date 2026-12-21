/**
 * @file log_content_buffer_sink.hpp
 * @brief log_content_buffer_sink 测试。
 */
#ifndef LOGGING_TEST_LOG_CONTENT_BUFFER_SINK_HPP
#define LOGGING_TEST_LOG_CONTENT_BUFFER_SINK_HPP

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "origin/logging/log_msg.hpp"

#include "detail/mock_sinks/base_test_sink.hpp"

using namespace origin::logging;

namespace logging_test {
class LogContentBufferSink : public BaseTestSink {
public:
    LogContentBufferSink();
    ~LogContentBufferSink() override = default;
    explicit LogContentBufferSink(uint32_t capacity);

    [[nodiscard]] uint32_t capacity() const;
    const std::vector<std::string>& buffer();
    const std::vector<std::string>& disk();

protected:
    void log_it(const LogMsg& log_msg) override;
    void flush_it() override;
    void clear_it() override;

    void sink_it(std::string_view message);

private:
    uint32_t capacity_;
    std::vector<std::string> buffer_;
    std::vector<std::string> disk_;
};
}  // namespace logging_test

#endif  // LOGGING_TEST_LOG_CONTENT_BUFFER_SINK_HPP
