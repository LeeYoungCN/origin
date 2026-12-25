set(LIB_NAME utils)

# 显式源文件清单：新增/删除源文件时同步改这里。
set(SRC_LIST
    # date_time
    src/date_time/date_time_utils.cpp
    src/date_time/date_time_utils_string.cpp
    # utf8
    src/detail/utf8.cpp
    # filesystem
    src/filesystem/directory.cpp
    src/filesystem/entry_type.cpp
    src/filesystem/file.cpp
    src/filesystem/file_io.cpp
    src/filesystem/file_writer.cpp
    src/filesystem/path.cpp
    src/filesystem/detail/directory_impl.cpp
    src/filesystem/detail/entry_type_impl.cpp
    src/filesystem/detail/error_code_conversion.cpp
    src/filesystem/detail/file_impl.cpp
    src/filesystem/detail/file_io_impl.cpp
    src/filesystem/detail/file_writer_impl.cpp
    src/filesystem/detail/log_format.cpp
    src/filesystem/detail/path_encoding.cpp
    src/filesystem/detail/path_impl.cpp
    src/filesystem/detail/native/file_handle.cpp
    src/filesystem/detail/native/file_platform.cpp
    src/filesystem/detail/native/path_platform.cpp
    # process / string / thread
    src/process/process.cpp
    src/strings.cpp
    src/thread_utils.cpp
)
add_library(${LIB_NAME} SHARED ${SRC_LIST})
target_compile_definitions(${LIB_NAME} PRIVATE UTILS_BUILD_SHARED)

origin_add_component(${LIB_NAME})

target_link_libraries(${LIB_NAME} PUBLIC common)

if (ORIGIN_BUILD_TESTS)
    add_subdirectory(tests)
endif()
