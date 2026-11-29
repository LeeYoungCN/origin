# GTest 源码缓存：所有 preset 共用一份源码，构建目录留在各 preset 的 _deps 下。
# 这样 MinGW/MSVC 不会共用同一个 googletest-build，避免生成器冲突。
set(ORIGIN_GTEST_CACHE_DIR "${PROJECT_SOURCE_DIR}/external/googletest-src"
    CACHE PATH "FetchContent 下载 googletest 的源码目录")

include(FetchContent)

if (EXISTS "${ORIGIN_GTEST_CACHE_DIR}/CMakeLists.txt")
  # 已经下载过：只声明 SOURCE_DIR，完全跳过 download/update 步骤
  FetchContent_Declare(
    googletest
    SOURCE_DIR "${ORIGIN_GTEST_CACHE_DIR}"
  )
else()
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    # 1.12.1(2022) 自身用 /W4 /WX 编译，clang-cl 16+ 的 /W4 会打开
    # -Wcharacter-conversion，命中 gtest-printers.h 里 char16_t/char8_t ->
    # char32_t 的隐式转换，再被 /WX 升级成 error。v1.18.0 起 gtest 不再对
    # 自身用 /WX。
    GIT_TAG        v1.18.0
    GIT_SHALLOW    TRUE
    SOURCE_DIR     "${ORIGIN_GTEST_CACHE_DIR}"
  )
endif()

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
# gtest 的安装规则默认开启（INSTALL_GTEST 默认 ON），会把 include/gtest、
# lib/cmake/GTest 和 libgtest*.a 一起装进我们的安装前缀；嵌入式使用必须关掉。
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
# 项目只用到 gtest 本体，不构建 gmock，省编译时间也少一套安装项。
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# v1.18.0 的 gtest-printers.h 仍保留 ImplicitCast_<char32_t>(char16_t/char8_t)；
# clang-cl 的 /W4 会报 -Wcharacter-conversion（现在只是 warning，不会 error）。
# 只对 gtest 自身的目标关掉这一条，不影响项目代码的警告策略。
if (MSVC AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  foreach(tgt gtest gtest_main gmock gmock_main)
    if (TARGET ${tgt})
      target_compile_options(${tgt} PRIVATE -Wno-character-conversion)
    endif()
  endforeach()
endif()

# MSVC 的 STL 会给 std::string / vector / optional 的 ASan 注解打 detect_mismatch 标记
# （见 __msvc_sanitizer_annotate_container.hpp）：带 /fsanitize=address 的 TU 是 1，
# 不带的 googletest 是 0，同一 exe 混链时 link.exe 直接报 LNK1319。
# Origin 的测试目标都带 ASan，所以 gtest 必须用同样的开关编译。
if (ORIGIN_ENABLE_ASAN AND MSVC AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  foreach(tgt gtest gtest_main gmock gmock_main)
    if (TARGET ${tgt})
      target_compile_options(${tgt} PRIVATE /fsanitize=address /Zi)
    endif()
  endforeach()
endif()
