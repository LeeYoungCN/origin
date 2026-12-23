#!/usr/bin/env bash
echo "Bash version: $BASH_VERSION"
if [ -z "$BASHRC_LOADED" ]; then
    # shellcheck disable=SC1091
    source "${HOME}/.bashrc"
fi

SCRIPT_DIR="$(
    cd "$(dirname "$0")" || exit 1
    pwd
)"
ROOT_DIR="$(
    cd "${SCRIPT_DIR}/.." || exit 1
    pwd
)"

readonly SCRIPT_DIR
readonly ROOT_DIR

OS=$(uname -s)
case "${OS}" in
MINGW* | MSYS* | CYGWIN*) OS="Windows" ;;
esac

readonly OS

# shellcheck disable=SC1091
source "${SCRIPT_DIR}/common_func.sh"

cd "${ROOT_DIR}" || exit 1

readonly BUILD_CACHE_ROOT_DIR="${ROOT_DIR}/out/build"
readonly INSTALL_ROOT_DIR="${ROOT_DIR}/out/install"
readonly TESTING_ROOT_DIR="${ROOT_DIR}/out/Testing"
readonly PACKAGE_ROOT_DIR="${ROOT_DIR}/out/pkg"
readonly TOOLCHAIN_FILE_DIR="${ROOT_DIR}/cmake/toolchains"
gtest_target="origin_test"


arg_enable_clean=0
arg_clean_type="all"

arg_enable_build=0
arg_build_target="all"

arg_enable_configure=0
arg_preset=""

arg_enable_install=0
arg_install_prefix=""

arg_enable_pkg=0
arg_pkg_directory=""

arg_enable_gtest=0
arg_gtest_case="all"

arg_enable_ctest=0
arg_ctest_case="all"

arg_enable_list_param=0

arg_enable_asan=0
arg_build_test=1

preset_array=("")

cmake_source_dir="${ROOT_DIR}"
cmake_binary_dir=""
cmake_test_runtime=""
cmake_install_prefix=""
cpack_package_directory=""
cmake_build_type=""
cmake_toolchain_file=""
cmake_generator=""
cmake_preset=""
cmake_build_target=""
cmake_configure_param_cfg=""
# shellcheck disable=SC2034
ARCHITECTURE="x64"
env_param_file=""
cmake_enable_asan="OFF"
cmake_build_test="ON"

g_is_init_param=0

function print_help() {
    echo "$(basename "$0") [options]"
    echo "Options:"
    echo "    -c, --clean[=<clean-type>]         Clean build cache. Default clean all."
    echo "                                       List all clean type: --clean=list"
    echo ""
    echo "    -s, --preset=<preset-name>         CMake configure preset."
    echo "                                       Windows: win_clang_cl_debug(default),  win_clang_cl_release,"
    echo "                                                win_msvc_x64_debug,            win_msvc_x64_release,"
    echo "                                                win_msvc_x86_debug,            win_msvc_x86_release,"
    echo "                                                win_mingw_debug,               win_mingw_release,"
    echo "                                                win_clang_msvc_debug,          win_clang_msvc_release,"
    echo "                                                win_clang_mingw_debug,         win_clang_mingw_release,"
    echo "                                       Linux:   linux_clang_debug(default),   linux_clang_release"
    echo "                                                linux_gnu_debug,              linux_gnu_release"
    echo "                                       Darwin:  darwin_clang_debug(default),  darwin_clang_release"
    echo ""
    echo "        --configure                    Run CMake configure by preset and problems."
    echo ""
    echo "        --build[=<target-name>]        Run CMake build. Default build all targets."
    echo "                                       Build all targets:    --build(default) or --build=all"
    echo "                                       List all target name: --build=list"
    echo ""
    echo "        --install[=<prefix>]           Run CMake install. Default install all."
    echo "                                       Install prefix: --install=<dir>"
    echo "                                       Default prefix: out/install/<preset>"
    echo ""
    echo "        --gtest[=<case-filter>]        Run gtest test case:         --gtest (all cases)"
    echo "                                       Run filtered cases:         --gtest=Version.*"
    echo "                                       List all cases:             --gtest=list"
    echo "        --gtest-target[=<target>]      Run a single test executable. Default origin_test"
    echo "                                       (aggregate target with all component tests; filter cases with --gtest=<filter>)"
    echo "                                       e.g. --gtest-target=logging_test"
    echo ""
    echo "        --ctest[=<ctest-case>]         Rerun ctest case TEST_ALL:    --ctest or --ctest=all"
    echo "                                       Run target ctest case:        --ctest=<ctest-case>"
    echo "                                       Run last failed ctest case:   --ctest=rerun"
    echo "                                       List all gtest case:          --ctest=list"
    echo ""
    echo "        --pkg[=<out-dir>]              Package the install tree into <out-dir>."
    echo "                                       Default out-dir: out/pkg/<preset>"
    echo "                                       Archive: origin-<version>-<preset>.zip (or .tar.gz)"
    echo "                                       Uses CPack; run --configure first if CPackConfig.cmake is missing."
    echo ""
    echo "        --asan                         Enable asan."
    echo ""
    echo "        --no-test                      Skip building tests (ORIGIN_BUILD_TESTS=OFF)."
    echo ""
    echo "        --list                         List cmake configure param."
    echo ""
    echo "        --help                         Get help info."
}

