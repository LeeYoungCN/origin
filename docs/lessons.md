# 经验记录

记录非显而易见、容易复发的问题。这里记录原因、处理方式和下次如何避免。

> 记录前先判断层级：仅 Origin 特有的经验写到本文件；跨项目通用的原则写到全局 `$DSH_HOME/AGENTS.md`，不要混在一起。

## 记录格式

```markdown
### YYYY-MM-DD 标题

- 现象：
- 根因：
- 修复/规避：
- 验证：
- 适用范围：
- 关联：提交、issue、相关文件或文档
```

## 条目

<!-- 新条目放在最上面；同类问题优先补充已有条目，不重复开新条目。 -->

### 2026-12-23 编译器默认标准已满足时 CMake 不输出 -std，clangd/clang-tidy 按 C++17 解析

- 现象：MinGW preset 生成的 `compile_commands.json` 中 C++ 命令没有 `-std`；`check_tidy.sh` 默认读取该数据库时大量报错（`std::string_view` 未声明、`vsnprintf` 不匹配等），clangd 同样解析失败；换用 MSVC 数据库正常。
- 根因：`target_compile_features(... cxx_std_20)` 只是最低要求，编译器默认标准已满足时 CMake 不追加 `-std`（g++ 16.2 默认即 C++20）；clangd / clang-tidy 不读取编译器默认值，命令行缺 `-std` 时按 clang 默认的 C++17 解析。`@includes_CXX.rsp` 响应文件不是问题，clang 工具链能正常展开。
- 修复/规避：在 `origin_apply_compile_options` 为所有 C++ target 设置 `CXX_STANDARD 20`、`CXX_STANDARD_REQUIRED ON`、`CXX_EXTENSIONS OFF`，使 CMake 始终输出 `-std=c++20`，编译数据库自描述；保留 `target_compile_features(... PUBLIC cxx_std_20)` 导出给下游。
- 验证：MinGW 与 MSVC 重新配置、构建、ctest 4/4 通过；MinGW 数据库 108 条命令全部带 `-std=c++20`；`clang-tidy -p out/build/win_mingw_debug` 与 `clangd --check` 解析 `strings.cpp` 均 0 错误。
- 适用范围：所有读 `compile_commands.json` 的工具（clangd、clang-tidy、IDE 插件）；触发条件是编译器默认标准 ≥ 项目要求的标准（GCC/Clang 默认标准升级后常见）。MSVC / clang-cl 原本就会输出 `-std:c++20`，不受影响；不要把 `-std` 只补在检查脚本里，编辑器仍会坏。
- 关联：`cmake/origin_component.cmake`、issue #23。

### 2026-12-19 fstream 失败时 errno 可能为 0，不能直接映射为成功

- 现象：`write_text_file` 在打开、写入或关闭失败后，用 `errno` 构造 `std::error_code` 再交给 `to_error_code`；若 `errno` 为 0，映射结果为 `ERR_COMM_SUCCESS`，失败被误报为成功。
- 根因：`std::ofstream` 通过流状态位报告失败，标准不保证失败时设置 `errno`；`to_error_code` 按约定把空错误码（value 0）视为成功。流失败与 `errno` 是两套错误来源。
- 修复/规避：用 `file.fail()` 判断流失败；打开、写入、关闭前清 `errno`，失败后立即捕获并映射，映射结果仍为成功时回退 `ERR_FILESYS_IO_ERROR`；文档明确无法取得 `errno` 时的返回码。
- 验证：`git diff --check` 通过；新增非法 UTF-8 与 Unicode 路径用例，并将不存在/非文件路径断言收紧为具体错误码；未构建、未测试。
- 适用范围：`std::fstream` / `std::ofstream` 的失败路径，Windows 与 POSIX 均适用；使用底层 `open/write/close` 并直接检查系统错误码的路径不适用。`errno` 只能作为诊断/映射输入，不能作为唯一失败依据。
- 关联：`src/libs/utils/src/filesystem/file.cpp`、`src/libs/utils/include/origin/filesystem/filesystem.h`、`src/libs/utils/tests/filesystem/file/file_write_test.cpp`。

