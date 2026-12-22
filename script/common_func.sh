#!/usr/bin/env bash

function print_log() {
    local log_str="${1}"
    local log_level="${2}"

    # 仅在输出到终端时启用颜色，重定向/管道时保留纯文本，避免 ANSI 转义序列写入日志。
    local RED=''
    local GREEN=''
    local NC=''
    if [[ -t 1 && "${TERM:-dumb}" != "dumb" && -z "${NO_COLOR:-}" ]]; then
        RED=$'\033[0;31m'
        GREEN=$'\033[32m'
        NC=$'\033[0m'
    fi

    case ${log_level} in
    error)
        printf "%s %s%s%s\n" "[$(date "+%Y-%m-%d %H:%M:%S.%3N")]" "${RED}" "${log_str}" "${NC}"
        ;;
    info)
        printf "%s %s%s%s\n" "[$(date "+%Y-%m-%d %H:%M:%S.%3N")]" "${GREEN}" "${log_str}" "${NC}"
        ;;
    debug | *)
        printf "%s %s\n" "[$(date "+%Y-%m-%d %H:%M:%S.%3N")]" "${log_str}"
        ;;
    esac
}

function replace_text() {
    local old_str="$1"
    local new_str="$2"
    local file_path="$3"
    if [ "$(uname -s)" == "Darwin" ]; then
        if ! sed -i '' "s|${old_str}|${new_str}|g" "${file_path}"; then
            print_log "Replace failed. ${old_str} -> ${new_str}  ${file_path}." error
            return 1
        fi
    else
        if ! sed -i "s|${old_str}|${new_str}|g" "${file_path}"; then
            print_log "Replace failed. ${old_str} -> ${new_str}  ${file_path}." error
            return 1
        fi
    fi
    return 0
}

function create_dir() {
    local dir="${1}"
    if [ -d "${dir}" ]; then
        print_log "Create [${dir}] success, already exist." info
        return 0
    fi

    if ! mkdir -p "${dir}"; then
        print_log "Create [${dir}] failed." error
        return 1
    else
        print_log "Create [${dir}] success." info
        return 0
    fi
}

function rm_dir() {
    local dir="${1}"
    if [ ! -d "${dir}" ]; then
        print_log "Remove [${dir}] success, not exist." info
        return 0
    fi

    if ! rm -rf "${dir}"; then
        print_log "Remove [${dir}] failed." error
        return 1
    else
        print_log "Remove [${dir}] success." info
        return 0
    fi
}

function wright_kv_to_file() {
    local key="$1"
    local val="${2}"
    local file="${3}"

    echo "${key}=\"${val}\"" >>"${file}"
}