function clean_env() {
    local build_dir="${BUILD_CACHE_ROOT_DIR}/${cmake_preset}"
    local install_dir="${INSTALL_ROOT_DIR}/${cmake_preset}"
    local testing_dir="${TESTING_ROOT_DIR}/${cmake_preset}_ctest"
    local pkg_dir="${PACKAGE_ROOT_DIR}/${cmake_preset}"

    case "${arg_clean_type}" in
    all)
        rm_dir "${build_dir}"
        rm_dir "${install_dir}"
        rm_dir "${testing_dir}"
        rm_dir "${pkg_dir}"
        ;;
    build)
        rm_dir "${build_dir}"
        ;;
    install)
        rm_dir "${install_dir}"
        ;;
    testing)
        rm_dir "${testing_dir}"
        ;;
    pkg)
        rm_dir "${pkg_dir}"
        ;;
    list)
        echo "all(default), build, install, testing, pkg"
        ;;
    *)
        print_log "Invalid clean type: [${arg_clean_type}] (valid: all, build, install, testing, pkg)" error
        exit 1
        ;;
    esac
}

function list_cmake_configure_param_in_dir() {
    local BLUE=''
    local NC=''
    if [[ -t 1 && "${TERM:-dumb}" != "dumb" && -z "${NO_COLOR:-}" ]]; then
        BLUE=$'\033[34m'
        NC=$'\033[0m'
    fi

    local build_dir="${1}"
    local configure_param_cfg="${build_dir}/origin_build.conf"
    if [ ! -e "${configure_param_cfg}" ]; then
        print_log "configure params file not found: ${configure_param_cfg}" error
        return 1
    fi
    echo "----- ${build_dir} -----"
    while IFS= read -r line; do
        case "${line}" in
        '' | '#'*) continue ;;
        esac
        local key="${line%%=*}"
        local val="${line#*=}"
        local white_space="                              "
        printf "%s%s:%s%s%s\n" "${BLUE}" "${key}" "${white_space:${#key}}" "${val}" "${NC}"
    done <"${configure_param_cfg}"
}

function list_cmake_configure_param() {
    if [ -n "${arg_preset}" ]; then
        list_cmake_configure_param_in_dir "${cmake_binary_dir}"
    else
        find "${BUILD_CACHE_ROOT_DIR}" -mindepth 1 -maxdepth 1 -type d -not -name '.*' -print0 |
            while IFS= read -r -d '' dir; do
                list_cmake_configure_param_in_dir "${dir}"
            done
    fi
}