### 2026-12-13 Windows UNC 路径不能只依赖 std::filesystem::is_absolute

- 现象：`\\server\share\dir` 在部分标准库实现下 `std::filesystem::path::is_absolute()` 返回 `false`，导致同一输入在 MSVC/MinGW 下结果不一致。
- 根因：libstdc++ 对 Windows UNC 的 `is_absolute()` 实现有已知缺陷（GCC Bug 99333），MSVC 与 MinGW 对 UNC、`\\?\`、`\\.\` 的解析也不完全一致；只调用标准库无法得到稳定契约。
- 修复/规避：`is_absolute_path` 在 Windows 下显式识别 `\\server\share`、`\\?\`、`\\.\` 前缀；`make_absolute_path` 继续把双分隔符开头的路径按系统语义原样返回，不交给 `lexically_normal`。
- 验证：`git diff --check`、`clang-format --dry-run --Werror` 通过；尚未构建/测试。
- 适用范围：Windows + MSVC/MinGW；POSIX 不涉及 UNC 特判。不要用 POSIX 的 `is_absolute()` 语义推断 Windows UNC。
- 关联：`src/libs/utils/src/filesystem/path.cpp`、`src/libs/utils/tests/filesystem/path/path_test.cpp`、`src/libs/utils/tests/filesystem/path/make_absolute_path_test.cpp`。

### 2026-12-04 MinGW 测试进程 127 / 0xC0000135 是运行时 DLL 不在 PATH

- 现象：MinGW 用 bash 直接跑 `origin_test` 退出 127；把 `mingw64\bin` 移出 PATH 后 exe / ctest 报 `Exit code 0xc0000135`。
- 根因：MinGW 没有 RPATH，进程启动就要从 PATH 加载 `libstdc++-6.dll` / `libgcc_s_seh-1.dll` / `libwinpthread-1.dll`；CMake 缓存编译器绝对路径，所以 configure/build 正常、只有测试失败。
- 修复/规避：CI 测试步骤先解析 `command -v g++` 的目录并前置 PATH 再跑 ctest（`2845d76`）；本地统一入口对 MinGW preset 设 `env_param_file` 指向 `script/load_mingw_env.sh`，脚本把写死的 MinGW 目录前置到 PATH。
- 验证/适用：`bash -n` 通过；仅 Windows + MinGW-w64，MSVC 和全静态链接（`-static`）不适用。`g++ -print-file-name=libstdc++-6.dll` 在本机 GCC 15.2.0 只返回裸文件名，不要用它推目录。

### 2026-12-02 MSVC 缺少 /EHsc 会让异常路径残留互斥锁

- 现象：MSVC Debug 下 `container_test` 的 `out_of_range` 用例期望 `std::out_of_range`，实际抛 `resource deadlock would occur`；MinGW 同一用例通过。编译日志有 `C4530: 使用了 C++ 异常处理程序，但未启用展开语义。请指定 /EHsc`。
- 根因：`/EHsc` 缺失时异常展开语义不完整，`std::lock_guard` 在异常路径的析构没有执行，`_queueMtx` 保持锁定；下一轮 `enqueue`/`size` 再次加锁，MSVC `std::mutex` 检测到同线程递归并报 resource deadlock。不是 Queue 逻辑或 debug logger 的问题。
- 修复/规避：在 `cmake/origin_component.cmake` 的 MSVC 分支给 C++ 目标补 `/EHsc`；测试不要只断言异常类型，异常后再执行一次需要同一把锁的操作（`exception_releases_lock`）。
- 验证：MSVC x64 Debug ctest 3/3，聚合 `origin_test` 426/426；MinGW 聚合 426/426。
- 适用范围：Windows + MSVC/clang-cl + C++ 异常与 RAII 锁；MinGW 不触发；不涉及 C 目标。
- 关联：`src/libs/container/tests/concurrent_blocking_queue_st_test.cpp`、`cmake/origin_component.cmake`（工作区改动）。

### 2026-12-02 MSVC 干净配置下 CMP0091 OLD 导致 gtest/项目 runtime 不一致

- 现象：清掉 `CMAKE_LINKER` 缓存后重新 configure/build，链接报 `LNK2038: mismatch detected for 'RuntimeLibrary': value 'MT_StaticRelease' doesn't match value 'MD_DynamicRelease'`（以及 `_ITERATOR_DEBUG_LEVEL` 2/0）；gtest 是 `/MDd`，项目对象是 `/MT`。
- 根因：`cmake_minimum_required(3.14)` 使 CMP0091 为 OLD，CMake 不注入 `CMAKE_MSVC_RUNTIME_LIBRARY`，cl 默认 `/MT`；预编译 googletest 使用 `/MDd`。依赖缓存里的临时 `-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDebugDLL` 只能绕过，不能复现。
- 修复/规避：顶层 `CMakeLists.txt` 在 `project()` 前设置 CMP0091 NEW；顶层 MSVC 且调用方未指定时默认 `CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>DLL`。嵌入到父项目时不覆盖父项目设置。
- 验证：待干净 MSVC configure/build 确认 `LNK2038` 消失；未跑。
- 适用范围：Windows + MSVC + 顶层构建 + 预编译/第三方 googletest；嵌入构建或父项目显式设置 runtime 时不适用；CMake < 3.15 无 CMP0091。
- 关联：`CMakeLists.txt`、`docs/testing.md`（工作区改动）。

