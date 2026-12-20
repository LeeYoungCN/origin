---
name: origin-build-verify
description: 仅在用户明确要求构建、测试或验证时使用。默认跑 MSVC x64 Debug 与 MinGW Debug 的构建和聚合测试 test_origin；需要定位单个组件时再用 ctest。分类环境、配置、编译、链接和测试失败，并给出可复现命令。用户只说“跑测试”时不要运行 check_layers/check_tidy；只读问答、纯审计评审，或仅发生代码/CMake/测试改动但没有明确验证要求时不要使用。
---

# Origin 构建验证

用仓库已有 preset 验证改动，默认验证 **MSVC x64 Debug** 和 **MinGW Debug**。不要自创 preset，不要为了“干净”删除 `out/` 或 build 目录。

## 输入与边界

- 触发条件：用户明确要求“构建 / 测试 / 验证 / 跑全量 / 按本 skill 跑”。仅仅发生代码、CMake 或测试改动不构成触发条件；未明确要求时不运行任何构建、ctest、`check_layers.sh` 或 `check_tidy.sh`。
- 用户只说“跑测试”时，只做构建 + 聚合 `test_origin`；需要定位组件时再跑 ctest。不要自动运行 `check_layers.sh` 或 `check_tidy.sh`。静态检查是独立请求。
- 可选参数：preset 名称、只跑某一个 preset、只跑某个测试。
- 默认矩阵：`win_msvc_x64_debug`、`win_mingw_debug`。
- 只报告和验证，不修改源码，不自动格式化，不提交；用户明确要求修复时才改代码。
- 验证后若需修复，先给出方案（失败根因、改动文件、验证方式）并等用户确认再动手。
- 不执行 `git clean`、`rm -rf out`、`--clean` 等破坏性操作；需要清理构建目录时先征得用户同意。

## 0. 先确认三个事实

- 所有 `*_build` preset 的 target 是 `all` + `install`；`cmake --build --preset=...` 会顺带安装，不要误判为“多做了事”。
- `ctest` 注册 `test_Common` / `test_Container` / `test_Utils` / `test_Logging` 四个组件进程；聚合进程 `test_origin` 会构建但**不在 ctest**。默认跑 `test_origin` 即可，它包含全部组件用例；只有在需要定位单个组件时才跑 ctest。
- `asan-validation.yml` 是 Debug + ASan 验证（跑聚合 `test_origin`），`clang-tidy.yml` 三平台但不阻塞合并。不要把“CI 没红”当成完整验证。

纯文档、Skill、注释改动不要求构建；涉及代码/CMake/测试的改动，也只在用户明确要求验证时才走下面的矩阵。

## 1. 记录基线

```bash
git rev-parse --show-toplevel
git rev-parse --short HEAD
git status --short
```

确认当前目录是仓库根目录。记录改动文件，后续只对相关目标做定向复跑。

如果 preset 不明确：

```bash
./script/cmake_tools.sh --preset=list
```

## 2. MSVC x64 Debug

在 Git Bash / MSYS2 中执行。必须先导入环境，`source` 不能省略：

```bash
source ./script/load_msvc_env.sh
command -v cl.exe
command -v rc.exe
cmake --preset=win_msvc_x64_debug
cmake --build --preset=win_msvc_x64_debug_build --parallel
./out/build/win_msvc_x64_debug/bin/test_origin.exe --gtest_brief=1
```

PowerShell 对应命令：

```powershell
. .\script\load_msvc_env.ps1
cmake --preset=win_msvc_x64_debug
cmake --build --preset=win_msvc_x64_debug_build --parallel
.\out\build\win_msvc_x64_debug\bin\test_origin.exe --gtest_brief=1
```

如果 `cl.exe` 或 `rc.exe` 找不到，先按环境问题处理，不要改 CMake 或源码。

## 3. MinGW Debug

```bash
./script/cmake_tools.sh -s win_mingw_debug --configure --build
./out/build/win_mingw_debug/bin/test_origin.exe --gtest_brief=1
```

构建完成后直接运行聚合进程：

```bash
./out/build/win_mingw_debug/bin/test_origin.exe --gtest_brief=1
```

如果另外跑 ctest，日志和 JUnit 报告在：

```text
out/Testing/win_mingw_debug_ctest/Test_ALL.log
out/Testing/win_mingw_debug_ctest/Test_ALL.xml
```

## 4. 失败处理

按阶段分类，不要把环境失败误报成代码失败：

1. **配置失败**：编译器/生成器/SDK 找不到，或 CMake 自身报错。
2. **编译失败**：`error C...`、`fatal error`，记录首个真实错误的文件和行号。
3. **链接失败**：`LNK...`、`undefined reference`，记录缺失符号和目标库。
4. **测试失败**：记录失败测试名和断言，不要只看 ctest 汇总。
5. **工具/沙箱问题**：CMake 长时间无输出或进程被中断时，先检查环境和执行权限，不要先怀疑代码。

定向复跑：

```bash
ctest --preset=win_msvc_x64_debug_ctest -R '<test-regex>' --output-on-failure
ctest --preset=win_msvc_x64_debug_ctest --rerun-failed --output-on-failure
```

MinGW 可用：

```bash
./script/cmake_tools.sh -s win_mingw_debug --ctest='<test-regex>'
```

需要看具体 gtest 用例时：

```bash
./script/cmake_tools.sh -s win_mingw_debug --gtest-target=test_Utils --gtest='<case-filter>'
```

更细的分类和日志位置见 `references/failure-triage.md`。

## 5. 静态检查（仅用户明确要求时）

默认跳过。只有用户明确要求“静态检查 / check_layers / check_tidy”时，才对改动的 C++ 文件执行：

```bash
./script/check_layers.sh
./script/check_tidy.sh
```

- `check_tidy.sh` 默认检查改动文件；不要为了通过而自动 `--fix`，除非用户同意。
- 不要在验证过程中顺手改无关文件。
- 格式化只在用户要求时执行 `./script/format_all.sh`。
- 用户只说“跑测试”时，报告里写“静态检查未运行（未要求）”，不要把它当作测试失败。

## 6. 输出

报告必须包含：

| 项目 | 内容 |
|---|---|
| 基线 | commit、工作区是否有改动 |
| 矩阵 | 实际运行的 preset |
| 结果 | 配置 / 构建 / 测试分别通过或失败 |
| 测试 | 通过数、失败测试名（如有） |
| 证据 | 首个错误、失败断言、日志路径 |
| 复现 | 可直接执行的失败命令 |
| 收尾 | 如用户要求静态检查，记录 `check_layers`、`check_tidy` 结果；否则写“未运行（未要求）” |

只有在 `test_origin` 实际跑过且通过时才能说“测试通过”。只跑了组件 ctest 要写明“组件 ctest 通过，聚合进程未跑”。
