/**
 * @file test_file_writer_mt.cpp
 * @brief FileWriter 并发回归测试。
 * @details 覆盖 #2 锁修复后的两类竞态：多写线程与 size()/flush() 并发、写与 close()/reopen()
 * 交错。写入内容为固定格式 "<线程号>_<内容序号>"（如 01_0001），校验时逐行解析出线程序号与
 * 内容序号，验证范围、重复与完整性；参考 test_logging_mpmc.cpp 的并发校验思路，用例名沿用
 * test_filesystem 的 PascalCase 风格。
 */
#include "gtest/gtest.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <format>
#include <latch>
#include <set>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "origin/common/common_error_code.h"
#include "origin/common/types/error_code_types.h"

#include "origin/filesystem/file_writer.h"
#include "origin/filesystem/filesystem.h"
#include "origin/process/process.h"
#include "origin/utils/utils_error_code.h"

namespace utils_test::file_writer_mt_test {
using namespace origin::filesystem;
using namespace origin::process;

namespace {
constexpr uint32_t kWriterCount = 4;
constexpr uint32_t kLinesPerWriter = 64;
constexpr uint32_t kObserverCount = 2;
constexpr uint32_t kLifecycleRounds = 8;

// 固定格式 "ww_ssss"：两位线程号 + '_' + 四位零填充内容序号（如 01_0001）。
std::string make_line(uint32_t writer, uint32_t seq)
{
    return std::format("{:02}_{:04}", writer, seq);
}

// 严格解析固定格式；长度、分隔符或数字字符不符即返回 false，半行/交错串会被拒绝。
bool parse_line(std::string_view line, uint32_t& writer, uint32_t& seq)
{
    if (line.size() != 7 || line[2] != '_') {
        return false;
    }
    uint32_t parsed_writer = 0;
    uint32_t parsed_seq = 0;
    for (std::string_view::size_type i = 0; i < line.size(); ++i) {
        if (i == 2) {
            continue;
        }
        const char ch = line[i];
        if (ch < '0' || ch > '9') {
            return false;
        }
        const uint32_t digit = static_cast<uint32_t>(ch - '0');
        if (i < 2) {
            parsed_writer = parsed_writer * 10 + digit;
        } else {
            parsed_seq = parsed_seq * 10 + digit;
        }
    }
    writer = parsed_writer;
    seq = parsed_seq;
    return true;
}

// close 与写入竞争时，"文件未打开"是合法结果；IO_ERROR 是允许上报的写缓冲失败。
bool is_expected_errc(ErrorCode errc)
{
    return errc == ERR_COMM_SUCCESS || errc == ERR_UTILS_FILE_NOT_OPEN ||
           errc == ERR_UTILS_IO_ERROR;
}
}  // namespace

class TestFileWriterMt : public ::testing::Test {
protected:
    void SetUp() override
    {
        std::string proc_dir = get_executable_directory();
        directory_ =
            join_paths({proc_dir, "test_file_writer_mt_" + std::to_string(get_curr_proc_id())});
        test_file_ = join_paths({directory_, "concurrent.log"});
    }

    void TearDown() override
    {
        // 兜底：用例中途 ASSERT 失败也不让可 join 的 std::thread 析构 terminate。
        join_all();
        // 与现有 FileWriter 用例一致：删除失败不判用例失败（本机存在环境侧 ACCESS_DENIED）。
        (void)delete_directory(directory_);
    }

    void join_all()
    {
        for (auto& thread : threads_) {
            if (thread.joinable()) {
                thread.join();
            }
        }
    }