### 2026-11-29 MSVC + ASan 混链未插桩的预编译 googletest 会 LNK1319

- 现象：windows-msvc 的 ASan 流水线在链接 `utils_test.exe` 时失败：`LNK2038: mismatch detected for 'annotate_string'/'annotate_vector'/'annotate_optional': value '0' doesn't match value '1'`，最后 `LNK1319: 3 mismatches detected`；同一链接行还有一条 `LNK4044: unrecognized option '/fsanitize=address'; ignored`。
- 根因：MSVC STL 的 `__msvc_sanitizer_annotate_container.hpp` 用 `#pragma detect_mismatch` 给容器 ASan 注解打标记——带 `/fsanitize=address` 的 TU 注册 `annotate_*=1` 并 `#pragma comment(lib, "stl_asan")`，不带 ASan 的 TU 注册 `0`；同一 exe 的标记必须一致，所以未插桩的 `gtest.lib`（预编译包或 FetchContent 默认编译）与 ASan 测试对象冲突。Linux/macOS 没有这套机制，因此只在 windows-msvc 暴露。`LNK4044` 则是 CMake 把编译开关 `/fsanitize=address` 也加到了 link 选项里。
- 修复/规避：ASan 打开时 `googletest` 必须用同样的开关编译——`src/CMakeLists.txt` 在 `ORIGIN_ENABLE_ASAN AND MSVC` 时跳过预编译包、强制 FetchContent 源码构建，`cmake/fetch_gtest.cmake` 对 `gtest` 目标补 `/fsanitize=address /Zi`；`cmake/origin_component.cmake` 的 MSVC 链接选项只保留 `/INCREMENTAL:NO`，不再传 `/fsanitize=address`（clang-cl 分支保留，因为 clang-cl 需要链接期 runtime）。
- 验证：待本地 MSVC x64 Debug + `-DORIGIN_ENABLE_ASAN=ON` 重新 configure/build 确认 `utils_test.exe` 链接通过（此前 CI 已复现）；未跑测试。
- 适用范围：Windows + MSVC（cl.exe）+ `ORIGIN_ENABLE_ASAN=ON` + 使用预编译或默认编译的 googletest；clang-cl、MinGW、Linux/macOS 不触发；不涉及非 ASan 构建。
- 关联：`.github/workflows/asan-validation.yml` 首次 windows-msvc 运行（提交 `5759b02` 之后），`docs/testing.md` §5。

