# 显式源文件清单：新增/删除测试文件时同步改这里。
set(SRC_LIST
    blocking_queue_test.cpp
    concurrent_blocking_queue_mt_test.cpp
    concurrent_blocking_queue_st_test.cpp
)

origin_add_component_tests(${LIB_NAME} LIBRARIES Common Utils)
