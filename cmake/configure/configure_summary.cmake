include(ProcessorCount)
ProcessorCount(CPU_CORES)

if(CPU_CORES EQUAL 0)
    set(CPU_CORES 1)
endif()

# 顶层构建和嵌入构建都写 origin_build.conf；QtTimer 写 timer_build.conf，两者互不覆盖。
set(BUILD_CONFIG_FILE ${CMAKE_BINARY_DIR}/origin_build.conf)
set(BUILD_CONFIG_SRC  ${CMAKE_CURRENT_LIST_DIR}/build_config.conf.in)

configure_file(
    "${BUILD_CONFIG_SRC}"
    "${BUILD_CONFIG_FILE}"
)

function(origin_summary_print key value)
    string(LENGTH "${key}" _key_len)
    math(EXPR _padding "40 - ${_key_len}")
    if (_padding LESS 1)
        set(_padding 1)
    endif()
    string(REPEAT " " ${_padding} _spaces)
    message(STATUS "${key}:${_spaces}${value}")
endfunction()

message(STATUS "===== Origin configure =====")

# 构建配置
origin_summary_print(CMAKE_PRESET          "${CMAKE_PRESET}")
origin_summary_print(CMAKE_BUILD_TYPE      "${CMAKE_BUILD_TYPE}")
origin_summary_print(CMAKE_GENERATOR       "${CMAKE_GENERATOR}")
origin_summary_print(CMAKE_GENERATOR_PLATFORM "${CMAKE_GENERATOR_PLATFORM}")
origin_summary_print(CMAKE_GENERATOR_TOOLSET "${CMAKE_GENERATOR_TOOLSET}")
origin_summary_print(CMAKE_TOOLCHAIN_FILE  "${CMAKE_TOOLCHAIN_FILE}")
origin_summary_print(ENV_PARAM_FILE        "${ENV_PARAM_FILE}")
origin_summary_print(BUILD_CONFIG_FILE    "${BUILD_CONFIG_FILE}")

# 版本
origin_summary_print(ORIGIN_VERSION        "${ORIGIN_VERSION}")
origin_summary_print(ORIGIN_VERSION_FULL   "${ORIGIN_VERSION_FULL}")
origin_summary_print(ORIGIN_VERSION_NUMERIC "${ORIGIN_VERSION_NUMERIC}")

# 路径
origin_summary_print(PROJECT_SOURCE_DIR    "${PROJECT_SOURCE_DIR}")
origin_summary_print(CMAKE_SOURCE_DIR      "${CMAKE_SOURCE_DIR}")
origin_summary_print(CMAKE_BINARY_DIR      "${CMAKE_BINARY_DIR}")
origin_summary_print(CMAKE_INSTALL_PREFIX  "${CMAKE_INSTALL_PREFIX}")
origin_summary_print(CPACK_PACKAGE_DIRECTORY "${CPACK_PACKAGE_DIRECTORY}")
origin_summary_print(CMAKE_THIRD_PARTY_PATH "${CMAKE_THIRD_PARTY_PATH}")
origin_summary_print(THIRD_PARTY_BUILD_VERSION "${THIRD_PARTY_BUILD_VERSION}")

# 功能开关
origin_summary_print(ORIGIN_BUILD_TESTS    "${ORIGIN_BUILD_TESTS}")
origin_summary_print(ORIGIN_ENABLE_ASAN    "${ORIGIN_ENABLE_ASAN}")
origin_summary_print(ORIGIN_INSTALL        "${ORIGIN_INSTALL}")
origin_summary_print(ORIGIN_DEBUG_LOG_ALL_LEVELS "${ORIGIN_DEBUG_LOG_ALL_LEVELS}")

# 项目自定义的编译选项（警告级别等），全局 CMAKE_*_FLAGS 里看不到；
# 这里保留 CMake 列表的原样（分号分隔），不转成空格，方便调试时区分列表与单字符串
origin_summary_print(ORIGIN_WARNING_OPTIONS "${ORIGIN_WARNING_OPTIONS}")
origin_summary_print(CMAKE_MSVC_RUNTIME_LIBRARY "${CMAKE_MSVC_RUNTIME_LIBRARY}")
origin_summary_print(CMAKE_EXPORT_COMPILE_COMMANDS "${CMAKE_EXPORT_COMPILE_COMMANDS}")