### 2026-11-29 用 PowerShell 文本命令读写含中文的 UTF-8 文件会静默损坏内容

- 现象：用 `Get-Content <file> -Raw` + 处理 + `Set-Content` 改写 `.github/workflows/*.yml`（含中文注释）后，`read` 计 201 行而 `Get-Content` 计 185 行；文件里出现“注释行和 `working-directory:` 被合成一行”的怪行，中文全变乱码，YAML 语义被改掉。
- 根因：Windows PowerShell 5.1 无 BOM 时按 ANSI(GBK) 解码 UTF-8 字节，中文被读成两个 GBK 字符；写回时又把 GBK 字节按单字节/错编码输出，部分字节序列吞掉后续 `\n`，换行被并进字符，行数减少而语法块错位。整个过程不报错。
- 修复/规避：改含中文（或任何非 ASCII）的 UTF-8 文件只用 `edit` / `write` 工具做局部替换或整体重写；不要用 `Get-Content`/`Set-Content`、`-replace` 管道批量改写。必须用 shell 时显式指定编码（`-Encoding utf8`、`[IO.File]::WriteAllText` 且无 BOM），并在写完用 `read` 复核行数与关键行。
- 验证：重写后用 `read` 逐段核对注释与 `working-directory` 未被合并；`npx yaml-lint` 通过；`git diff` 只出现预期行。
- 适用范围：Windows PowerShell 5.1（默认 ANSI）；PowerShell 7 默认 UTF-8 一般不受影响，但仍建议同样规避。适用于仓库内所有含中文的 `.md`/`.yml`/`.json`；不涉及纯 ASCII 文件。
- 关联：2026-11-29 ASan 流水线改造（提交 `a1d02df`）。

### 2026-11-28 预编译三方仓改由 third_lib 的接入脚本统一接管

- 现象：`third_party/` 已经从 third_lib 的安装树整体刷新（本机是目录联接指向 `third_lib/release`），但 `CMakeLists.txt` / `src/CMakeLists.txt` 仍在拼 `third_party/${CMAKE_PRESET}/googletest` 并 `find_package(GTest QUIET)`；预设名对不上时（如 `win_clang_cl_*` 没有产物、某个 debug 预设被删）就会静默退化成 `FetchContent`，看起来正常其实没用到预编译包。
- 根因：消费方的预设命名与 third_lib 的产物目录强耦合，而且 `CMAKE_PRESET` 不是普适变量；谁来挑目录、挑不到怎么办，分散在 `CMakeLists.txt`、presets、`src/CMakeLists.txt` 三处。
- 修复/规避：不要新造根变量——`CMAKE_THIRD_PARTY_PATH` 就是那个根，语义从"某个预设目录"变成"放多个预设的根目录"。顶层保持 `if (NOT CMAKE_THIRD_PARTY_PATH)` 兜底（默认 `${PROJECT_SOURCE_DIR}/third_party`，preset 或 `-D` 给了值就沿用），随后 `if (EXISTS "${CMAKE_THIRD_PARTY_PATH}/cmake/third_lib.cmake") include(...) else() message(WARNING ...)`；脚本会把 `CMAKE_THIRD_PARTY_PATH` 回填成 `<root>/<preset>`，所以 `src/CMakeLists.txt`、`configure_summary`、`origin_build.conf` 全都不用动。`src/CMakeLists.txt` 改 `third_lib_add_package(googletest)`，并按 `TARGET GTest::gtest` 判断是否回退 `FetchContent`（third_lib 在 `find_package(GTest CONFIG)` 失败时会自己造这个 target，所以不能判 `GTest_FOUND`）。`CMakePresets.json` 里同一个变量填 `${sourceDir}/third_party`；需要钉死预设时用 `THIRD_LIB_PRESET`。
- 验证：本机 MSVC x64 Debug 仅 configure（未编译）：日志 `-- third_lib: E:/code/origin/third_party/msvc_x64_debug`（接入脚本只打印选中路径，且不读消费方 `CMAKE_PRESET`）；`cmake --build ... --target help` 列出 4 个 test target；`build.ninja` 的 `LINK_LIBRARIES` 为 `E:\code\origin\third_party\msvc_x64_debug\googletest\lib\gtest.lib`，且 build 目录没有 `_deps/`（未触发 FetchContent）。
- 适用范围：Windows/Linux/macOS 全部预设；依赖 third_lib 安装树里存在 `cmake/third_lib.cmake`（第三方产物随 third_lib 一起发布）。third_party 未准备时只告警，不失败。
- 关联：`CMakeLists.txt`、`src/CMakeLists.txt`、`CMakePresets.json`、`README.md`、`docs/integration.md`、`CHANGELOG.md`、ThirdPartyBuild 仓库 `cmake/config/ThirdPartyBuildConfig.cmake`。
- 更新（2026-11-29）：接入脚本改名为 `cmake/ThirdPartyBuildConfig.cmake`，变量族改为 `THIRD_PARTY_BUILD_*`（`THIRD_PARTY_BUILD_ROOT` / `THIRD_PARTY_BUILD_PRESET`）；`CMAKE_THIRD_PARTY_PATH` 仍被脚本读取并回填，所以顶层只需把 include 文件名换掉。另外 ThirdPartyBuild 从 v1.2.0 起 `release/` 不再入库，CI 改为从 GitHub Release 下载 `third_party_build-<preset>-v<版本>.zip` 解压到 `third_party/<preset>/`，并在 `third_party/cmake/` 放一份接入脚本。

