/**
 * @file rotating_file_sink_impl_base.hpp
 * @brief rotating_file_sink_impl_base 声明。
 */
#ifndef ORIGIN_LOGGING_SINKS_DETAIL_ROTATING_FILE_SINK_IMPL_BASE_HPP
#define ORIGIN_LOGGING_SINKS_DETAIL_ROTATING_FILE_SINK_IMPL_BASE_HPP

#include <atomic>
#include <cstdint>
#include <deque>
#include <string>
#include <string_view>
#include <vector>

#include "sinks/detail/basic_file_sink_impl.hpp"

namespace origin::logging::detail {

class RotatingFileSinkImplBase : public BasicFileSinkImpl {
public:
    static constexpr char SPLIT_CHAR = '.';

public:
    RotatingFileSinkImplBase() = delete;
    RotatingFileSinkImplBase(std::string_view file,
                             bool overwrite,
                             uint32_t maxFiles,
                             std::string_view itemName,
                             std::string_view paramStr);
    ~RotatingFileSinkImplBase() override = default;

    [[nodiscard]] std::vector<std::string> get_file_list() const;

protected:
    virtual void init_file_queue() = 0;
    void set_max_files_it(uint32_t maxFiles);
    [[nodiscard]] uint32_t max_files_it() const;
    void push_back_file(std::string_view file);
    void rotate(std::string_view newFile);
    /// 按 _maxFiles 收敛历史文件队列；轮转后必须调用。
    void enforce_max_files();

private:
    std::atomic<uint32_t> _maxFiles{0};
    std::string _itemName;
    std::deque<std::string> _fileQue;
};

}  // namespace origin::logging::detail

#endif  // ORIGIN_LOGGING_SINKS_DETAIL_ROTATING_FILE_SINK_IMPL_BASE_HPP
