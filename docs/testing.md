# 测试与验证

本文说明 Origin 实际构建哪些测试目标、`ctest` 到底跑什么、以及新增用例该放哪里。
“文档说要测”不等于“CI 会跑”；以 CMake 注册结果为准。

## 1. 测试目标矩阵

| 目标 | 来源 | 是否注册到 ctest | 说明 |
|---|---|---|---|
| `test_origin` | `src/tests/` | **否** | 聚合入口：`main.cpp` + 所有组件的测试对象库 |
| `test_Common` | `src/libs/common/tests/` | 是 | 版本、C ABI 版本、构建信息 |
| `test_Container` | `src/libs/container/tests/` | 是 | 阻塞队列、并发队列、生命周期 |
| `test_Utils` | `src/libs/utils/tests/` | 是 | 时间、文件系统、FileWriter、线程、错误码接口 |
| `test_Logging` | `src/libs/logging/tests/` | 是 | logger、sink、formatter、C API、MPMC |
| `test_<lib>_obj` | `origin_add_component_tests` | 否 | 每个组件的 OBJECT 库，供聚合目标复用 |

`test_origin` 链接了全局属性 `ORIGIN_TEST_OBJ_LIST`，因此**包含全部组件用例**；但
`src/tests/CMakeLists.txt` 只 `add_executable`，没有 `add_test`。ctest 现在注册
`test_Common` / `test_Container` / `test_Utils` / `test_Logging` 四个组件进程；全量本地验证优先直接跑聚合进程，
ctest 用于定位单个组件：

```bash
out/build/win_msvc_x64_debug/bin/test_origin.exe --gtest_brief=1
ctest --preset=win_msvc_x64_debug_ctest -R test_Utils --output-on-failure
```

（Linux/macOS 去掉 `.exe`；路径以实际 preset 的构建目录为准。）

## 2. 常用命令

```bash
# 配置 + 构建 + 聚合测试（推荐）
cmake --preset=win_msvc_x64_debug
cmake --build --preset=win_msvc_x64_debug_build --parallel
out/build/win_msvc_x64_debug/bin/test_origin.exe --gtest_brief=1

# 只跑组件 ctest（用于定位）

# 只跑一个组件 / 一个用例
ctest --preset=win_msvc_x64_debug_ctest -R test_Utils --output-on-failure
ctest --preset=win_msvc_x64_debug_ctest --rerun-failed --output-on-failure

# 统一入口（会自动处理 MSVC 环境）
./script/cmake_tools.sh -s win_mingw_debug --configure --build --ctest
./script/cmake_tools.sh -s win_msvc_x64_debug --gtest-target=test_Utils --gtest='FileWriter.*'
```

日志和 JUnit 报告在 `out/Testing/<preset>_ctest/`：

```text
out/Testing/win_msvc_x64_debug_ctest/Test_ALL.log
out/Testing/win_msvc_x64_debug_ctest/Test_ALL.xml
```

注意：`*_build` preset 会顺带 install；如果只想编译不安装，用 `cmake --build out/build/<preset> --target <target>`。

## 3. 新增用例

### 3.1 放在哪个组件

| 改动 | 测试位置 |
|---|---|
| `src/libs/container` | `src/libs/container/tests/` |
| `src/libs/utils` | `src/libs/utils/tests/<area>/`，测试辅助在 `tests/detail/` |
| `src/libs/logging` | `src/libs/logging/tests/<area>/`，公共 mock 在 `tests/detail/mock_sinks/` |
| `src/libs/common` | `src/libs/common/tests/` |
| 聚合入口 | `src/tests/main.cpp`；新增用例优先放组件 |

Common 现在有独立 `test_Common`；涉及 Common 的用例优先放在 `src/libs/common/tests/`，不要再只塞进 `test_Utils` / `test_Container` 的调用侧。

### 3.2 注册方式

1. 在对应组件 `tests/` 或 `tests/<area>/` 新建 `.cpp`，写 `TEST` / `TEST_F`；
2. 把文件加入该组件 `tests/CMakeLists.txt` 的 `SRC_LIST`（显式清单，不用 glob）；
3. `origin_add_component_tests` 会生成 `test_<lib>` 和 `test_<lib>_obj`，并 `add_test(... --gtest_shuffle)`；
4. 聚合目标会自动带上所有 `test_<lib>_obj`，不需要再改 `src/tests/CMakeLists.txt`。

测试文件命名为 `<被测对象或测试套>_test.cpp`，放在 `tests/<area>/` 功能目录下；同一主题区分单线程与并发用例时用 `_st_test.cpp` / `_mt_test.cpp` 后缀（如 `file_writer_st_test.cpp` / `file_writer_mt_test.cpp`）；测试夹具和工具放 `tests/detail/`，命名 `<area>_test_base.h` / `<area>_test_util.h`；目录和文件不再使用 `test_` 前缀。涉及平台差异时用仓库已有的 `COMPILER_*` / `OS_*` 宏，不要用 `#ifdef _MSVC`（该宏不存在，条件恒假）。