### 2026-11-26 clang-tidy 的 include-cleaner 会把 windows.h 判成未使用并模拟删除

- 现象：Windows CI 的 clang-tidy 在 `filesystem_utils_path.cpp` 报 `included header windows.h is not used directly`，随后出现 `winnt.h(169): "No Target Architecture"`、`minwinbase.h:392` / `processthreadsapi.h` 的 `PCONTEXT` 未知等错误；`process_utils.cpp` 另报缺少 `GetLastError`/`WideCharToMultiByte`/`size_t` 的直接 include。
- 根因：`misc-include-cleaner` 只按符号归属判断，不认 Windows SDK 的“先包含 windows.h，再由窄头文件提供声明”依赖；它把 `windows.h` 当作未使用并在分析中模拟移除，导致 SDK 子头失去目标架构宏。只换成窄头文件（如 `<stringapiset.h>`）同样会触发 `No Target Architecture`。
- 修复/规避：`windows.h` 保留并标 `// IWYU pragma: keep`，上一行加 `// NOLINTNEXTLINE(misc-include-cleaner)`；同时按实际符号补直接 include：`<stringapiset.h>`（MultiByteToWideChar/WideCharToMultiByte）、`<winnls.h>`（CP_UTF8/MB_ERR_INVALID_CHARS/WC_ERR_INVALID_CHARS）、`<errhandlingapi.h>`（GetLastError）、`<cstddef>`（size_t）。不要只保留窄头文件，也不要把 `NOLINT` 当成万能开关而漏掉直接 include。
- 验证：本机 clang-tidy 22.1.8 对 `filesystem_utils_path.cpp`、`process_utils.cpp` 加 `--warnings-as-errors='*'` 均无诊断；`version_test.cpp` 也无诊断；MSVC Debug 与 MinGW Debug 全量 ctest 均 3/3（`utils_test` 150、`logging_test` 231）。
- 适用范围：clang-tidy 22 + Windows SDK（10.0.26100）+ MSVC 14.52 的 Windows 目标；Linux/macOS 不涉及 windows.h；MinGW 的 SDK 头实现不同，未复现，改动仍兼容。
- 关联：2026-11-26 Windows clang-tidy CI 失败、`src/libs/utils/src/filesystem/filesystem_utils_path.cpp`、`src/libs/utils/src/process_utils.cpp`、`docs/guide/platform_macros.md`。
- 后续（2026-12-10）：`filesystem_utils_path.cpp` 已拆分为 `src/libs/utils/src/filesystem/path.cpp`（提交 `33a2e0b`）；上面保留旧路径和旧行号作为当时的证据。

