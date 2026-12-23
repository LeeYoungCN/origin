# UTF-8 入门

> 面向不熟悉 Unicode / UTF-8 的读者，结合 Origin 内部实现
> `src/libs/utils/src/detail/utf8.cpp` 里的 `is_valid_utf8`、`utf8_to_wide`、
> `wide_to_utf8` 说明。

## 1. 三个概念：字符、码点、编码

- **字符**：人看到的一个符号，例如 `A`、`中`、`😀`。
- **码点（code point）**：Unicode 给每个字符分配的编号，写成 `U+XXXX`。
  例如 `A` 是 `U+0041`，`中` 是 `U+4E2D`，`😀` 是 `U+1F600`。
- **编码**：把码点存成字节序列的规则。常见的有 UTF-8、UTF-16、UTF-32。

码点只是编号，不规定怎么存。同一个码点：

- UTF-8 用 1~4 个字节；
- UTF-16 用 1~2 个 16 位单元；
- UTF-32 固定用 1 个 32 位单元。

这里的“字节”或“16 位单元”叫**码元（code unit）**。一个码点可能对应多个码元。

## 2. Unicode 码点范围

Unicode 码点的合法范围是 `U+0000` 到 `U+10FFFF`，共 1,114,112 个位置。

需要知道两个特殊区域：

- **代理区**：`U+D800` 到 `U+DFFF`。这些值不是合法码点，专门留给 UTF-16
  表示 BMP 以外的字符。UTF-8 里不允许出现代理区码点。
- **非字符（noncharacter）**：例如 `U+FDD0..U+FDEF`、每个平面末尾的
  `U+FFFE` / `U+FFFF`、`U+10FFFF`。它们的编码是合法的，但通常不用于文本。
  `is_valid_utf8` 不会拒绝它们。

BMP 指 `U+0000..U+FFFF` 的基本多文种平面；`U+1F600` 这类 emoji 在 BMP 之外。

## 3. UTF-8 的字节规则

UTF-8 是变长编码，首字节的高位决定这个字符占几个字节：

| 字节数 | 字节形状 | 码点范围 | 有效载荷位 |
|---:|---|---|---:|
| 1 | `0xxxxxxx` | `U+0000..U+007F` | 7 |
| 2 | `110xxxxx 10xxxxxx` | `U+0080..U+07FF` | 11 |
| 3 | `1110xxxx 10xxxxxx 10xxxxxx` | `U+0800..U+FFFF` | 16 |
| 4 | `11110xxx 10xxxxxx 10xxxxxx 10xxxxxx` | `U+10000..U+10FFFF` | 21 |

几条关键规则：

- ASCII（`U+0000..U+007F`）用一个字节，和 ASCII 完全兼容；
- 后续字节必须以 `10` 开头，叫**续字节**；
- 首字节里 `x` 的位置加上续字节的低 6 位，拼出码点；
- 4 字节最多携带 21 位，刚好覆盖 `U+10FFFF`，所以 UTF-8 不需要 5/6 字节；
- 因为续字节都以 `10` 开头，从任意字节位置可以较快找回字符边界，这叫自同步。

## 4. 编码示例

| 字符 | 码点 | UTF-8 | UTF-16 | UTF-32 |
|---|---|---|---:|---:|
| `A` | `U+0041` | `41` | `0041` | `00000041` |
| `é` | `U+00E9` | `C3 A9` | `00E9` | `000000E9` |
| `中` | `U+4E2D` | `E4 B8 AD` | `4E2D` | `00004E2D` |
| `😀` | `U+1F600` | `F0 9F 98 80` | `D83D DE00` | `0001F600` |
| 最大码点 | `U+10FFFF` | `F4 8F BF BF` | `DBFF DFFF` | `0010FFFF` |

以 `中` 为例，`U+4E2D` 的二进制是 `0100 1110 0010 1101`，拆成 3 字节：

```text
U+4E2D = 0100 111000 101101
         0100 -> 1110 0100 = E4
       111000 -> 10 111000 = B8
       101101 -> 10 101101 = AD
```

以 `😀` 为例，`U+1F600` 是 21 位里的 `000 011111 011000 000000`：

```text
000    -> 11110 000 = F0
011111 -> 10 011111 = 9F
011000 -> 10 011000 = 98
000000 -> 10 000000 = 80
```

## 5. 解码过程

从 `E4 B8 AD` 还原 `U+4E2D`：

