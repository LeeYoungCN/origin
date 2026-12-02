# 显式源文件清单：新增/删除测试文件时同步改这里。
set(SRC_LIST
    src/test_version.cpp
)

origin_add_component_tests(${LIB_NAME})
