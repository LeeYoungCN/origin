if (ORIGIN_BUILD_TESTS)
    set_property(GLOBAL PROPERTY TEST_TIMEOUT 60)

    # ThirdPartyBuild 的接入脚本已把选中预设的 googletest 目录加进 CMAKE_PREFIX_PATH，
    # 这里直接用 googletest 自带的 CMake 包配置（可重定位，不需要自己拼路径）。
    find_package(GTest CONFIG QUIET)

    if (NOT TARGET GTest::gtest)
        message(STATUS "GTest not found, fetching with FetchContent")
        include(${PROJECT_SOURCE_DIR}/cmake/fetch_gtest.cmake)
    endif()
endif()

set_property(GLOBAL PROPERTY ORIGIN_TEST_OBJ_LIST "")
add_subdirectory(libs)

if (ORIGIN_BUILD_TESTS)
    get_property(TEST_OBJ_LIST GLOBAL PROPERTY ORIGIN_TEST_OBJ_LIST)
    message(STATUS "TEST_OBJ_LIST: ${TEST_OBJ_LIST}")
    add_subdirectory(tests)
endif()