function init_cmake_preset() {
    case ${OS} in
    Windows)
        cmake_preset="win_clang_cl_debug"
        preset_array=("win_msvc_x64_debug" "win_msvc_x64_release" "win_msvc_x86_debug" "win_msvc_x86_release" "win_mingw_debug" "win_mingw_release" "win_clang_msvc_debug" "win_clang_msvc_release" "win_clang_mingw_debug" "win_clang_mingw_release" "win_clang_cl_debug" "win_clang_cl_release")
        ;;
    Linux)
        cmake_preset="linux_clang_debug"
        preset_array=("linux_gnu_debug" "linux_gnu_release" "linux_clang_debug" "linux_clang_release")
        ;;
    Darwin)
        cmake_preset="darwin_clang_debug"
        preset_array=("darwin_clang_debug" "darwin_clang_release")
        ;;
    *)
        print_log "Unsupported OS: ${OS}"
        exit 1
        ;;
    esac

    if [ -n "${arg_preset}" ]; then
        local matched=0
        local item
        for item in "${preset_array[@]}"; do
            if [ "${item}" = "${arg_preset}" ]; then
                matched=1
                break
            fi
        done

        if [ "${matched}" -eq 1 ]; then
            cmake_preset="${arg_preset}"
        else
            print_log "Unsupported preset: ${arg_preset}." error
            print_log "Available presets: ${preset_array[*]}" error
            exit 1
        fi
    fi
    cmake_binary_dir="${BUILD_CACHE_ROOT_DIR}/${cmake_preset}"
}

function init_cmake_configure_param() {
    case "${OS}" in
    Windows)
        case "${cmake_preset}" in
        win_mingw_debug)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/win_mingw.cmake"
            cmake_generator="MinGW Makefiles"
            cmake_build_type="Debug"
            env_param_file="${SCRIPT_DIR}/load_mingw_env.sh"
            ;;
        win_mingw_release)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/win_mingw.cmake"
            cmake_generator="MinGW Makefiles"
            cmake_build_type="Release"
            env_param_file="${SCRIPT_DIR}/load_mingw_env.sh"
            ;;
        win_clang_msvc_debug)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/win_clang_msvc.cmake"
            cmake_generator="Ninja"
            cmake_build_type="Debug"
            ;;
        win_clang_msvc_release)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/win_clang_msvc.cmake"
            cmake_generator="Ninja"
            cmake_build_type="Release"
            ;;
        win_clang_mingw_debug)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/win_clang_mingw.cmake"
            cmake_generator="MinGW Makefiles"
            cmake_build_type="Debug"
            env_param_file="${SCRIPT_DIR}/load_mingw_env.sh"
            ;;
        win_clang_mingw_release)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/win_clang_mingw.cmake"
            cmake_generator="MinGW Makefiles"
            cmake_build_type="Release"
            env_param_file="${SCRIPT_DIR}/load_mingw_env.sh"
            ;;
        win_msvc_x64_debug)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/win_msvc.cmake"
            cmake_generator="Ninja"
            cmake_build_type="Debug"
            env_param_file="${SCRIPT_DIR}/load_msvc_env.sh"
            ;;
        win_msvc_x64_release)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/win_msvc.cmake"
            cmake_generator="Ninja"
            cmake_build_type="Release"
            env_param_file="${SCRIPT_DIR}/load_msvc_env.sh"
            ;;
        win_msvc_x86_debug)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/win_msvc.cmake"
            cmake_generator="Ninja"
            cmake_build_type="Debug"
            ARCHITECTURE="x86"
            env_param_file="${SCRIPT_DIR}/load_msvc_env.sh"
            ;;
        win_msvc_x86_release)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/win_msvc.cmake"
            cmake_generator="Ninja"
            cmake_build_type="Release"
            # shellcheck disable=SC2034
            ARCHITECTURE="x86"
            env_param_file="${SCRIPT_DIR}/load_msvc_env.sh"
            ;;
        win_clang_cl_debug)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/win_clang_cl.cmake"
            cmake_generator="Ninja"
            cmake_build_type="Debug"
            ;;
        win_clang_cl_release)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/win_clang_cl.cmake"
            cmake_generator="Ninja"
            cmake_build_type="Release"
            ;;
        *)
            print_log "Unknown preset for ${OS}: ${cmake_preset}" error
            exit 1
            ;;
        esac
        ;;
    Linux)
        case "${cmake_preset}" in
        linux_gnu_debug)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/linux_gnu.cmake"
            cmake_generator="Unix Makefiles"
            cmake_build_type="Debug"
            ;;
        linux_gnu_release)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/linux_gnu.cmake"
            cmake_generator="Unix Makefiles"
            cmake_build_type="Release"
            ;;
        linux_clang_debug)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/linux_clang.cmake"
            cmake_generator="Unix Makefiles"
            cmake_build_type="Debug"
            ;;
        linux_clang_release)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/linux_clang.cmake"
            cmake_generator="Unix Makefiles"
            cmake_build_type="Release"
            ;;
        *)
            print_log "Unknown preset for ${OS}: ${cmake_preset}" error
            exit 1
            ;;
        esac
        ;;
    Darwin)
        case "${cmake_preset}" in
        darwin_clang_debug)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/darwin_clang.cmake"
            cmake_generator="Unix Makefiles"
            cmake_build_type="Debug"
            ;;
        darwin_clang_release)
            cmake_toolchain_file="${TOOLCHAIN_FILE_DIR}/darwin_clang.cmake"
            cmake_generator="Unix Makefiles"
            cmake_build_type="Release"
            ;;
        *)
            print_log "Unknown preset for ${OS}: ${cmake_preset}" error
            exit 1
            ;;
        esac
        ;;
    *)
        print_log "Unsupported OS: ${OS}"
        exit 1
        ;;
    esac

    if [ -z "${arg_install_prefix}" ]; then
        cmake_install_prefix="${INSTALL_ROOT_DIR}/${cmake_preset}"
    else
        cmake_install_prefix="${arg_install_prefix}"
    fi

    if [ -z "${arg_pkg_directory}" ]; then
        cpack_package_directory="${PACKAGE_ROOT_DIR}/${cmake_preset}"
    else
        cpack_package_directory="${arg_pkg_directory}"
    fi

    if [ "${arg_enable_asan}" -eq 1 ]; then
        cmake_enable_asan="ON"
    else
        cmake_enable_asan="OFF"
    fi
    if [ "${arg_build_test}" -eq 1 ]; then
        cmake_build_test="ON"
    else
        cmake_build_test="OFF"
    fi
    if [ -n "${env_param_file}" ]; then
        # shellcheck disable=SC1090
        source "${env_param_file}"
    fi
    g_is_init_param=1
    print_log "CMake configure params ready." info
}