### 2026-11-26 移除公共头的 windows.h 后，.cpp 不能单独包含 processthreadsapi.h

- 现象：Windows CI 的 Release 构建在 `src/libs/utils/src/thread_utils.cpp` 报 `winnt.h(169): error C1189: #error: "No Target Architecture"`；本机 Debug 增量构建未复现，说明依赖头文件的增量依赖可能漏掉这类问题。
- 根因：`thread_utils.cpp` 只包含 `<processthreadsapi.h>`，它依赖 `windows.h` 先定义目标架构宏（如 `_AMD64_`）。之前 `thread_types.h` 间接包含 `<windows.h>`，所以能编译；本次为了公共头去 Windows 宏污染删掉后，单独包含 SDK 子头就失去了架构定义。
- 修复/规避：在 Windows 分支包含 `<windows.h>`，由它引入 `GetCurrentThreadId` 及所需 SDK 子头；不要只包含 `processthreadsapi.h`/`fileapi.h` 这类依赖 `windows.h` 上下文的头。检查公共头删除 `windows.h` 时，所有原本靠它间接获得声明的 `.cpp`。
- 验证：本机 `msvc_x64_release` configure/build 通过，Release `ctest` 3/3（`utils_test` 150、`logging_test` 231，14.34s）；CI 同一 Release 构建由该提交修复。
- 适用范围：Windows MSVC（尤其完整 Release 构建）；MinGW 的 SDK 头实现不同，未复现，但同样建议包含 `<windows.h>`。Linux/macOS 不适用。
- 关联：2026-11-26 Windows CI 失败、`src/libs/utils/src/thread_utils.cpp`、`thread_types.h` 去 `<windows.h>` 的改动。

- 现象：Linux CI 的 `FilesystemErrorCodeApi.SymlinkAndSpecialFiles` 失败，`ASSERT_LT(socketPath.size(), sizeof(address.sun_path))` 报 `114 vs 108`。
- 根因：`sockaddr_un::sun_path` 只有约 108 字节（含结尾 NUL），而测试把 socket 建在构建目录下；CI 工作区路径较长，拼出的绝对路径超过上限。普通文件路径的 4096 字节上限在这里不适用。
- 修复/规避：测试改用 `std::filesystem::temp_directory_path()` 加 pid 生成短路径，并在 `memcpy` 前保留长度断言。另把 FIFO 断言改为“`mkfifo` 成功才校验”，因为 WSL 的 `/mnt` 挂载（drvfs）不支持 FIFO；CI 的 ext4 仍会执行该断言。
- 验证：WSL Linux `utils_test` 331/331 通过；MSVC x64 Debug、MinGW Debug 的 `utils_test` 均 146/146 通过。
- 适用范围：POSIX 下 `AF_UNIX` 测试或工具；Windows 无 `sun_path` 限制，不适用。FIFO 的 `/mnt` 限制仅针对 WSL drvfs，普通 Linux 文件系统可用。生产代码不应为规避该限制把业务 socket 放到临时目录，本条目只针对测试路径。
- 关联：2026-11-26 Linux CI 失败、`src/libs/utils/tests/error_code/error_code_api_test.cpp`。

### 2026-11-26 Windows 上 logging_test 停在异步用例并以 0xCFFFFFFF/0xC0000409 退出，先排查二进制一致性

