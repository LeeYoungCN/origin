# 显式源文件清单：新增/删除测试文件时同步改这里。
set(SRC_LIST
    debug_logger_test.cpp
    error_code_test.cpp
    kv_test.cpp
    version_test.cpp
)

origin_add_component_tests(${LIB_NAME})
