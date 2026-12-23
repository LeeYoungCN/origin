# 日期时间工具（`origin::date_time`）

跨平台（Windows / Linux / macOS）的时间处理接口：获取当前时间、时间戳与时间组件互转、
格式化、日期名称查询。

## 头文件与命名空间

| 内容 | 头文件 | 命名空间 |
|---|---|---|
| 时间类型（`TimestampMs`、`DateTimeSt` 等） | `origin/common/types/date_time_types.h` | **全局命名空间** |
| 时间常量 | `origin/common/constants/date_time_constants.h` | `origin::date_time` |
| 工具接口 | `origin/date_time/date_time.h` | `origin::date_time` |

> 类型定义在全局命名空间，不在 `origin::date_time` 里；`TimestampMs`、`DateTimeSt`
> 直接写名字即可。

## 类型

```cpp
using TimestampSec = int64_t;   // 秒级时间戳
using TimestampMs  = int64_t;   // 毫秒级时间戳（Unix epoch 基准）
using DurationSec  = int64_t;   // 秒级间隔
using DurationMs   = int64_t;   // 毫秒级间隔

struct DateTimeSt {
    uint32_t year = 0;    // 4 位年份
    uint32_t month = 0;   // 1-12
    uint32_t day = 0;     // 1-31
    uint32_t hour = 0;    // 0-23
    uint32_t minute = 0;  // 0-59
    uint32_t second = 0;  // 0-59
    uint32_t millis = 0;  // 0-999
    uint32_t wday = 0;    // 0-6，具体对应关系取决于系统（通常 0 为周日）
    uint32_t yday = 0;    // 年内天数，0-365
};

enum class TimeZone {
    Utc,    // 世界协调时间
    Local,  // 本地时区
};
```

## 常用常量（`origin::date_time`）

| 常量 | 值 | 说明 |
|---|---|---|
| `kDefaultTimeFmt` | `"%Y-%m-%d %H:%M:%S"` | 常用格式，需显式传给格式化接口 |
| `kDefaultTimeFmtMs` | `"%Y-%m-%d %H:%M:%S.%3f"` | 带毫秒的常用格式，需显式传入 |
| `kMaxTimeStrLen` | `256` | 时间字符串建议缓冲长度 |
| `kMillisPerSec` | `1000` | 单位换算 |
| `kUnixEpochMs` | `0` | Unix epoch 毫秒值 |

其余换算常量（`kMillisPerMinute`、`kMillisPerHour`、`kMillisPerDay` 等）
与范围常量（`kMinMonth`、`kMaxMonth`、`kMinWeekday`、`kMaxWeekday` 等）见头文件。

## 接口

可失败接口统一返回 `ErrorCode`，需要产出值的接口用末尾出参；同时提供忽略错误码的
值返回重载（失败返回默认值）。值返回重载在头文件声明、在 `.cpp` 定义，避免头文件
内联代码膨胀。

### 获取当前时间

| 接口 | 说明 |
|---|---|
| `TimestampMs get_now_timestamp_ms()` | 当前毫秒时间戳 |
| `ErrorCode get_now_date_time(DateTimeSt& out)` | 当前本地时间组件；失败返回错误码 |
| `DateTimeSt get_now_date_time()` | 值返回便捷版；失败返回全 0 时间 |

### 时间转换

| 接口 | 说明 |
|---|---|
| `ErrorCode local_date_time(TimestampMs, DateTimeSt& out)` | 时间戳 → 本地时间组件 |
| `ErrorCode utc_date_time(TimestampMs, DateTimeSt& out)` | 时间戳 → UTC 时间组件 |
| `ErrorCode timestamp_to_date_time(TimestampMs, TimeZone, DateTimeSt& out)` | 指定时区转换（`time_zone` 无默认值） |
| `ErrorCode date_time_to_timestamp(const DateTimeSt&, TimestampMs& out)` | 本地时间组件 → 时间戳；失败时 `out = -1` |

**值返回重载（忽略错误码，定义在 `.cpp`）**：

```cpp
DateTimeSt local_date_time(TimestampMs timestamp);                       // 失败: 字段全 0
DateTimeSt utc_date_time(TimestampMs timestamp);                         // 失败: 字段全 0
DateTimeSt timestamp_to_date_time(TimestampMs timestamp,
                                  TimeZone time_zone = TimeZone::Local);  // 失败: 字段全 0
TimestampMs date_time_to_timestamp(const DateTimeSt& date_time);           // 失败: -1
```

### 计算与等待

| 接口 | 说明 |
|---|---|
| `DurationMs diff_timestamp(TimestampMs x, TimestampMs y)` | 两个时间戳之差 |
| `DurationMs diff_date_time(const DateTimeSt& x, const DateTimeSt& y)` | 两个时间组件之差 |
| `void sleep_ms(DurationMs ms)` | 毫秒级睡眠 |

### 日期名称

| 接口 | 说明 |
|---|---|
| `std::string_view get_month_full_name(uint32_t month)` | `"January"` …；越界返回空视图 |
| `std::string_view get_month_abbr_name(uint32_t month)` | `"Jan"` … |
| `std::string_view get_weekday_full_name(uint32_t weekday)` | `"Monday"` …；越界返回空视图 |
| `std::string_view get_weekday_abbr_name(uint32_t weekday)` | `"Mon"` … |

名称查询直接返回结果，不返回 `ErrorCode`；参数越界时返回空 `string_view` 并打
`DEBUG_LOG_ERR`。名称表不会出现空字符串，因此空视图可以作为失败信号。

### 格式化

