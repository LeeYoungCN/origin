# 显式源文件清单：新增/删除测试文件时同步改这里。
set(SRC_LIST
    # date_time
    src/test_date_time/test_date_time.cpp
    src/test_date_time/test_date_time_common.cpp
    src/test_date_time/test_date_time_string_date_time.cpp
    src/test_date_time/test_date_time_string_timestamp.cpp
    # filesystem
    src/test_filesystem/test_filesystem_directory.cpp
    src/test_filesystem/test_filesystem_file.cpp
    src/test_filesystem/test_make_absolute_path.cpp
    src/test_filesystem/test_filesystem_entry_type.cpp
    src/test_filesystem/test_filesystem_path.cpp
    src/test_filesystem/test_filesystem_filename.cpp
    src/test_filesystem/test_file_writer.cpp
    # thread
    src/test_thread/test_thread.cpp
    # error-code APIs
    src/test_error_code_api.cpp
)

origin_add_component_tests(${LIB_NAME})
