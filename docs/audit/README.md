# Origin 审计记录

本目录用于把一次性的代码扫描、问题结论和修复状态固化在仓库里，不依赖会话缓存或聊天记录。`findings.json` 是状态主数据，Markdown 报告保存证据、建议和验证过程；两者冲突时，以 `updated_at` 较新者为准并尽快同步。

根目录 `AGENTS.md` 指向本文件，新会话按以下顺序读取：

1. `docs/audit/README.md`（本文件）；
2. `docs/audit/findings.json`；
3. 相关 `docs/audit/YYYY-MM-DD-*.md` 报告；
4. 需要时再回源码核对行号。

## 状态约定

| 状态 | 含义 |
|---|---|
| `open` | 已确认，未修复 |
| `partial` | 已修一部分，仍有明确缺口 |
| `fixed` | 已修复，必须记录提交或工作区改动 + 验证 |
| `decision` | 设计决策，不是待修 bug |
| `wontfix` | 明确不修，需写原因 |

## 当前状态

当前 53 项：0 `open` / 0 `partial` / 53 `fixed` / 0 `wontfix`。

剩余项：无。原 `LOGGING-012` 剩余的 I/O 失败注入缺口已转入 [#21](https://github.com/LeeYoungCN/origin/issues/21) 跟踪。

### 报告

当前无审计报告。

两份 2026-11-22 历史报告（全项目审计 26 项、logging/utils 审计既有 28 项）已随结论过时删除；2026-11-29 异步 `flush()` 语义经确认是设计行为而非缺陷，已从审计移除，语义说明见 [`docs/guide/logging.md`](../guide/logging.md) 与异步 logger 接口注释；`LOGGING-012` 的 I/O 失败注入缺口已转入 [#21](https://github.com/LeeYoungCN/origin/issues/21)。当前 53 项的逐项状态、证据、提交和验证统一见 `findings.json`。

## 如何新增一次扫描

1. 复制 `template.md` 为 `YYYY-MM-DD-<scope>.md`；
2. 在报告中写清基线（HEAD、工作区改动）、范围、方法、限制；
3. 每个问题分配稳定 ID，例如 `UTILS-001`、`LOGGING-003`；
4. 在 `findings.json` 的 `issues` 中追加条目，或在原条目上更新状态；
5. 更新本文件的当前状态计数和报告列表；
6. 提交时把报告、`findings.json`、README 一起提交。

## 修复后怎么更新

- 只改 `status`，不要删除历史问题；
- `fixed` 必须写：
  - `fixed_in`：提交 hash，或 `working-tree`；
  - `verification`：实际跑过的命令/测试结果；
- 如果只修了一部分，标 `partial`，并在 `note` 里写清剩余缺口；
- 设计决策放 `decisions`，不要伪装成 bug；
- 同步本文件的当前状态计数。

## 最小提示词

```text
先读 docs/audit/README.md 和 docs/audit/findings.json，
按 open/partial 条目继续，不要重复全量扫描。
```