测试套名、夹具类名、用例名、参数化实例前缀、测试文件/目录和测试命名空间的命名规则见 [`coding-style.md`](coding-style.md#测试命名)：套名和用例名统一 `PascalCase` 且不含下划线，套名为 `<被测对象>Test`。

### 3.3 覆盖要求

按 `AGENTS.md` 的完成标准，以下改动必须补失败路径或并发用例：

- 文件 I/O：不存在、权限拒绝、目录当文件、长路径、非法 UTF-8；
- 日志：sink 打开/写入失败、异步队列满、`shutdown()` 后调用、生命周期；
- 并发：多生产者/多消费者、`clear` 唤醒、非平凡元素析构；
- 错误码：`ErrorCode` 版与值返回版语义一致，未命中文案回退；
- C ABI：非法枚举、空句柄、异常不穿出。

现有日志测试的 mock sink 在 `src/libs/logging/tests/detail/mock_sinks/`，可以直接复用。

### 3.4 全局状态与测试隔离

每个测试可执行文件的 `main()` 负责设定本进程的调试级别基线；当前各 `main()` 多为 `ORG_DBG_LVL_INFO`，但这不是强制值，可以按测试需要调整。用例可以临时修改级别（例如验证 `ORIGIN_DEBUG_ERR` 的上报路径），但必须在 `TearDown()` 或 RAII guard 中恢复到进入用例前的值，不能硬编码成另一个级别，也不能让状态泄漏到后续用例。

```cpp
OriginDbgLvl _level = origin_get_debug_logger_level();

void TearDown() override
{
    origin_set_debug_logger_level(_level);
}
```

同样的原则适用于其他进程级全局状态（默认 logger、注册表、环境变量）：谁修改，谁恢复。

## 4. 已知覆盖缺口

完整缺口以 [findings.json](audit/findings.json) 和审计报告为准，这里不维护第二份清单。与测试最相关的基线项是 CONTAINER-011、CROSS-002（原 `LOGGING-012` 的 I/O 失败注入缺口已转入 GitHub issue #21 跟踪）：
C 侧 rotating/daily/stderr 创建、失败注入和并发唤醒仍有缺口（`root_logger_raw` 已删除，对应风险随之消失）。
改到相关代码时先看对应 finding，不要因为“没有测试失败”就认为路径安全。

## 5. CI 现状

- `cmake-multi-cmake-presets.yml`：6 个构建配置（win_clang_cl_release/debug、win_mingw_release、linux_clang_release、linux_gnu_release、darwin_clang_release），阻塞合并；测试步骤统一运行 `ctest --preset=<preset>_ctest`（四个组件测试），同时校验 tag 与版本一致。MinGW 的测试进程依赖 System32 之外的 GCC 运行时 DLL，测试步骤会先解析编译器目录并加入 `PATH`；缺少该目录时进程起不来，表现为 `127` / `0xC0000135`，不是用例失败。
- `clang-tidy.yml`：Windows/Linux/macOS 三平台静态检查，明确不设 required，**不阻塞合并**。
- `asan-validation.yml`：ASan 验证流水线。Debug + AddressSanitizer 覆盖 Linux gcc/clang、macOS clang、Windows MSVC x64，只运行聚合 `test_origin`（包含全部组件用例，不再跑 ctest）。本流水线不安装、不发布、不上传 artifact，也不做 Release 构建（Release 由 `cmake-multi-cmake-presets.yml` 覆盖）。MinGW GCC 在 Windows 上没有可用 ASan 运行时，不在 ASan 矩阵内。
- `AsyncLoggerTest` 默认用单消费者池（`init_logger` 的 `thread_cnt` 默认 1）：单 worker 严格 FIFO，`flush()` 在顺序上确定，`LogFlush` / `LogFlushOn` 依赖这一点；多 worker 下 `flush()` 只投递任务、不保证此前日志已落盘（与 spdlog 异步 logger 语义一致），`LogReachesSinkWithMultiWorker` 只覆盖多消费者下“不丢日志”。
- MSVC ASan 与 googletest：MSVC STL 会给 `std::string` / `vector` / `optional` 的 ASan 注解打 `detect_mismatch` 标记，预编译的 `gtest.lib` 是 0、带 `/fsanitize=address` 的测试对象是 1，混链直接 `LNK1319`。因此 `ORIGIN_ENABLE_ASAN=ON` 且编译器为 MSVC 时，`src/CMakeLists.txt` 跳过预编译包，改由 `cmake/fetch_gtest.cmake` 源码构建并为 `gtest` 补同样的 ASan 选项；Linux/macOS 没有这套机制，仍用预编译包。

CI 的构建配置不等于本地默认矩阵；本地改动至少验证 MSVC x64 Debug 与 MinGW Debug 各一次。

## 6. 验证记录模板

```text
基线：<commit>，工作区 <clean/dirty>
矩阵：win_msvc_x64_debug / win_mingw_debug
配置：通过/失败（首个错误）
构建：通过/失败（首个错误）
ctest：通过数/失败用例；是否跑了 test_origin（是/否）
定向用例：<命令与结果>
收尾：check_layers / check_tidy
未覆盖：<平台、并发、失败注入>
```

只有 `test_origin` 或组件 ctest 实际跑过且通过，才能写“测试通过”；只跑了其中一个要注明另一个未覆盖。
