#!/usr/bin/env bash
#
# 用 .clang-tidy 检查源码，默认只查相对 HEAD 的改动文件，--all 检查 src 下全部编译单元。
# 编译数据库默认用 out/build/compile_commands.json；指定 preset 时用
# out/build/<preset>/compile_commands.json。
#
# 用法：
#   ./script/check_tidy.sh                          # 只查改动文件
#   ./script/check_tidy.sh --all                    # 全量检查
#   ./script/check_tidy.sh -s win_msvc_x64_debug    # 指定 preset
#   ./script/check_tidy.sh --all -s linux_clang_debug

SCRIPT_DIR="$(
    cd "$(dirname "$0")" || exit 1
    pwd
)"
ROOT_DIR="$(
    cd "${SCRIPT_DIR}/.." || exit 1
    pwd
)"

ALL=0
PRESET=""
while [ $# -gt 0 ]; do
    case "$1" in
    --all)
        ALL=1
        shift
        ;;
    -s | --preset)
        if [ -z "${2:-}" ]; then
            echo "Missing value for $1" >&2
            exit 1
        fi
        PRESET="$2"
        shift 2
        ;;
    *)
        echo "Unknown argument: $1" >&2
        exit 1
        ;;
    esac
done

if [ -n "${PRESET}" ]; then
    DB_DIR="${ROOT_DIR}/out/build/${PRESET}"
else
    DB_DIR="${ROOT_DIR}/out/build"
fi

cd "${ROOT_DIR}" || exit 1

FILES=()
if [ "${ALL}" -eq 1 ]; then
    while IFS= read -r file; do
        FILES+=("${file}")
    done < <(find src -type f \( -name '*.c' -o -name '*.cc' -o -name '*.cpp' -o -name '*.cxx' \))
else
    while IFS= read -r file; do
        FILES+=("${file}")
    done < <(
        {
            git diff --cached --name-only --diff-filter=ACMR
            git diff --name-only --diff-filter=ACMR
            git ls-files --others --exclude-standard
        } | sort -u | grep -E '^src/.*\.(c|cc|cpp|cxx)$'
    )
fi

if [ "${#FILES[@]}" -eq 0 ]; then
    if [ "${ALL}" -eq 1 ]; then
        echo "No source files found under src."
    else
        echo "No changed files; use --all for a full check."
    fi
    exit 0
fi

exec clang-tidy -p "${DB_DIR}" --quiet --warnings-as-errors='*' "${FILES[@]}"