# 平台
origin_summary_print(CMAKE_SYSTEM_NAME     "${CMAKE_SYSTEM_NAME}")
origin_summary_print(CMAKE_SYSTEM_VERSION  "${CMAKE_SYSTEM_VERSION}")
origin_summary_print(CMAKE_SYSTEM_PROCESSOR "${CMAKE_SYSTEM_PROCESSOR}")
origin_summary_print(CMAKE_SIZEOF_VOID_P   "${CMAKE_SIZEOF_VOID_P}")
origin_summary_print(CMAKE_LIBRARY_ARCHITECTURE "${CMAKE_LIBRARY_ARCHITECTURE}")
origin_summary_print(CMAKE_CROSSCOMPILING  "${CMAKE_CROSSCOMPILING}")
origin_summary_print(CMAKE_SYSROOT         "${CMAKE_SYSROOT}")
origin_summary_print(CMAKE_HOST_SYSTEM_NAME "${CMAKE_HOST_SYSTEM_NAME}")
origin_summary_print(CMAKE_HOST_SYSTEM_VERSION "${CMAKE_HOST_SYSTEM_VERSION}")
origin_summary_print(CMAKE_HOST_SYSTEM_PROCESSOR "${CMAKE_HOST_SYSTEM_PROCESSOR}")
origin_summary_print(CPU_CORES             "${CPU_CORES}")
origin_summary_print(CMAKE_VERSION         "${CMAKE_VERSION}")

# 平台专属（其它平台为空）
origin_summary_print(CMAKE_OSX_ARCHITECTURES "${CMAKE_OSX_ARCHITECTURES}")
origin_summary_print(CMAKE_OSX_SYSROOT       "${CMAKE_OSX_SYSROOT}")
origin_summary_print(CMAKE_OSX_DEPLOYMENT_TARGET "${CMAKE_OSX_DEPLOYMENT_TARGET}")
origin_summary_print(CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION "${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}")

# 编译器
origin_summary_print(CMAKE_C_COMPILER      "${CMAKE_C_COMPILER}")
origin_summary_print(CMAKE_C_COMPILER_ID   "${CMAKE_C_COMPILER_ID}")
origin_summary_print(CMAKE_C_COMPILER_VERSION "${CMAKE_C_COMPILER_VERSION}")
origin_summary_print(CMAKE_C_COMPILER_FRONTEND_VARIANT "${CMAKE_C_COMPILER_FRONTEND_VARIANT}")
origin_summary_print(CMAKE_C_COMPILER_ARCHITECTURE_ID "${CMAKE_C_COMPILER_ARCHITECTURE_ID}")
origin_summary_print(CMAKE_C_COMPILER_TARGET "${CMAKE_C_COMPILER_TARGET}")
origin_summary_print(CMAKE_CXX_COMPILER    "${CMAKE_CXX_COMPILER}")
origin_summary_print(CMAKE_CXX_COMPILER_ID "${CMAKE_CXX_COMPILER_ID}")
origin_summary_print(CMAKE_CXX_COMPILER_VERSION "${CMAKE_CXX_COMPILER_VERSION}")
origin_summary_print(CMAKE_CXX_COMPILER_FRONTEND_VARIANT "${CMAKE_CXX_COMPILER_FRONTEND_VARIANT}")
origin_summary_print(CMAKE_CXX_COMPILER_ARCHITECTURE_ID "${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}")
origin_summary_print(CMAKE_CXX_COMPILER_TARGET "${CMAKE_CXX_COMPILER_TARGET}")

# 工具链可执行文件（MinGW 的版本资源、静态库打包依赖这些）
origin_summary_print(CMAKE_LINKER           "${CMAKE_LINKER}")
origin_summary_print(CMAKE_AR               "${CMAKE_AR}")
origin_summary_print(CMAKE_RC_COMPILER      "${CMAKE_RC_COMPILER}")

# 编译/链接选项
origin_summary_print(CMAKE_C_FLAGS         "${CMAKE_C_FLAGS}")
origin_summary_print(CMAKE_C_FLAGS_DEBUG   "${CMAKE_C_FLAGS_DEBUG}")
origin_summary_print(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE}")
origin_summary_print(CMAKE_CXX_FLAGS       "${CMAKE_CXX_FLAGS}")
origin_summary_print(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
origin_summary_print(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}")
origin_summary_print(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS}")
origin_summary_print(CMAKE_EXE_LINKER_FLAGS_DEBUG "${CMAKE_EXE_LINKER_FLAGS_DEBUG}")
origin_summary_print(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE}")
origin_summary_print(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS}")
origin_summary_print(CMAKE_SHARED_LINKER_FLAGS_DEBUG "${CMAKE_SHARED_LINKER_FLAGS_DEBUG}")
origin_summary_print(CMAKE_SHARED_LINKER_FLAGS_RELEASE "${CMAKE_SHARED_LINKER_FLAGS_RELEASE}")
