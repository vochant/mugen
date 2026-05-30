# 日志辅助

本页说明日志消息函数、配置、缩进、颜色和输出行为。

## 日志输出辅助

日志模块由以下头文件提供：

```cpp
#include "gen-logger.h"
```

它用于在生成器和工作流代码中输出轻量诊断信息。消息可以写到 `stderr`、日志文件，或同时写到两者。终端颜色默认开启；如果需要纯文本输出，也可以关闭。

### 消息函数

```cpp
mesg("generated case %d", id);
mesgd("candidate value = %d", value);
warn("case %d uses a degenerate construction", id);
err("failed to generate case %d", id);
```

- `mesg(format, args...)` 输出普通消息。
- `mesgd(format, args...)` 输出调试消息；启用 `LOG_LESS` 时会被抑制。
- `warn(format, args...)` 输出带 `(warn)` 前缀的警告消息。
- `err(format, args...)` 输出带 `(error)` 前缀的错误消息，并以状态码 `1` 退出进程。

格式化由 `gen_format` 完成，采用 `std::snprintf` 风格的格式字符串。`std::string`、`const char*` 和 `char*` 可以直接作为参数传入；其中 `std::string` 会在格式化前自动转成 C 字符串。

```cpp
std::string name = "sample";
mesg("problem = %s, case = %d", name, id);
```

### 配置项

通过以下函数配置日志行为：

```cpp
logger_config(type, value);
```

支持的配置项如下：

```cpp
enum loggerconf_t {
    LOG_STDERR,
    LOG_FILE,
    LOG_COLOR,
    LOG_INDENT,
    LOG_QUIET,
    LOG_LESS,
    LOG_WIN32
};
```

常见配置示例：

```cpp
logger_config(LOG_STDERR, true);          // 启用 stderr 输出
logger_config(LOG_STDERR, false);         // 关闭 stderr 输出
logger_config(LOG_FILE, "generate.log"); // 额外写入纯文本日志文件
logger_config(LOG_FILE, _none);           // 关闭并停用日志文件
logger_config(LOG_COLOR, false);          // 关闭终端颜色
logger_config(LOG_INDENT, "    ");       // 每级缩进使用四个空格
logger_config(LOG_QUIET, true);           // 抑制所有日志输出
logger_config(LOG_LESS, true);            // 抑制调试消息
```

在 Windows 上，`LOG_WIN32` 可以把颜色输出切换为 Win32 控制台 API，而不是 ANSI 转义序列：

```cpp
logger_config(LOG_WIN32, true);
```

`LOG_WIN32` 只在 Windows 构建中可用。

### 缩进与颜色

使用 `incindent()` 和 `decindent()` 控制嵌套输出：

```cpp
mesg("start");
incindent();
mesg("case %d", id);
decindent();
mesg("done");
```

消息中可以嵌入颜色控制标记：

```cpp
mesg(PUSHC "\x1a" "highlighted text" POPC);
mesg(SETC "\x1e" "temporary color" RESETC);
```

这些标记含义如下：

- `RESETC`：恢复到当前颜色栈顶；若颜色栈为空，则恢复终端默认颜色。
- `SETC`：临时设置后续文本颜色。下一个字节保存颜色值。
- `PUSHC`：把颜色压入颜色栈并应用。下一个字节保存颜色值。
- `POPC`：弹出一个颜色，并恢复到之前的颜色。

颜色字节是一个紧凑的位掩码。高 4 位只约定为 `1`，因此常用预定义颜色通常落在 `0x10` 到 `0x1f` 范围内。低 4 位表示实际颜色和样式，从低位到高位依次为：

| 位 | 含义 |
| --- | --- |
| `0x01` | 蓝色分量 |
| `0x02` | 绿色分量 |
| `0x04` | 红色分量 |
| `0x08` | 高亮 / 亮色样式 |

例如，`0x1a` 表示开启绿色分量、高亮位和约定的高 4 位；`0x1e` 表示开启绿色分量、红色分量、高亮位和约定的高 4 位。

当关闭颜色或写入日志文件时，颜色标记会被剥离，因此文件日志保持纯文本。

### 输出行为

每条日志消息都会按当前缩进级别缩进，并自动追加一个换行。缩进只把 `\n` 视为换行分隔符；其他换行约定不会被特殊处理。

默认情况下，日志写到 `stderr`，启用颜色，不写日志文件，并使用两个空格作为一级缩进。`LOG_QUIET` 会抑制所有日志输出；`LOG_LESS` 只抑制 `mesgd` 调试消息。