```text
E4 = 1110 0100
     首字节是 1110xxxx，所以总共 3 字节，先取低 4 位：0x4
B8 = 10 111000
     是续字节，取低 6 位 0x38，拼进去：0x4 << 6 | 0x38 = 0x138
AD = 10 101101
     是续字节，取低 6 位 0x2D，拼进去：0x138 << 6 | 0x2D = 0x4E2D
```

所以结果是 `U+4E2D`，也就是 `中`。

`is_valid_utf8` 的循环就是重复这个过程：读首字节、确定长度、检查每个续字节、
拼接码点、做合法性检查、前进 `length` 个字节。

## 6. 什么算“合法 UTF-8”

除了“形状对”，还要拒绝下面几类：

| 非法输入 | 问题 |
|---|---|
| `80` | `80..BF` 不能当首字节，它是孤立续字节 |
| `FF` | `F8..FF` 不是合法首字节 |
| `C3 28` | `C3` 后面必须是续字节，`28` 不是 |
| `E4 B8` | 3 字节序列被截断 |
| `C0 80` | **overlong**：用 2 字节编码 `U+0000`，应该用 1 字节 |
| `E0 80 80` | overlong：用 3 字节编码 `U+0000` |
| `F0 80 80 80` | overlong：用 4 字节编码 `U+0000` |
| `ED A0 80` | 编码了代理区码点 `U+D800`，UTF-8 不允许 |
| `F4 90 80 80` | 编码了 `U+110000`，超过 `U+10FFFF` |

反过来，这些是合法的：

- `41`：ASCII `A`；
- `E4 B8 AD`：`中`；
- `F0 9F 98 80`：`😀`；
- `F4 8F BF BF`：`U+10FFFF`；
- `00`：NUL，合法 UTF-8 字节，但文件/路径 API 通常不能接受；
- `EF BB BF`：UTF-8 BOM，编码的是 `U+FEFF`，合法但通常不需要。

`is_valid_utf8` 检查的正是这张表：首字节形状、续字节、截断、overlong、
代理区、码点上限。

## 7. UTF-16、UTF-32 与 `wchar_t`

- **UTF-16**：BMP 内的码点用一个 16 位单元；BMP 外拆成两个 16 位单元，
  叫代理对。例如 `😀` 的 UTF-16 是 `D83D DE00`。
  单独一个 `D800..DFFF` 是非法 UTF-16。
- **UTF-32**：一个码点固定用一个 32 位单元，例如 `😀` 是 `0001F600`。

`wchar_t` 的宽度是**实现定义**的：

| 平台 | `sizeof(wchar_t)` | `std::wstring` 里实际是 |
|---|---:|---|
| Windows（MSVC / MinGW） | 2 | UTF-16 码元 |
| Linux / macOS | 4 | UTF-32 码点 |

这就是 Origin 里 Windows 和 POSIX 要分开实现的原因：

- Windows 用 `MultiByteToWideChar` / `WideCharToMultiByte` 处理 UTF-16；
- POSIX 手写 UTF-8 ↔ UTF-32；
- 不能假设 `wstring` 一定是 UTF-16 或 UTF-32。

## 8. 对照 Origin 代码

### `is_valid_utf8`

```cpp
if (lead < 0x80U) { ... }              // ASCII，1 字节
else if ((lead & 0xE0U) == 0xC0U) ...  // 110xxxxx，2 字节
else if ((lead & 0xF0U) == 0xE0U) ...  // 1110xxxx，3 字节
else if ((lead & 0xF8U) == 0xF0U) ...  // 11110xxx，4 字节
else return false;                     // 孤立续字节或非法首字节
```

- `i + length > utf8.size()`：剩余字节不够，截断；
- `(continuation & 0xC0U) != 0x80U`：续字节不是 `10xxxxxx`；
- overlong：2 字节却小于 `0x80`、3 字节却小于 `0x800`、4 字节却小于 `0x10000`；
- 代理区：`0xD800..0xDFFF`；
- 上限：`0x10FFFF`（注意是 4 个 F，不是 `0x10FFF`）。

### `utf8_to_wide`

- Windows：`MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, ...)`，
  空输入清空 `out`，超过 `int` 上限返回失败；
- POSIX：按上面的规则解码成 UTF-32，再存进 `std::wstring`。

### `wide_to_utf8`

- Windows：`WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, ...)`，
  孤立代理会失败；
