/**
 * @file file_handle.cpp
 * @brief file_handle 实现。
 */
#include "filesystem/detail/native/file_handle.hpp"

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string_view>
#include <utility>

#include "origin/common/error/error_codes.h"
#include "origin/common/macros/compiler.h"
#include "origin/common/types/error_code_types.h"

#include "filesystem/detail/error_code_conversion.hpp"

#if OS_WINDOWS
#if COMPILER_MSVC
#include <corecrt_share.h>
#else  // !COMPILER_MSVC
#include <share.h>
#endif  // COMPILER_MSVC
#include <corecrt_wstdio.h>
// NOLINTNEXTLINE(modernize-deprecated-headers)
#include <stdio.h>
#else  // !OS_WINDOWS
// NOLINTNEXTLINE(modernize-deprecated-headers)
#include <stdio.h>
#include <sys/types.h>
#endif  // OS_WINDOWS

namespace origin::filesystem::detail {
namespace {
#if OS_WINDOWS
// _wfsopen 的 mode 参数为宽字符；模式串仅含 ASCII，逐字符扩展即可。
constexpr std::size_t kModeBufferSize = 16;

void widen_mode(const char* mode, wchar_t (&out)[kModeBufferSize]) noexcept
{
    std::size_t i = 0;
    while (mode[i] != '\0' && i + 1 < kModeBufferSize) {
        out[i] = static_cast<wchar_t>(static_cast<unsigned char>(mode[i]));
        ++i;
    }
    out[i] = L'\0';
}
#endif
}  // namespace

FileHandle::FileHandle(std::FILE* fp) noexcept : fp_(fp) {}

FileHandle::~FileHandle() noexcept
{
    if (fp_ != nullptr) {
        (void)std::fclose(fp_);
    }
}

FileHandle::FileHandle(FileHandle&& other) noexcept : fp_(std::exchange(other.fp_, nullptr)) {}

FileHandle& FileHandle::operator=(FileHandle&& other) noexcept
{
    if (this != &other) {
        reset();
        fp_ = std::exchange(other.fp_, nullptr);
    }
    return *this;
}

FileHandle FileHandle::open(const std::filesystem::path& path, const char* mode) noexcept
{
    reset_io_errno();
#if OS_WINDOWS
    wchar_t wide_mode[kModeBufferSize]{};
    widen_mode(mode, wide_mode);
    // _wfopen_s 默认独占打开，会阻止其他句柄读取；用 _wfsopen + _SH_DENYNO
    // 保持与原 ofstream 一致的共享语义。
    return FileHandle(_wfsopen(path.c_str(), wide_mode, _SH_DENYNO));
#else
    return FileHandle(std::fopen(path.c_str(), mode));
#endif
}

bool FileHandle::is_open() const noexcept
{
    return fp_ != nullptr;
}

std::FILE* FileHandle::get() const noexcept
{
    return fp_;
}

std::FILE* FileHandle::release() noexcept
{
    return std::exchange(fp_, nullptr);
}

void FileHandle::reset(std::FILE* fp) noexcept
{
    if (fp_ != nullptr) {
        (void)std::fclose(fp_);
    }
    fp_ = fp;
}

FileHandle::operator bool() const noexcept
{
    return fp_ != nullptr;
}

ErrorCode FileHandle::tell(std::uint64_t& out)
{
    if (fp_ == nullptr) {
        return ERR_FILESYS_FILE_NOT_OPEN;
    }

    reset_io_errno();
#if OS_WINDOWS
    const auto pos = _ftelli64(fp_);
#else
    const auto pos = ftello(fp_);
#endif
    const int tell_errno = errno;
    if (pos < 0) {
        return to_error_code_from_io_error(tell_errno);
    }
    out = static_cast<std::uint64_t>(pos);
    return ERR_COMM_SUCCESS;
}

ErrorCode FileHandle::seek(std::int64_t offset, SeekOrigin origin)
{
    if (fp_ == nullptr) {
        return ERR_FILESYS_FILE_NOT_OPEN;
    }

    int whence = SEEK_SET;
    switch (origin) {
        case SeekOrigin::Begin:
            whence = SEEK_SET;
            break;
        case SeekOrigin::Current:
            whence = SEEK_CUR;
            break;
        case SeekOrigin::End:
            whence = SEEK_END;
            break;
        default:
            return ERR_COMM_PARAM_INVALID;
    }

    reset_io_errno();
#if OS_WINDOWS
    const int seek_rc = _fseeki64(fp_, offset, whence);
#else
    const int seek_rc = fseeko(fp_, static_cast<off_t>(offset), whence);
#endif
    const int seek_errno = errno;
    if (seek_rc != 0) {
        return to_error_code_from_io_error(seek_errno);
    }
    return ERR_COMM_SUCCESS;
}

ErrorCode FileHandle::read(void* buffer, std::size_t size, std::size_t& out_count)
{
    out_count = 0;
    if (fp_ == nullptr) {
        return ERR_FILESYS_FILE_NOT_OPEN;
    }

    reset_io_errno();
    const std::size_t count = std::fread(buffer, 1, size, fp_);
    const int read_errno = errno;
    if (count < size && std::ferror(fp_) != 0) {
        return to_error_code_from_io_error(read_errno);
    }
    out_count = count;
    return ERR_COMM_SUCCESS;
}

ErrorCode FileHandle::write(std::string_view data)
{
    if (fp_ == nullptr) {
        return ERR_FILESYS_FILE_NOT_OPEN;
    }

    reset_io_errno();
    const std::size_t written = std::fwrite(data.data(), 1, data.size(), fp_);
    const int write_errno = errno;
    if (written != data.size()) {
        return to_error_code_from_io_error(write_errno);
    }
    return ERR_COMM_SUCCESS;
}

ErrorCode FileHandle::write_char(char ch)
{
    if (fp_ == nullptr) {
        return ERR_FILESYS_FILE_NOT_OPEN;
    }

    reset_io_errno();
    const int put_rc = std::fputc(static_cast<unsigned char>(ch), fp_);
    const int write_errno = errno;
    if (put_rc == EOF) {
        return to_error_code_from_io_error(write_errno);
    }
    return ERR_COMM_SUCCESS;
}

ErrorCode FileHandle::flush()
{
    if (fp_ == nullptr) {
        return ERR_FILESYS_FILE_NOT_OPEN;
    }

    reset_io_errno();
    const int flush_rc = std::fflush(fp_);
    const int flush_errno = errno;
    if (flush_rc != 0) {
        return to_error_code_from_io_error(flush_errno);
    }
    return ERR_COMM_SUCCESS;
}

ErrorCode FileHandle::close()
{
    if (fp_ == nullptr) {
        return ERR_COMM_SUCCESS;
    }

    reset_io_errno();
    const int close_rc = std::fclose(fp_);
    const int close_errno = errno;
    fp_ = nullptr;
    if (close_rc != 0) {
        return to_error_code_from_io_error(close_errno);
    }
    return ERR_COMM_SUCCESS;
}

FileHandle open_file(const std::filesystem::path& path, const char* mode) noexcept
{
    return FileHandle::open(path, mode);
}

}  // namespace origin::filesystem::detail
