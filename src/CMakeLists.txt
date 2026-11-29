if (ORIGIN_BUILD_TESTS)
    set_property(GLOBAL PROPERTY TEST_TIMEOUT 60)

    # MSVC 的 STL 会给 std::string / vector / optional 的 ASan 注解打 detect_mismatch 标记：
    # 带 /fsanitize=address 的 TU 是 1，预编译的 googletest（未插桩）是 0，混链会报 LNK1319。
    # 所以 MSVC + ASan 时跳过预编译包，改由 fetch_gtest.cmake 源码构建并给 gtest 加同样的开关。
    if (ORIGIN_ENABLE_ASAN AND MSVC AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(STATUS "ASan on MSVC: skip prebuilt GTest, build it from source")
    else()
        # ThirdPartyBuild 的接入脚本已把选中预设的 googletest 目录加进 CMAKE_PREFIX_PATH，
        # 这里直接用 googletest 自带的 CMake 包配置（可重定位，不需要自己拼路径）。
        find_package(GTest CONFIG QUIET)
    endif()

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