function init_cmake_env() {
    if [ "${g_is_init_param}" -eq 1 ]; then
        return 0
    fi

    if [ ! -d "${cmake_binary_dir}" ]; then
        print_log "[${cmake_preset}] build dir is not configured: ${cmake_binary_dir}" error
        exit 1
    fi
    # cp "${cmake_binary_dir}/compile_commands.json" "${BUILD_CACHE_ROOT_DIR}/compile_commands.json"
    cmake_configure_param_cfg="${cmake_binary_dir}/origin_build.conf"

    if [ -e "${cmake_configure_param_cfg}" ]; then
        # shellcheck disable=SC1090
        source "${cmake_configure_param_cfg}"
        g_is_init_param=1
    else
        print_log "configure params file not found: ${cmake_configure_param_cfg}" error
    fi
    if [ -n "${env_param_file}" ]; then
        # shellcheck disable=SC1090
        source "${env_param_file}"
    fi
}

function cmake_configure() {
    rm_dir "${cmake_binary_dir}"
    init_cmake_configure_param

    if cmake \
        -S "${cmake_source_dir}" \
        -B "${cmake_binary_dir}" \
        -G "${cmake_generator}" \
        -DCMAKE_BUILD_TYPE="${cmake_build_type}" \
        -DCMAKE_INSTALL_PREFIX="${cmake_install_prefix}" \
        -DCPACK_PACKAGE_DIRECTORY="${cpack_package_directory}" \
        -DCMAKE_TOOLCHAIN_FILE="${cmake_toolchain_file}" \
        -DCMAKE_PRESET="${cmake_preset}" \
        -DENV_PARAM_FILE="${env_param_file}" \
        -DORIGIN_ENABLE_ASAN="${cmake_enable_asan}" \
        -DORIGIN_BUILD_TESTS="${cmake_build_test}"; then
        print_log "[${cmake_preset}] configure done." info
        cp "${cmake_binary_dir}/compile_commands.json" "${BUILD_CACHE_ROOT_DIR}/compile_commands.json"
    else
        print_log "[${cmake_preset}] configure failed." error
        exit 1
    fi
}

function cmake_build() {
    init_cmake_env

    local cmake_build_target="${arg_build_target}"
    case "${cmake_build_target}" in
    list)
        cmake --build "${cmake_binary_dir}" --target "help"
        ;;
    *)
        if cmake --build "${cmake_binary_dir}" --target "${cmake_build_target}" -j4; then
            print_log "[${cmake_preset}] build done." info
        else
            print_log "[${cmake_preset}] build failed." error
            exit 1
        fi
        ;;
    esac
}

