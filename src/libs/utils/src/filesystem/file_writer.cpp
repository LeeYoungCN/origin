/**
 * @file file_writer.cpp
 * @brief file_writer 实现。
 */
#include "origin/filesystem/file_writer.h"

#include <memory>
#include <string>
#include <string_view>

#include "origin/common/types/error_code_types.h"
#include "origin/common/types/filesystem_types.h"

#include "filesystem/detail/file_writer_impl.hpp"

namespace origin::filesystem {
using detail::FileWriterImpl;

FileWriter::~FileWriter()
{
    if (_pimpl == nullptr) {
        return;
    }
    (void)close();
}

FileWriter::FileWriter(std::string_view file, bool overwrite)
    : _pimpl(std::make_unique<FileWriterImpl>(file, overwrite))
{
}

ErrorCode FileWriter::reopen(bool overwrite)
{
    return _pimpl->reopen(overwrite);
}

ErrorCode FileWriter::close()
{
    return _pimpl->close();
}

ErrorCode FileWriter::write(std::string_view str)
{
    return _pimpl->write(str);
}

ErrorCode FileWriter::write_line(std::string_view str)
{
    return _pimpl->write_line(str);
}

ErrorCode FileWriter::flush()
{
    return _pimpl->flush();
}

FileSize FileWriter::size() const
{
    return _pimpl->size();
}

std::string FileWriter::filename_stem() const
{
    return _pimpl->filename_stem();
}

std::string FileWriter::filename() const
{
    return _pimpl->filename();
}

std::string FileWriter::directory() const
{
    return _pimpl->directory();
}

std::string FileWriter::full_path() const
{
    return _pimpl->full_path();
}

std::string FileWriter::extension() const
{
    return _pimpl->extension();
}

}  // namespace origin::filesystem
