/**
 * @file registry.hpp
 * @brief registry 声明。
 */

#ifndef ORIGIN_LOGGING_DETAIL_REGISTRY_HPP
#define ORIGIN_LOGGING_DETAIL_REGISTRY_HPP

#include <functional>
#include <memory>
#include <mutex>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "origin/common/base/singleton.h"

#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/loggers/logger.hpp"

#include "task_pool.hpp"

#define REGISTRY (origin::logging::detail::Registry::instance())

namespace origin::logging::detail {
class Registry : public common::base::SingletonBase<Registry> {
    friend common::base::SingletonBase<Registry>;

public:
#pragma region root logger
    std::shared_ptr<Logger> root_logger();
    void set_root_logger(std::shared_ptr<Logger> logger);
#pragma endregion

#pragma region logging manager
    void initialize_logger(const std::shared_ptr<Logger>& logger, bool auto_register = true);
    void set_level_all(LogLevel level);
    void flush_on_all(LogLevel level);
    void set_pattern_all(std::string_view pattern);
    void set_formatter_all(std::unique_ptr<Formatter> formatter);
    void apply_all(const std::function<void(const std::shared_ptr<Logger>&)>& fun);
    void shutdown();
#pragma endregion

#pragma region registry
    bool register_logger(std::shared_ptr<Logger> logger);
    void register_or_replace_logger(std::shared_ptr<Logger> logger);
    void remove_logger(std::string_view name);
    void remove_all();
    std::shared_ptr<Logger> get_logger(std::string_view name);
    bool exists(std::string_view name);
    std::vector<std::shared_ptr<Logger>> snapshot_loggers();

    bool set_root_task_pool(std::shared_ptr<TaskPool> task_pool);
    std::shared_ptr<TaskPool> root_task_pool();
#pragma endregion

private:
    bool register_logger_it(std::shared_ptr<Logger> logger);
    void register_or_replace_logger_it(std::shared_ptr<Logger> logger);
    [[nodiscard]] bool exist_it(std::string_view name) const;

protected:
    Registry();
    ~Registry() override = default;

private:
    // root logger
    std::shared_ptr<Logger> root_logger_;

    // container
    std::unordered_map<std::string_view, std::shared_ptr<Logger>> loggers_;
    std::mutex logger_map_mtx_;

    // global options
    LogLevel global_level_{LogLevel::Info};
    LogLevel global_flush_level_{LogLevel::Off};
    std::unique_ptr<Formatter> global_formatter_;
    std::recursive_mutex task_pool_mtx_;
    std::shared_ptr<TaskPool> root_task_pool_;
};
}  // namespace origin::logging::detail

#endif  // ORIGIN_LOGGING_DETAIL_REGISTRY_HPP
