/**
 * @file entry_type_test.cpp
 * @brief get_entry_type 测试。
 */

#include "origin/common/error/error_codes.h"
#include "origin/common/macros/compiler.h"

#if !OS_WINDOWS
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#include <cstring>
#endif
#include "gtest/gtest.h"

#include <filesystem>
#include <string>
#include <system_error>

#include "origin/common/types/filesystem_types.h"

#include "origin/filesystem/filesystem.h"

#include "detail/filesystem_test_base.h"

namespace utils_test::filesystem_test {

using namespace origin::filesystem;

class FilesystemEntryTypeTest : public FilesystemTestBase {};

TEST_F(FilesystemEntryTypeTest, GetEntryTypeProcessFile)
{
    EXPECT_FALSE(process_.empty());
    EXPECT_EQ(get_entry_type(process_), EntryType::File);
}

TEST_F(FilesystemEntryTypeTest, GetEntryTypeProcessDirectory)
{
    EXPECT_FALSE(process_parent_.empty());
    EXPECT_EQ(get_entry_type(process_parent_), EntryType::Directory);
}

TEST_F(FilesystemEntryTypeTest, GetEntryTypeWorkingDirectory)
{
    EXPECT_FALSE(cwd_.empty());
    EXPECT_EQ(get_entry_type(cwd_), EntryType::Directory);
}

TEST_F(FilesystemEntryTypeTest, GetEntryTypeDirectory)
{
    const std::string dir = join_paths({cwd_, "origin_entry_type_test_dir"});
    ASSERT_FALSE(dir.empty());
    (void)delete_directory(dir, true);
    ASSERT_EQ(create_directory(dir, true), ERR_COMM_SUCCESS);
    EXPECT_EQ(get_entry_type(dir), EntryType::Directory);
    EXPECT_EQ(delete_directory(dir, true), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemEntryTypeTest, GetEntryTypeUnicodePath)
{
    const std::string dir = join_paths({cwd_, "origin_entry_type_目录_测试"});
    ASSERT_FALSE(dir.empty());
    (void)delete_directory(dir, true);
    ASSERT_EQ(create_directory(dir, true), ERR_COMM_SUCCESS);
    const std::string file = join_paths({dir, "文件_测试.txt"});
    ASSERT_EQ(create_file(file), ERR_COMM_SUCCESS);

    EXPECT_EQ(get_entry_type(dir), EntryType::Directory);
    EXPECT_EQ(get_entry_type(file), EntryType::File);

    EXPECT_EQ(delete_directory(dir, true), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemEntryTypeTest, GetEntryTypeMissingPath)
{
    EXPECT_EQ(get_entry_type("origin_ec_test_missing_file"), EntryType::Nonexistent);
}

TEST_F(FilesystemEntryTypeTest, GetEntryTypeMissingPathUnderFileComponent)
{
    const std::string dir = join_paths({cwd_, "origin_ec_test_under_file"});
    (void)delete_directory(dir, true);
    ASSERT_EQ(create_directory(dir, true), ERR_COMM_SUCCESS);

    const std::string file = join_paths({dir, "file.txt"});
    ASSERT_EQ(create_file(file), ERR_COMM_SUCCESS);

    // 路径中间一段是普通文件，任何子项都不可能存在；应与 ENOENT 一样按不存在处理。
    EXPECT_EQ(get_entry_type(file + "/missing"), EntryType::Nonexistent);

    EXPECT_EQ(delete_directory(dir, true), ERR_COMM_SUCCESS);
}

TEST_F(FilesystemEntryTypeTest, GetEntryTypeSymlinkAndSpecialFiles)
{
    const std::string dir = join_paths({cwd_, "origin_ec_test_special_dir"});
    (void)delete_directory(dir, true);
    ASSERT_EQ(create_directory(dir, true), ERR_COMM_SUCCESS);

    const std::string target = join_paths({dir, "target.txt"});
    ASSERT_EQ(create_file(target), ERR_COMM_SUCCESS);

    const std::string link = join_paths({dir, "link"});
    std::error_code ec;
    std::filesystem::create_symlink(target, link, ec);
    if (!ec) {
        EXPECT_EQ(get_entry_type(link), EntryType::SymbolLink);
    }

#if !OS_WINDOWS
    const std::string fifo = join_paths({dir, "fifo"});
    if (mkfifo(fifo.c_str(), 0600) == 0) {
        EXPECT_EQ(get_entry_type(fifo), EntryType::Fifo);
    } else {
        // 某些文件系统（如 WSL 的 /mnt 挂载）不支持 FIFO；不影响后续 socket 检查。
        GTEST_LOG_(INFO) << "mkfifo not supported at " << fifo << ", skipping FIFO assertion";
    }

    const int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    ASSERT_GE(fd, 0);
    // UNIX socket 的 sun_path 只有约 108 字节，不能复用构建目录下的长路径；
    // 放到系统临时目录并带 pid，避免并行测试互相覆盖。
    const std::string socket_path =
        (std::filesystem::temp_directory_path() /
         ("origin_ec_sock_" + std::to_string(static_cast<long long>(getpid()))))
            .string();
    sockaddr_un address{};
    address.sun_family = AF_UNIX;
    ASSERT_LT(socket_path.size(), sizeof(address.sun_path));
    std::memcpy(address.sun_path, socket_path.c_str(), socket_path.size() + 1);
    ASSERT_EQ(bind(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)), 0);
    close(fd);

    EXPECT_EQ(get_entry_type(socket_path), EntryType::Socket);
    (void)unlink(socket_path.c_str());
#endif

    (void)delete_directory(dir, true);
}

TEST_F(FilesystemEntryTypeTest, GetEntryTypeErrorCode)
{
    EntryType type = EntryType::Socket;
    EXPECT_EQ(get_entry_type(process_, type), ERR_COMM_SUCCESS);
    EXPECT_EQ(type, EntryType::File);

    type = EntryType::Socket;
    EXPECT_EQ(get_entry_type(process_parent_, type), ERR_COMM_SUCCESS);
    EXPECT_EQ(type, EntryType::Directory);

    type = EntryType::Socket;
    EXPECT_EQ(get_entry_type("origin_ec_test_missing_file", type), ERR_COMM_SUCCESS);
    EXPECT_EQ(type, EntryType::Nonexistent);
}

TEST_F(FilesystemEntryTypeTest, GetEntryTypeInvalidUtf8)
{
    const std::string invalid(1, static_cast<char>(0xFF));
    EXPECT_EQ(get_entry_type(invalid), EntryType::Unknown);

    EntryType type = EntryType::Socket;
    EXPECT_EQ(get_entry_type(invalid, type), ERR_FILESYS_PATH_UTF8_INVALID);
    EXPECT_EQ(type, EntryType::Socket);
}

}  // namespace utils_test::filesystem_test
