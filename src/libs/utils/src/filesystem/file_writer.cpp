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
    if (p_impl_ == nullptr) {
        return;
    }
    (void)close();
}

FileWriter::FileWriter(std::string_view file, bool overwrite)
    : p_impl_(std::make_unique<FileWriterImpl>(file, overwrite))
{
}

ErrorCode FileWriter::reopen(bool overwrite)
{
    return p_impl_->reopen(overwrite);
}

ErrorCode FileWriter::close()
{
    return p_impl_->close();
}

ErrorCode FileWriter::write(std::string_view str)
{
    return p_impl_->write(str);
}

ErrorCode FileWriter::write_line(std::string_view str)
{
    return p_impl_->write_line(str);
}

ErrorCode FileWriter::flush()
{
    return p_impl_->flush();
}

FileSize FileWriter::size() const
{
    return p_impl_->size();
}

std::string FileWriter::filename_stem() const
{
    return p_impl_->filename_stem();
}

std::string FileWriter::filename() const
{
    return p_impl_->filename();
}

std::string FileWriter::directory() const
{
    return p_impl_->directory();
}

std::string FileWriter::full_path() const
{
    return p_impl_->full_path();
}

std::string FileWriter::extension() const
{
    return p_impl_->extension();
}

}  // namespace origin::filesystem