- 现象：ctest 报 `logging_test` 失败，但 gtest 已跑完大部分用例，输出停在 `LoggingMPMCTest.AsyncMpmc`（旧名 `TestLoggingMPMC.async_mpmc`）收尾，没有最终 `[ PASSED ]`/`[ FAILED ]` 汇总；退出码为 `0xCFFFFFFF`（Application Hang）或 `0xC0000409`，耗时明显长于正常值。
- 根因：未最终确认。两次都在整库重建、重新链接 `origin_loggingd.dll` 后消失；更像测试可执行与共享库不同步，或异步任务池退出时序问题，而不是普通断言失败。
- 修复/规避：先全量构建目标而非只构建测试目标，确认测试二进制与 DLL 同批；再单独跑 `--gtest_filter=LoggingMPMCTest.*` 复现；最后才怀疑代码。临时 `fprintf` 曾定位到 `TaskPool::reset()`，但重新链接后不再复现，说明不能只凭一次挂起下结论。
- 验证：重建后 MSVC 与 MinGW 的 ctest 均 3/3，`logging_test` 231 个用例通过；`LoggingMPMCTest.*` 连跑 5 次通过。
- 适用范围：Windows MSVC Debug 共享库 + ctest；`0xCFFFFFFF`/`0xC0000409` 只作为“异常退出”线索，不能直接等同于某段代码缺陷。Linux/MinGW 未复现，根因待确认。
- 关联：2026-11-25/26 P1/P2 批次验证。

### 2026-11-26 PowerShell 下 ctest 的 stderr 会触发 NativeCommandError

- 现象：`ctest --output-on-failure` 实际测试通过，PowerShell 仍抛 `NativeCommandError`，甚至让整条命令看起来失败；gtest/日志写到 stderr 时更明显。
- 根因：PowerShell 把原生进程的 stderr 当成错误记录；在管道/重定向组合里，`$LASTEXITCODE` 与错误流容易混在一起判断。
- 修复/规避：把 ctest 输出整体重定向到文件（`ctest ... *> out\ctest.log`），先看文件末尾和 `ctest` 的退出码；不要把 gtest 的 stderr 当成命令失败。bash 下无此问题。
- 验证：同一 ctest 命令在重定向后能正确读到 `100% tests passed` 与退出码。
- 适用范围：Windows PowerShell 5.1/7 调用会写 stderr 的原生程序；bash、cmd 不受影响。
- 关联：[testing.md](testing.md)、2026-11-25/26 构建验证。

### 2026-11-25 symlink_status 对“文件/子路径”返回 ENOTDIR，不能直接当目录类型错误

- 现象：Linux CI 上 `delete_dir("<可执行文件>/nonexistent")` 返回 `ERR_FILESYS_NOT_DIRECTORY`，测试期望 `ERR_COMM_SUCCESS`；日志显示 `get_entry_type` 的 `symlink_status` 返回 errCode 20（ENOTDIR）。
- 根因：`get_entry_type` 从 `fs::exists` 改为 `fs::symlink_status(path, ec)` 后，只把 `no_such_file_or_directory` 映射为不存在。路径中间一段是普通文件时，POSIX 返回 ENOTDIR；`delete_dir` 忽略该错误，把 `EntryType::Unknown` 当成“不是目录”，破坏了“删除不存在的目录应成功”的幂等语义。`fs::exists` 对同一路径返回 false，所以旧实现没有暴露。
- 修复/规避：`get_entry_type` 同时把 `std::errc::not_a_directory` 归为 `EntryType::Nonexistent`；`delete_dir` 因此回到成功路径。新增 `FilesystemErrorCodeApi.MissingPathUnderFileComponent` 回归测试，直接断言类型和删除结果。
- 验证：MSVC x64 Debug、MinGW Debug 的 `utils_test` 均 146/146 通过；Linux CI 由同一回归测试覆盖。
- 适用范围：`std::filesystem::symlink_status` 替代 `exists` 做存在性判断的代码，POSIX 下尤其明显；Windows 上该路径通常报 `ERROR_PATH_NOT_FOUND`，但仍建议保留 `not_a_directory` 分支。不要把 ENOTDIR 一律映射为 `ERR_FILESYS_NOT_DIRECTORY`，否则会破坏删除/创建等幂等操作。
- 关联：提交 `b5e02e0`、2026-11-25 Linux CI 失败。