- POSIX：把每个 `wchar_t` 当 UTF-32 码点，检查范围后重新编码成 UTF-8。

两个函数都保证：失败时 `out` 不被修改；空输入返回成功并清空 `out`。

## 9. 和 Origin 路径编码的关系

Origin 对外承诺：路径参数和返回值都是 UTF-8 `std::string`。

Windows 上有两个容易踩的坑：

- `std::filesystem::path(std::string)` 会把窄字节按 **ACP**（当前代码页）解释，
  不是 UTF-8；非 ASCII 会乱码，转换失败还会抛异常；
- `path.string()` 也是转回 ACP，不是 UTF-8。

所以 Origin 用内部的 `utf8_to_path` / `path_to_utf8`：

- Windows 先 UTF-8 → UTF-16，再用原生 `wstring` 构造 `path`；
- 取回时用 `path.native()`（`wstring`）→ UTF-8。

不要用：

- `std::filesystem::u8path`（C++20 已废弃）；
- `path.u8string()` 直接当 `std::string`（返回 `std::u8string`，且可能抛异常）。

需要 `std::filesystem::path` 的实现必须先调用 `utf8_to_path`，不能把 UTF-8 `std::string` 直接传给 `std::filesystem::path` 构造函数。即使路径已经通过校验并保存为 UTF-8 字符串，传给 `std::filesystem::path` 或流打开接口前仍需要转换；例如 `FileWriter` 打开 `std::ofstream` 时使用转换后的原生路径。

POSIX 上路径本来就是字节串；Linux 文件名不保证是合法 UTF-8。Origin 的路径转换层
（`utf8_to_path` / `path_to_utf8`）现在选择严格校验：输入不是合法 UTF-8 就返回
`ERR_FILESYS_PATH_UTF8_INVALID`，输出无法编码成 UTF-8 就返回
`ERR_FILESYS_PATH_ENCODE_FAILED`。另外，NUL（`0x00`）是合法 UTF-8，但路径 API 通常
应单独拒绝，因为系统调用无法处理嵌入 NUL。

## 10. 速查表

```text
UTF-8:
  1 字节  0xxxxxxx
  2 字节  110xxxxx 10xxxxxx
  3 字节  1110xxxx 10xxxxxx 10xxxxxx
  4 字节  11110xxx 10xxxxxx 10xxxxxx 10xxxxxx

合法码点:  U+0000..U+10FFFF
代理区:    U+D800..U+DFFF（UTF-8 中非法）
overlong:  用比需要更长的字节数编码（C0 80 / E0 80 80 / F0 80 80 80）
Windows:   wchar_t 2 字节，wstring 是 UTF-16
Linux/macOS: wchar_t 4 字节，wstring 是 UTF-32
```

## 11. 小练习

判断下面的字节串是否合法，并说出对应字符或失败原因：

```text
1) 41
2) C3 A9
3) E4 B8 AD
4) F0 9F 98 80
5) F4 8F BF BF
6) 80
7) C0 80
8) E4 B8
9) ED A0 80
10) F4 90 80 80
```

答案：

1. 合法，`A`；
2. 合法，`é`；
3. 合法，`中`；
4. 合法，`😀`；
5. 合法，`U+10FFFF`；
6. 非法，孤立续字节；
7. 非法，overlong；
8. 非法，截断；
9. 非法，代理区；
10. 非法，超过 `U+10FFFF`。

## 12. 术语表

| 术语 | 含义 |
|---|---|
| 码点（code point） | Unicode 分配的编号，如 `U+4E2D` |
| 码元（code unit） | 编码的最小存储单元：UTF-8 8 位、UTF-16 16 位、UTF-32 32 位 |
| BMP | `U+0000..U+FFFF` 的基本多文种平面 |
| 代理对（surrogate pair） | UTF-16 用两个 16 位单元表示 BMP 外字符 |
| overlong | 用比必要更长的字节数编码同一个码点，非法 |
| BOM | 字节顺序标记；UTF-8 的 BOM 是 `EF BB BF`，可选 |
| ACP | Windows 当前活动代码页（Active Code Page） |
| 标量值（scalar value） | 除代理区外的合法 Unicode 码点 |

## 相关文档

- [文件系统](filesystem.md)：`origin::filesystem` 的路径约定和错误码；
- [错误码](system_error_code.md)：`ErrorCode` 与 `std::error_category`。