**值返回版（忽略错误码，定义在 `.cpp`）**：直接拿结果，失败时返回空串 / `0`；
`format` 默认 `kDefaultTimeFmt`，`time_zone` 默认 `TimeZone::Local`：

```cpp
std::string format_time_string(TimestampMs timestamp,
                               const std::string_view& format = kDefaultTimeFmt,
                               TimeZone time_zone = TimeZone::Local);
std::string format_time_string(const DateTimeSt& date_time,
                               const std::string_view& format = kDefaultTimeFmt);

size_t format_time_buffer(char* buffer, size_t buffer_size, TimestampMs timestamp,
                          const std::string_view& format = kDefaultTimeFmt,
                          TimeZone time_zone = TimeZone::Local);
size_t format_time_buffer(char* buffer, size_t buffer_size, const DateTimeSt& date_time,
                          const std::string_view& format = kDefaultTimeFmt);
```

**ErrorCode 版（需要区分错误原因时）**：没有默认参数，所有参数必须显式传入：

```cpp
ErrorCode format_time_string(TimestampMs timestamp, const std::string_view& format,
                             TimeZone time_zone, std::string& out);
ErrorCode format_time_string(const DateTimeSt& date_time, const std::string_view& format,
                             std::string& out);

ErrorCode append_time_string(std::string& time_string, TimestampMs timestamp,
                             const std::string_view& format, TimeZone time_zone);
ErrorCode append_time_string(std::string& time_string, const DateTimeSt& date_time,
                             const std::string_view& format);

ErrorCode format_time_buffer(char* buffer, size_t buffer_size, TimestampMs timestamp,
                             const std::string_view& format, TimeZone time_zone, size_t& out_len);
ErrorCode format_time_buffer(char* buffer, size_t buffer_size, const DateTimeSt& date_time,
                             const std::string_view& format, size_t& out_len);
```

> 选择建议：只想要结果就用值返回版；需要区分“参数错误 / 缓冲区不足”时用 ErrorCode 版。
> 两套接口都声明在头文件；值返回版的具体实现放在 `.cpp`，不占用头文件内联代码。

| 占位符 | 含义 | 示例 |
|---|---|---|
| `%Y` | 4 位年份 | `2026` |
| `%y` | 2 位年份 | `26` |
| `%m` | 2 位月份 | `11` |
| `%d` | 2 位日期 | `17` |
| `%H` | 2 位小时（24 小时制） | `15` |
| `%M` | 2 位分钟 | `30` |
| `%S` | 2 位秒 | `45` |
| `%B` | 完整月份名 | `November` |
| `%b` / `%h` | 缩写月份名 | `Nov` |
| `%A` | 完整星期名 | `Monday` |
| `%a` | 缩写星期名 | `Mon` |
| `%3f` | 3 位毫秒 | `678` |
| `%%` | 百分号 | `%` |

## 示例

```cpp
#include <cstdio>
#include <string>

#include <origin/common/constants/date_time_constants.h>
#include <origin/date_time/date_time.h>
#include <origin/common/error/error_codes.h>
#include <origin/common/error/error_message.h>

int main()
{
    const TimestampMs now = origin::date_time::get_now_timestamp_ms();

    DateTimeSt dt{};
    if (origin::date_time::local_date_time(now, dt) != ERR_COMM_SUCCESS) {
        return 1;
    }

    // 默认格式 + 本地时区
    std::string text;
    if (origin::date_time::format_time_string(
            dt, origin::date_time::kDefaultTimeFmt, origin::date_time::TimeZone::Local, text) !=
        ERR_COMM_SUCCESS) {
        return 1;
    }
    std::printf("%s\n", text.c_str());

    // 指定带毫秒的格式
    std::string textMs;
    if (origin::date_time::format_time_string(
            dt, origin::date_time::kDefaultTimeFmtMs, origin::date_time::TimeZone::Local, textMs) !=
        ERR_COMM_SUCCESS) {
        return 1;
    }
    std::printf("%s\n", textMs.c_str());

    // 写入缓冲区（需要区分参数错误 / 缓冲区不足时）
    char buffer[origin::date_time::kMaxTimeStrLen];
    size_t len = 0;
    const ErrorCode bufRc = origin::date_time::format_time_buffer(
        buffer, sizeof(buffer), dt, "%Y/%m/%d %H:%M", len);
    if (bufRc != ERR_COMM_SUCCESS) {
        std::printf("format buffer failed: %s\n", get_error_message(bufRc));
        return 1;
    }
    std::printf("%s\n", buffer);
    return 0;
}
```

## 注意事项

- 时间转换/格式化等可失败接口返回 `ErrorCode`：成功为 `ERR_COMM_SUCCESS`，失败为具体错误码；
  日期名称查询直接返回值，越界返回空视图；
- 格式化接口有两套：值返回版（声明在头文件、定义在 `.cpp`，失败返回空串/`0`）和
  ErrorCode 版（所有参数显式传入）；
- ErrorCode 版格式化失败返回具体错误码（如 `ERR_COMM_BUFFER_OVERFLOW`、
  `ERR_COMM_PARAM_INVALID`）；值返回版失败时返回空串 / `0`，无法区分原因；
- `format_time_buffer` 的 `buffer` 不能为 `nullptr`，`buffer_size` 必须大于 0，
  建议至少 `kMaxTimeStrLen`；
- `local_date_time` 转换失败返回 `ERR_DATE_TIME_TIMESTAMP_INVALID`，`out` 字段全为 0
  （`year == 0` 可判定）；值返回版此时返回全 0 结构；
- 日期名称固定为英文，不做本地化；
- `wday` / `yday` 的取值来自底层系统实现，跨平台使用时以实际测试为准。