### 2026-11-25 DSH 沙箱下 CMake/Ninja 的 try_compile 挂起

- 现象：`cmake --preset=msvc_x64_debug` 停在 “Detecting C compiler ABI info” / `try_compile`，长时间不返回；`cmake`、`ninja` 进程存在但 CPU 接近 0，没有 `cl.exe` 子进程；删除 `.ninja_lock` 无效。
- 根因：DSH 的 workspace-write/只读沙箱限制子进程创建命名管道，Ninja 在 `try_compile` 中用 pipe 捕获编译器输出，子进程无法启动，父进程一直等待。不是编译慢，也不是 Ninja 锁残留。
- 修复/规避：构建和 ctest 从开始就使用完整权限（`sandbox_permissions: danger-full-access`）或放到普通终端/持久终端运行；不要反复删锁文件。若失败配置已把 `CMAKE_C_COMPILER` 写成相对 `cl.exe`，用完整 `cl.exe` 路径加 `--fresh` 重新 configure。
- 验证：同一 configure/build/install 命令在 full access 下通过；MSVC x64 Debug 与 MinGW Debug 的 ctest 均 3/3。
- 适用范围：Windows + DSH 受限沙箱 + CMake 的 Ninja 生成器；MinGW Makefiles 未复现，Linux/WSL 未复现。普通终端或无沙箱环境不需要此规避。
- 关联：2026-11-25 P0 修复；[testing.md](testing.md)。

### 2026-11-25 PowerShell 无法 dot-source load_msvc_env.ps1

- 现象：`. .\script\load_msvc_env.ps1` 被执行策略拒绝，当前会话仍未导入 MSVC 环境。
- 根因：PowerShell 默认 ExecutionPolicy（Restricted/AllSigned 等）禁止加载本地脚本；`load_msvc_env.ps1` 需要 dot-source 才能修改当前会话环境。
- 修复/规避：先执行 `Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass -Force`，再 dot-source；只影响当前进程，不修改机器或用户级策略。
- 验证：同一会话内 `cl.exe`、`cmake` 可用，configure/build 通过。
- 适用范围：Windows PowerShell 5.1 与 PowerShell 7，策略为 Restricted/AllSigned 时；bash 的 `source ./script/load_msvc_env.sh` 不受影响。
- 关联：`script/load_msvc_env.ps1`；构建说明见项目 `AGENTS.md`。

### 2026-11-25 Origin 构建/测试入口的非直觉点

- 现象：`cmake --build --preset=*_build` 会顺带 install；ctest 只出现 `container_test`/`utils_test`/`logging_test`，看不到 `origin_test`；`check_tidy.sh` 会自己执行 configure，可能选中 Linux/WSL preset。
- 根因：所有 `*_build` 继承 `project_build_base`，targets 含 `install`；`src/tests/CMakeLists.txt` 只有 `add_executable`，没有 `add_test`；`check_tidy.sh` 在没有编译数据库时自动 configure。
- 修复/规避：改动后先跑组件 ctest，最后再单独运行 `origin_test` 聚合进程；构建/测试前先导入 MSVC 环境；跑 `check_tidy.sh` 前确认 preset 和编译数据库，避免误在 WSL 中配置。
- 验证：2026-11-25 MSVC 与 MinGW 的组件 ctest 均 3/3；`origin_test` 需手动运行，未注册进 ctest。
- 适用范围：Origin 仓库所有平台；具体命令和测试目标见 [testing.md](testing.md)。
- 关联：[testing.md](testing.md)、`CMakePresets.json`、`src/tests/CMakeLists.txt`。
