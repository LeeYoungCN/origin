/**
 * @file registry.cpp
 * @brief registry 实现。
 */
#include "detail/registry.hpp"

#include <functional>
#include <memory>
#include <mutex>
#include <ranges>
#include <string_view>
#include <utility>
#include <vector>

#include "origin/common/debug/debug_logger.hpp"

#include "origin/logging/detail/constants.h"
#include "origin/logging/formatters/formatter.hpp"
#include "origin/logging/formatters/pattern_formatter.hpp"
#include "origin/logging/log_level.hpp"
#include "origin/logging/loggers/logger.hpp"
#include "origin/logging/loggers/sync_logger.hpp"
#include "origin/logging/sinks/stdout_sink.hpp"

#include "task_pool.hpp"

namespace origin::logging::detail {

Registry::Registry() : global_formatter_(new PatternFormatter())
{
    root_logger_ =
        std::make_shared<SyncLogger>(LOGGING_ROOT_LOGGER_NAME, std::make_shared<StdoutSink>());
    loggers_[root_logger_->name()] = root_logger_;
}

#pragma region root logger
std::shared_ptr<Logger> Registry::root_logger()
{
    std::lock_guard const lock(logger_map_mtx_);
    if (root_logger_ == nullptr) {
        ORIGIN_DEBUG_ERROR("Root logger is nullptr.");
        return nullptr;
    }
    return root_logger_;
}

void Registry::set_root_logger(std::shared_ptr<Logger> logger)
{
    if (logger == nullptr) {
        ORIGIN_DEBUG_ERROR("Set root logger failed. new_logger nullptr.");
        return;
    }
    std::lock_guard const lock(logger_map_mtx_);
    register_or_replace_logger_it(logger);
    root_logger_ = std::move(logger);
}
#pragma endregion

#pragma region logging manager
void Registry::initialize_logger(const std::shared_ptr<Logger>& logger, const bool auto_register)
{
    if (logger == nullptr) {
        ORIGIN_DEBUG_ERROR("Initialize logger failed. logger nullptr.");
        return;
    }
    std::lock_guard const lock(logger_map_mtx_);
    logger->set_formatter(global_formatter_->clone());
    logger->set_level(global_level_);
    logger->flush_on(global_flush_level_);

    if (auto_register) {
        register_or_replace_logger_it(logger);
    }
}

void Registry::set_level_all(const LogLevel level)
{
    {
        std::lock_guard const lock(logger_map_mtx_);
        global_level_ = level;
    }

    apply_all([level](const std::shared_ptr<Logger>& logger) { logger->set_level(level); });
}

void Registry::flush_on_all(const LogLevel level)
{
    {
        std::lock_guard const lock(logger_map_mtx_);
        global_flush_level_ = level;
    }

    apply_all([level](const std::shared_ptr<Logger>& logger) { logger->flush_on(level); });
}

void Registry::set_pattern_all(const std::string_view pattern)
{
    set_formatter_all(std::make_unique<PatternFormatter>(pattern));
}

void Registry::set_formatter_all(std::unique_ptr<Formatter> formatter)
{
    if (formatter == nullptr) {
        ORIGIN_DEBUG_ERROR("Set formatter failed. formatter nullptr");
        return;
    }

    std::unique_ptr<Formatter> formatter_snapshot;
    {
        std::lock_guard const lock(logger_map_mtx_);
        global_formatter_ = std::move(formatter);
        formatter_snapshot = global_formatter_->clone();
    }

    apply_all([&formatter_snapshot](const std::shared_ptr<Logger>& logger) {
        logger->set_formatter(formatter_snapshot);
    });
}

void Registry::apply_all(const std::function<void(const std::shared_ptr<Logger>&)>& fun)
{
    for (const auto& logger : snapshot_loggers()) {
        fun(logger);
    }
}

void Registry::shutdown()
{
    remove_all();
    {
        std::lock_guard<std::recursive_mutex> const lock(task_pool_mtx_);
        if (root_task_pool_ != nullptr) {
            root_task_pool_.reset();
        }
    }
    ORIGIN_DEBUG_DBG("Logging module shutdown.");
}

#pragma endregion

#pragma region registry
bool Registry::register_logger(std::shared_ptr<Logger> logger)
{
    if (logger == nullptr) {
        ORIGIN_DEBUG_ERROR("Register logger failed. logger nullptr.");
        return false;
    }
    std::lock_guard const lock(logger_map_mtx_);
    return register_logger_it(std::move(logger));
}

void Registry::register_or_replace_logger(std::shared_ptr<Logger> logger)
{
    if (logger == nullptr) {
        ORIGIN_DEBUG_ERROR("Register or replace logger failed. logger nullptr.");
        return;
    }
    std::lock_guard const lock(logger_map_mtx_);
    register_or_replace_logger_it(std::move(logger));
}

void Registry::remove_logger(const std::string_view name)
{
    std::lock_guard const lock(logger_map_mtx_);
    const bool is_default_logger = root_logger_ != nullptr && root_logger_->name() == name;
    loggers_.erase(name);
    if (is_default_logger) {
        root_logger_.reset();
        ORIGIN_DEBUG_DBG("Remove root logger. Name: {}.", name);
    }
}

void Registry::remove_all()
{
    {
        std::lock_guard const lock(logger_map_mtx_);
        if (root_logger_ != nullptr) {
            root_logger_.reset();
        }
        loggers_.clear();
    }
    ORIGIN_DEBUG_DBG("Remove all loggers.");
}

std::shared_ptr<Logger> Registry::get_logger(const std::string_view name)
{
    std::lock_guard const lock(logger_map_mtx_);
    const auto it = loggers_.find(name);
    return it == loggers_.end() ? nullptr : it->second;
}

bool Registry::exists(const std::string_view name)
{
    std::lock_guard const lock(logger_map_mtx_);
    return exist_it(name);
}

std::vector<std::shared_ptr<Logger>> Registry::snapshot_loggers()
{
    std::lock_guard const lock(logger_map_mtx_);
    std::vector<std::shared_ptr<Logger>> loggers;
    loggers.reserve(loggers_.size());
    for (const auto& logger : loggers_ | std::views::values) {
        loggers.push_back(logger);
    }
    return loggers;
}

bool Registry::set_root_task_pool(std::shared_ptr<TaskPool> task_pool)
{
    if (task_pool == nullptr) {
        ORIGIN_DEBUG_ERROR("Set root task pool failed. task_pool nullptr.");
        return false;
    }
    std::lock_guard<std::recursive_mutex> const lock(task_pool_mtx_);
    if (root_task_pool_ != nullptr) {
        ORIGIN_DEBUG_ERROR("Set root task pool failed. Root task pool already exists.");
        return false;
    }
    root_task_pool_ = std::move(task_pool);
    return true;
}

std::shared_ptr<TaskPool> Registry::root_task_pool()
{
    std::lock_guard const lock(task_pool_mtx_);
    if (root_task_pool_ == nullptr) {
        ORIGIN_DEBUG_ERROR("Root task pool is nullptr.");
        return nullptr;
    }
    return root_task_pool_;
}
#pragma endregion

#pragma region private
bool Registry::register_logger_it(std::shared_ptr<Logger> logger)
{
    if (exist_it(logger->name())) {
        ORIGIN_DEBUG_ERROR("Register logger failed. Already exist. Name: {}.", logger->name());
        return false;
    }
    loggers_[logger->name()] = std::move(logger);
    return true;
}

void Registry::register_or_replace_logger_it(std::shared_ptr<Logger> logger)
{
    loggers_[logger->name()] = std::move(logger);
}

bool Registry::exist_it(const std::string_view name) const
{
    return (loggers_.contains(name));
}
#pragma endregion
}  // namespace origin::logging::detail
