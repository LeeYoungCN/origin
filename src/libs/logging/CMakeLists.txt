set(LIB_NAME Logging)

# 显式源文件清单：新增/删除源文件时同步改这里。
set(SRC_LIST
    # C API
    src/c/detail/common_c.cpp
    src/c/formatter_st.cpp
    src/c/logger_st.cpp
    src/c/log_level_c.cpp
    src/c/logging_c.cpp
    src/c/sink_st.cpp
    src/c/task_pool_st.cpp
    # formatters
    src/formatters/formatter_base.cpp
    src/formatters/pattern_formatter.cpp
    src/formatters/detail/pattern_formatter_impl.cpp
    # detail
    src/detail/log_file_utils.cpp
    src/detail/registry.cpp
    src/task_pool.cpp
    # loggers
    src/loggers/async_logger.cpp
    src/loggers/logger_base.cpp
    src/loggers/sync_logger.cpp
    src/loggers/detail/async_logger_impl.cpp
    src/loggers/detail/logger_impl_base.cpp
    src/loggers/detail/sync_logger_impl.cpp
    # sinks
    src/sinks/basic_file_sink.cpp
    src/sinks/daily_file_sink.cpp
    src/sinks/rotating_file_sink.cpp
    src/sinks/sink_base.cpp
    src/sinks/stderr_sink.cpp
    src/sinks/stdout_sink.cpp
    src/sinks/detail/basic_file_sink_impl.cpp
    src/sinks/detail/daily_file_sink_impl.cpp
    src/sinks/detail/rotating_file_sink_impl.cpp
    src/sinks/detail/rotating_file_sink_impl_base.cpp
    src/sinks/detail/sink_impl_base.cpp
    src/sinks/detail/stream_sink_impl.cpp
    # root
    src/logging.cpp
    src/log_level.cpp
    src/log_msg.cpp
)
add_library(${LIB_NAME} SHARED ${SRC_LIST})
target_compile_definitions(${LIB_NAME} PRIVATE LOGGING_BUILD_SHARED)

origin_add_component(${LIB_NAME})

target_link_libraries(${LIB_NAME} PUBLIC Common Container Utils)


if (ORIGIN_BUILD_TESTS)
    add_subdirectory(tests)
endif()