    // 读回文件并按 '\n' 切行；末尾没有换行符视为半行。
    void read_back()
    {
        content_ = read_text_file(test_file_);
        lines_.clear();
        std::string::size_type begin = 0;
        while (begin < content_.size()) {
            const auto end = content_.find('\n', begin);
            EXPECT_NE(end, std::string::npos) << "trailing partial line";
            if (end == std::string::npos) {
                break;
            }
            lines_.emplace_back(content_.substr(begin, end - begin));
            begin = end + 1;
        }
    }

protected:
    std::string directory_;
    std::string test_file_;
    std::vector<std::thread> threads_;
    std::string content_;
    std::vector<std::string> lines_;
};

// 场景：多个写线程同时向同一个 FileWriter 追加固定格式行，另有观察线程并发调用 size() 与
// flush()；写线程交替使用 write() 与 write_line()，覆盖两类写入入口。线程通过 std::latch
// 同时起跑，在低核环境也能形成锁竞争。
//
// 预期：锁把每次写入、flush 与 size 串行化，落盘内容仍是一行行完整记录——逐行解析出
// (writer, seq)，writer 必须落在 [1, 4]、seq 必须落在 [1, 64]，且每个 (writer, seq) 恰好
// 出现一次；半行/交错串会被 parse_line 拒绝，丢失或重复由集合大小兜住；flush/close 后
// size() 与文件字节数一致。断言放在所有线程 join 之后，避免把并发瞬间的中间状态误判为失败。
TEST_F(TestFileWriterMt, ConcurrentWriteAndFlushKeepsLinesIntact)
{
    FileWriter writer(test_file_);
    ASSERT_EQ(writer.size(), 0U);

    // 所有线程先到齐再同时开始，避免低核环境下先创建的线程提前跑完、形成串行执行。
    std::latch start_gate{static_cast<std::ptrdiff_t>(kWriterCount + kObserverCount + 1)};

    std::atomic<uint32_t> unexpected{0};
    for (uint32_t w = 0; w < kWriterCount; ++w) {
        threads_.emplace_back([&, w] {
            start_gate.arrive_and_wait();
            for (uint32_t i = 0; i < kLinesPerWriter; ++i) {
                const std::string line = make_line(w + 1, i + 1);
                const ErrorCode errc =
                    (i % 2U == 0U) ? writer.write_line(line) : writer.write(line + "\n");
                if (errc != ERR_COMM_SUCCESS) {
                    unexpected.fetch_add(1, std::memory_order_relaxed);
                }
            }
        });
    }
    for (uint32_t r = 0; r < kObserverCount; ++r) {
        threads_.emplace_back([&] {
            start_gate.arrive_and_wait();
            for (uint32_t i = 0; i < kLinesPerWriter; ++i) {
                (void)writer.size();
                if (writer.flush() != ERR_COMM_SUCCESS) {
                    unexpected.fetch_add(1, std::memory_order_relaxed);
                }
            }
        });
    }
    start_gate.count_down();

    join_all();
    EXPECT_EQ(unexpected.load(), 0U);
    ASSERT_EQ(writer.flush(), ERR_COMM_SUCCESS);
    ASSERT_EQ(writer.close(), ERR_COMM_SUCCESS);

    read_back();
    std::set<std::pair<uint32_t, uint32_t>> seen;
    for (const auto& line : lines_) {
        uint32_t writer_id = 0;
        uint32_t seq = 0;
        if (!parse_line(line, writer_id, seq)) {
            ADD_FAILURE() << "malformed line: " << line;
            continue;
        }
        EXPECT_TRUE(writer_id >= 1U && writer_id <= kWriterCount)
            << "writer out of range: " << line;
        EXPECT_TRUE(seq >= 1U && seq <= kLinesPerWriter) << "seq out of range: " << line;
        EXPECT_TRUE(seen.emplace(writer_id, seq).second) << "duplicated line: " << line;
    }
    EXPECT_EQ(seen.size(), kWriterCount * kLinesPerWriter);
    EXPECT_EQ(writer.size(), content_.size());
}

// 场景：写线程、close()/reopen(false) 线程、size()/flush() 观察线程三者交错运行，模拟
// “一边写一边重开文件”的生命周期竞争。reopen 用 append 模式，避免截断让内容校验失去
// 意义；reopen 内部持锁 sleep 10ms，轮数控制在 8 次以限制用例时长。三个工作线程与主
// 线程通过 std::latch 同时起跑，起跑对齐后锁竞争更稳定。
//
// 预期：close 与写竞争时 ERR_UTILS_FILE_NOT_OPEN 是合法结果，不算错误；只要求返回码落在
// 允许集合、线程都能结束（无死锁）、结束后 reopen 仍可继续写入。写线程使用唯一 seq
// （1..256），校验时逐行解析：writer 必须为 1、seq 必须在范围内且不重复；合法失败导致部分
// seq 缺失是允许的，因此不校验总数（完整性计数由上一个用例负责）。交错期的
// ORIGIN_DEBUG_ERR 会正常输出，不做抑制。
TEST_F(TestFileWriterMt, CloseReopenInterleavedWithWriteNoDeadlock)
{
    // 三个工作线程 + 主线程；close/reopen 持锁 sleep 10ms，起跑对齐后交错更稳定。
    std::latch start_gate{4};

    FileWriter writer(test_file_);
    std::atomic<uint32_t> invalid{0};

    threads_.emplace_back([&] {
        start_gate.arrive_and_wait();
        for (uint32_t i = 0; i < kWriterCount * kLinesPerWriter; ++i) {
            const ErrorCode errc = writer.write_line(make_line(1, i + 1));
            if (!is_expected_errc(errc)) {
                invalid.fetch_add(1, std::memory_order_relaxed);
            }
        }
    });
    threads_.emplace_back([&] {
        start_gate.arrive_and_wait();
        for (uint32_t i = 0; i < kLifecycleRounds; ++i) {
            // append 模式：不截断，写入是否落地由返回码决定，内容完整性另行校验。
            if (!is_expected_errc(writer.close()) || !is_expected_errc(writer.reopen(false))) {
                invalid.fetch_add(1, std::memory_order_relaxed);
            }
        }
    });
    threads_.emplace_back([&] {
        start_gate.arrive_and_wait();
        for (uint32_t i = 0; i < kLinesPerWriter * kObserverCount; ++i) {
            (void)writer.size();
            if (!is_expected_errc(writer.flush())) {
                invalid.fetch_add(1, std::memory_order_relaxed);
            }
        }
    });
    start_gate.count_down();

    join_all();
    EXPECT_EQ(invalid.load(), 0U);
    ASSERT_EQ(writer.reopen(false), ERR_COMM_SUCCESS);
    ASSERT_EQ(writer.write_line("final"), ERR_COMM_SUCCESS);
    ASSERT_EQ(writer.flush(), ERR_COMM_SUCCESS);
    ASSERT_EQ(writer.close(), ERR_COMM_SUCCESS);

    read_back();
    std::set<std::pair<uint32_t, uint32_t>> seen;
    uint32_t final_count = 0;
    for (const auto& line : lines_) {
        if (line == "final") {
            ++final_count;
            continue;
        }
        uint32_t writer_id = 0;
        uint32_t seq = 0;
        if (!parse_line(line, writer_id, seq)) {
            ADD_FAILURE() << "malformed line: " << line;
            continue;
        }
        EXPECT_EQ(writer_id, 1U) << "unexpected writer: " << line;
        EXPECT_TRUE(seq >= 1U && seq <= kWriterCount * kLinesPerWriter)
            << "seq out of range: " << line;
        EXPECT_TRUE(seen.emplace(writer_id, seq).second) << "duplicated line: " << line;
    }
    EXPECT_EQ(final_count, 1U);
}

}  // namespace utils_test::file_writer_mt_test