function cmake_install() {
    init_cmake_env

    if [ -n "${arg_install_prefix}" ]; then
        cmake_install_prefix="${arg_install_prefix}"
    fi

    if [ -f "${cmake_install_prefix}/lib/cmake/Origin/OriginConfig.cmake" ]; then
        rm_dir "${cmake_install_prefix}"
    fi

    if cmake --install "${cmake_binary_dir}" --prefix "${cmake_install_prefix}"; then
        print_log "[${cmake_preset}] installed to [${cmake_install_prefix}]" info
    else
        print_log "[${cmake_preset}] install to [${cmake_install_prefix}] failed." error
        exit 1
    fi
}

function cmake_pkg() {
    init_cmake_env

    if [ ! -f "${cmake_binary_dir}/CPackConfig.cmake" ]; then
        print_log "CPack config not found: ${cmake_binary_dir}/CPackConfig.cmake (run --configure first)" error
        exit 1
    fi

    if [ -n "${arg_pkg_directory}" ]; then
        cpack_package_directory="${arg_pkg_directory}"
    fi

    create_dir "${cpack_package_directory}"

    if cpack --config "${cmake_binary_dir}/CPackConfig.cmake" -B "${cpack_package_directory}"; then
        rm_dir "${cpack_package_directory}/_CPack_Packages"
        print_log "[${cmake_preset}] packaged to ${cpack_package_directory}" info
    else
        print_log "[${cmake_preset}] packaging to [${cpack_package_directory}] failed." error
        exit 1
    fi
}

function run_gtest() {
    init_cmake_env
    cmake_test_runtime="${cmake_binary_dir}/bin/${gtest_target}"
    if [ ! -e "${cmake_test_runtime}" ]; then
        print_log "test executable not found: ${cmake_test_runtime}" error
        exit 1
    fi

    case "${arg_gtest_case}" in
    list)
        "${cmake_test_runtime}" --gtest_list_tests
        ;;
    all)
        if "${cmake_test_runtime}" --gtest_shuffle; then
            print_log "[${cmake_preset}] [${gtest_target}] run all test case success." info
        else
            print_log "[${cmake_preset}] [${gtest_target}] run all test case failed." error
            exit 1
        fi
        ;;
    *)
        if "${cmake_test_runtime}" --gtest_filter="${arg_gtest_case}" --gtest_fail_if_no_test_selected; then
            print_log "[${cmake_preset}] [${gtest_target}] run test case [${arg_gtest_case}] success." info
        else
            print_log "[${cmake_preset}] [${gtest_target}] run test case [${arg_gtest_case}] failed." error
            exit 1
        fi
        ;;
    esac
}

function run_ctest() {
    init_cmake_env

    # 与 CMakePresets.json 的 testPresets 对齐：同时输出文本日志和 JUnit 报告
    local output_dir="${TESTING_ROOT_DIR}/${cmake_preset}_ctest"
    local ctest_output_args=("--output-log" "${output_dir}/Test_ALL.log")
    if ctest --help 2>/dev/null | grep -q -- '--output-junit'; then
        ctest_output_args+=("--output-junit" "${output_dir}/Test_ALL.xml")
    fi

    case "${arg_ctest_case}" in
    list)
        ctest --test-dir "${cmake_binary_dir}" -N
        ;;
    rerun)
        create_dir "${output_dir}"
        if ctest --rerun-failed --output-on-failure --test-dir "${cmake_binary_dir}" "${ctest_output_args[@]}"; then
            print_log "[${cmake_preset}] ctest --rerun-failed success." info
        else
            print_log "[${cmake_preset}] ctest --rerun-failed failed." error
            exit 1
        fi
        ;;
    all)
        create_dir "${output_dir}"
        if ctest --output-on-failure --test-dir "${cmake_binary_dir}" "${ctest_output_args[@]}"; then
            print_log "[${cmake_preset}] ctest all success." info
        else
            print_log "[${cmake_preset}] ctest all failed." error
            exit 1
        fi
        ;;
    *)
        create_dir "${output_dir}"
        if ctest --output-on-failure --test-dir "${cmake_binary_dir}" -R "${arg_ctest_case}" "${ctest_output_args[@]}"; then
            print_log "[${cmake_preset}] ctest run test case [${arg_ctest_case}] success." info
        else
            print_log "[${cmake_preset}] ctest run test case [${arg_ctest_case}] failed." info
            exit 1
        fi
        ;;
    esac
}

