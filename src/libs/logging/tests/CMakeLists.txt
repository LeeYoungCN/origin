# 显式源文件清单：新增/删除测试文件时同步改这里。
set(SRC_LIST
    # 测试辅助
    detail/common.cpp
    detail/mock_sinks/base_test_sink.cpp
    detail/mock_sinks/log_content_buffer_sink.cpp
    detail/mock_sinks/tid_msg_map_sink.cpp
    # C API
    c_api/async_logger_st_test.cpp
    c_api/logger_st_api_test.cpp
    c_api/registry_c_test.cpp
    c_api/root_logger_c_test.cpp
    c_api/sink_st_api_test.cpp
    c_api/sync_logger_st_test.cpp
    # loggers
    loggers/async_logger_test.cpp
    loggers/logger_api_test.cpp
    loggers/logging_api_test.cpp
    loggers/logging_mpmc_test.cpp
    loggers/root_logger_test.cpp
    loggers/sync_logger_test.cpp
    # formatters
    formatters/pattern_formatter_test.cpp
    # sinks
    sinks/basic_file_sink_test.cpp
    sinks/daily_file_sink_test.cpp
    sinks/rotating_file_sink_test.cpp
    sinks/sink_api_test.cpp
)

origin_add_component_tests(${LIB_NAME} INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
