# Logging helpers

This page documents message functions, configuration, indentation, colors, and output behavior for logging helpers.

The logging module is provided by:

```cpp
#include "gen-logger.h"
```

It provides lightweight diagnostic output for generators and workflow code. Messages can be written to `stderr`, to a log file, or to both. Terminal color is enabled by default and can be disabled when plain output is preferred.

### Message functions

```cpp
mesg("generated case %d", id);
mesgd("candidate value = %d", value);
warn("case %d uses a degenerate construction", id);
err("failed to generate case %d", id);
```

- `mesg(format, args...)` writes a normal message.
- `mesgd(format, args...)` writes a debug message, and is suppressed when `LOG_LESS` is enabled.
- `warn(format, args...)` writes a warning message with the `(warn)` prefix.
- `err(format, args...)` writes an error message with the `(error)` prefix, then exits the process with status `1`.

Formatting is implemented by `gen_format`, which uses `std::snprintf`-style format strings. `std::string`, `const char*`, and `char*` arguments can be passed directly; `std::string` arguments are automatically converted to C strings before formatting.

```cpp
std::string name = "sample";
mesg("problem = %s, case = %d", name, id);
```

### Configuration

Configure logging with:

```cpp
logger_config(type, value);
```

The supported configuration keys are:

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

Common configuration examples:

```cpp
logger_config(LOG_STDERR, true);          // enable stderr output
logger_config(LOG_STDERR, false);         // disable stderr output
logger_config(LOG_FILE, "generate.log"); // additionally write plain logs to a file
logger_config(LOG_FILE, _none);           // close and disable the log file
logger_config(LOG_COLOR, false);          // disable terminal color
logger_config(LOG_INDENT, "    ");       // use four spaces per indentation level
logger_config(LOG_QUIET, true);           // suppress all logger output
logger_config(LOG_LESS, true);            // suppress debug messages
```

On Windows, `LOG_WIN32` switches color output to the Win32 console API instead of ANSI escape sequences:

```cpp
logger_config(LOG_WIN32, true);
```

`LOG_WIN32` is only available when mugen is built for Windows.

### Indentation and colors

Use `incindent()` and `decindent()` to control nested output:

```cpp
mesg("start");
incindent();
mesg("case %d", id);
decindent();
mesg("done");
```

Color control markers can be embedded in messages:

```cpp
mesg(PUSHC "\x1a" "highlighted text" POPC);
mesg(SETC "\x1e" "temporary color" RESETC);
```

The markers are:

- `RESETC` — reset to the current stacked color, or to the terminal default when the stack is empty.
- `SETC` — set a temporary color for following text. The next byte stores the color value.
- `PUSHC` — push a color onto the color stack and apply it. The next byte stores the color value.
- `POPC` — pop one color and restore the previous color.

The color byte is a compact bit mask. The high four bits are conventionally set to `1`, so ordinary predefined colors use values in the `0x10` to `0x1f` range. The low four bits describe the actual style, from low bit to high bit:

| Bit | Meaning |
| --- | --- |
| `0x01` | blue component |
| `0x02` | green component |
| `0x04` | red component |
| `0x08` | highlight / bright style |

For example, `0x1a` has green, highlight, and the conventional high bit group enabled; `0x1e` has green, red, highlight, and the conventional high bit group enabled.

When color is disabled or when writing to the log file, color markers are stripped, so file logs remain plain text.

### Output behavior

Each logged message is indented according to the current indentation level and receives a trailing newline. Indentation treats `\n` as the line separator; other newline conventions are not interpreted specially.

By default, logging writes to `stderr`, uses color, does not write a log file, and uses two spaces per indentation level. `LOG_QUIET` suppresses all logger output, while `LOG_LESS` only suppresses `mesgd` debug messages.