function main() {
    if ! ARGS=$(
        getopt -o c::s:t:: \
            --long clean::,preset:,configure,asan,no-test,build::,install::,gtest::,gtest-target::,ctest::,pkg::,help,list \
            -n "$0" -- "$@"
    ); then
        print_log "getopt failed." error
        exit 1
    fi

    eval set -- "$ARGS"

    while true; do
        case "$1" in
        --asan)
            arg_enable_asan=1
            shift
            ;;
        --no-test)
            arg_build_test=0
            shift
            ;;
        -c | --clean)
            arg_enable_clean=1
            if [ -n "${2}" ]; then
                arg_clean_type="${2}"
            fi
            shift 2
            ;;
        -s | --preset)
            arg_preset="${2}"
            shift 2
            ;;
        --configure)
            arg_enable_configure=1
            shift 1
            ;;
        --build)
            arg_enable_build=1
            if [ -n "${2}" ]; then
                arg_build_target="${2}"
            fi
            shift 2
            ;;
        --install)
            arg_enable_install=1
            if [ -n "${2}" ]; then
                arg_install_prefix="${2}"
            fi
            shift 2
            ;;
        --gtest-target)
            arg_enable_gtest=1
            if [ -n "${2}" ]; then
                gtest_target="${2}"
            fi
            shift 2
            ;;
        -t | --gtest)
            arg_enable_gtest=1
            if [ -n "${2}" ]; then
                arg_gtest_case="${2}"
            fi
            shift 2
            ;;
        --pkg)
            arg_enable_pkg=1
            # --pkg=<out-dir> 指定压缩包输出目录；不带值时用 out/pkg
            if [ -n "${2}" ]; then
                arg_pkg_directory="${2}"
            fi
            shift 2
            ;;
        --ctest)
            arg_enable_ctest=1
            if [ -n "${2}" ]; then
                arg_ctest_case="${2}"
            fi
            shift 2
            ;;
        --list)
            arg_enable_list_param=1
            shift 1
            ;;
        --help)
            print_help
            exit 0
            ;;
        --)
            shift 1
            break
            ;;
        *)
            print_log "Unknown option: ${1}" error
            exit 1
            ;;
        esac
    done

    # getopt 只把 --clean=list 这种 = 形式当作可选参数的值；
    # 写成 --clean list 时 list 会落在 -- 之后成为位置参数，
    # 若静默丢弃就会退化成默认的 all，误删全部构建目录。
    if [ $# -gt 0 ]; then
        print_log "Unexpected argument: $* (optional arguments require --option=value)" error
        exit 1
    fi

    readonly arg_enable_clean
    readonly arg_clean_type

    readonly arg_enable_configure
    readonly arg_preset

    readonly arg_enable_build
    readonly arg_build_target

    readonly arg_enable_install

    readonly arg_enable_gtest
    readonly arg_gtest_case

    readonly arg_enable_ctest
    readonly arg_enable_pkg
    readonly arg_pkg_directory
    readonly arg_ctest_case

    readonly arg_enable_asan

    init_cmake_preset

    if [ ${arg_enable_clean} -eq 1 ]; then
        clean_env
        exit 0
    fi


    if [ ${arg_enable_list_param} -eq 1 ]; then
        list_cmake_configure_param
    fi

    if [ ${arg_enable_configure} -eq 1 ]; then
        cmake_configure
    fi

    if [ ${arg_enable_build} -eq 1 ]; then
        cmake_build
    fi

    if [ ${arg_enable_install} -eq 1 ]; then
        cmake_install
    fi

    if [ ${arg_enable_pkg} -eq 1 ]; then
        cmake_pkg
    fi

    if [ ${arg_enable_gtest} -eq 1 ]; then
        run_gtest
    fi

    if [ ${arg_enable_ctest} -eq 1 ]; then
        run_ctest
    fi
}

main "$@"
