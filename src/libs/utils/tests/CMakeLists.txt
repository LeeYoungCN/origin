# 显式源文件清单：新增/删除测试文件时同步改这里。
set(SRC_LIST
    # date_time
    date_time/date_time_st_format_time_buffer_test.cpp
    date_time/date_time_st_format_time_string_test.cpp
    date_time/date_time_utils_month_name_test.cpp
    date_time/date_time_utils_weekday_name_test.cpp
    date_time/timestamp_and_date_time_st_test.cpp
    date_time/timestamp_format_time_buffer_test.cpp
    date_time/timestamp_format_time_string_test.cpp
    # filesystem
    filesystem/file/file_copy_test.cpp
    filesystem/file/file_info_test.cpp
    filesystem/file/file_lifecycle_test.cpp
    filesystem/file/file_read_test.cpp
    filesystem/file/file_rename_test.cpp
    filesystem/file/file_write_test.cpp
    filesystem/file/file_writer_st_test.cpp
    filesystem/file/file_writer_mt_test.cpp
    filesystem/path/path_test.cpp
    filesystem/path/make_absolute_path_test.cpp
    filesystem/path/filename_test.cpp
    filesystem/path/relative_path_test.cpp
    filesystem/directory/directory_test.cpp
    filesystem/entry_type/entry_type_test.cpp
    # thread
    thread/thread_test.cpp
    # error-code APIs
    error_code/common_error_code_api_test.cpp
    error_code/date_time_error_code_api_test.cpp
    error_code/strings_error_code_api_test.cpp
    # 测试辅助
    detail/date_time_test_util.cpp
)

origin_add_component_tests(${LIB_NAME} INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
