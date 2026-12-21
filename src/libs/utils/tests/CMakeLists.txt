# 显式源文件清单：新增/删除测试文件时同步改这里。
set(SRC_LIST
    # date_time
    src/test_date_time/test_date_time.cpp
    src/test_date_time/test_date_time_common.cpp
    src/test_date_time/test_date_time_string_date_time.cpp
    src/test_date_time/test_date_time_string_timestamp.cpp
    # filesystem
    src/test_filesystem/file/test_file_info.cpp
    src/test_filesystem/file/test_file_lifecycle.cpp
    src/test_filesystem/file/test_file_read.cpp
    src/test_filesystem/file/test_file_write.cpp
    src/test_filesystem/file/test_file_copy.cpp
    src/test_filesystem/file/test_file_rename.cpp
    src/test_filesystem/file/test_file_writer_st.cpp
    src/test_filesystem/file/test_file_writer_mt.cpp
    src/test_filesystem/path/test_path.cpp
    src/test_filesystem/path/test_make_absolute_path.cpp
    src/test_filesystem/path/test_filename.cpp
    src/test_filesystem/directory/test_directory.cpp
    src/test_filesystem/entry_type/test_entry_type.cpp
    # thread
    src/test_thread/test_thread.cpp
    # error-code APIs
    src/test_error_code_api.cpp
)

origin_add_component_tests(${LIB_NAME} INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/src/test_filesystem)
