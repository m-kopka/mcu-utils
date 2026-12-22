# MCU Utils

A collection of lightweight utility functions for embedded firmware development. The library provides reusable building blocks for common programming tasks, with a focus on memory operations, string handling, string formatting, and formatted output.

The project is designed to be platform-independent, dependency-free, and easy to integrate into existing firmware projects. Its implementation prioritizes a small footprint, predictable behavior, and efficient operation on resource-constrained microcontrollers.

The library can be shared across multiple projects as a Git submodule without introducing additional dependencies or requiring a dedicated build system.

## Features

- Platform-independent implementation with no external dependencies
- Memory fill, copy, compare, and search operations, including optimized 16-bit and 32-bit variants
- Standard memory functions (`memset`, `memcpy`, `memmove`, `memcmp`, `memchr`)
- String comparison, manipulation, and sanitization utilities
- String-to-number and number-to-string conversion for signed, unsigned, and hexadecimal values
- Lightweight formatted string output with integer, hexadecimal, octal, character, string, pointer, and custom fixed-point formatting
- Bounded string operations that prevent writes beyond the supplied buffer size
- Customizable output hooks for routing formatted output to UART, a debug interface, or another application-defined destination
- Weak memory-operation functions that can be overridden by application-specific implementations, such as DMA-based transfers
- Functions without internal state that can be called from different execution contexts, including interrupt handlers, where applicable

## What is it for?

MCU Utils is intended for embedded applications that need common utility functionality without depending on a large framework, a vendor-specific SDK, or a full-featured standard library implementation.

Firmware projects often require the same basic operations: copying data buffers, comparing memory regions, processing strings, converting numeric values, and formatting diagnostic messages. Implementing these functions separately in every project leads to duplicated code and inconsistent behavior.

MCU Utils collects this functionality into a reusable library that can be integrated into different firmware projects. The implementation is designed with embedded constraints in mind, including limited memory, predictable buffer handling, and efficient processing of aligned memory regions.

The library is particularly useful in bare-metal applications and small RTOS-based projects where keeping the software stack small and under direct control is important.

## Getting started

### 1. Add the repository

The recommended approach is to add the repository as a Git submodule:

```sh
git submodule add https://github.com/m-kopka/mcu-utils.git lib/mcu-utils
```

The library does not have to reside in a `lib` directory. You can choose any location that fits your project structure.

Alternatively, you can copy the required source files directly into your project.

### 2. Add the source files to your build

Include the required source files in your existing build system and add the library directory to the compiler's include paths.

No separate library build, installation process, or additional dependency management is required. The source files can be compiled as part of your application's normal build.

You can include only the functionality needed by your application, provided that any required internal dependencies are also included.

### 3. Include the required headers

The public API is divided into headers according to functionality:

| Header | Purpose |
|---|---|
| `utils_memory.h` | Memory fill, copy, comparison, and search operations |
| `utils_string.h` | String manipulation and numeric conversion |
| `utils_string_format.h` | Formatted string generation into buffers or output sinks |
| `utils_printf.h` | Formatted output through application-defined character and string hooks |

Include the relevant headers in your application or firmware modules and use the provided functions as needed.

## Memory operations

The memory utilities provide functions for filling, copying, comparing, and searching memory regions. They include standard memory-operation interfaces as well as additional functions designed for common embedded use cases.

The implementation processes aligned memory regions in larger blocks where possible, with byte-wise handling for remaining data. Specialized 16-bit and 32-bit variants are available when the application can guarantee the required alignment.

The `memory_fill...` and `memory_copy...` functions are weak symbols, allowing the application to provide alternative implementations when needed. For example, an application can replace them with DMA-based operations without changing the standard `memset()` and `memcpy()` implementations.

The functions operate on ordinary memory buffers, not peripheral registers. Access width and ordering are not guaranteed for memory-mapped hardware.

## String handling and conversion

The string utilities provide common operations for examining and modifying null-terminated strings, including comparison, copying, appending, reversal, case conversion, and removal of non-printable characters.

The conversion functions support decimal signed and unsigned 32-bit integers as well as unsigned hexadecimal values. They validate input strings and report conversion failures rather than silently accepting invalid input or values outside the supported range.

Functions that write to destination buffers accept an explicit size and avoid writing beyond that limit. They also report the length of the complete result, allowing the caller to detect truncation or determine the required buffer size.

These functions are intended for applications that need straightforward string processing without relying on a larger library implementation.

## String formatting and output

MCU Utils includes a lightweight formatting implementation designed for embedded applications.

The `string_format` API supports formatting into a bounded buffer or passing the resulting characters to an application-defined sink. The `printf` implementation builds on this API to provide formatted output without requiring a standard I/O subsystem.

The supported format specifiers cover common integer representations, characters, strings, pointers, and a custom `%m` conversion for displaying scaled integer values with a configurable number of decimal places.

Output is routed through application-defined `putc()` and `puts()` functions. This allows the same formatting implementation to be used with different output interfaces, such as UART, USB, a debug console, or a custom logging system.

For example, the application can implement the output hooks using its existing communication driver:

```c
void putc(char c) {
    uart_transmit_byte(c);
}

void puts(const char *str) {
    uart_transmit_string(str);
}
```

The function names `uart_transmit_byte()` and `uart_transmit_string()` are illustrative and must be provided by the application.

### Custom `%m` format specifier

The formatting implementation provides a custom `%m` specifier for displaying integer values divided by 1000. This is useful for formatting scaled physical quantities, such as millivolts as volts, without using floating-point arithmetic.

The number immediately following `%` specifies the number of decimal places, from 1 to 3. If omitted, the value is printed as an integer. Values are rounded to the nearest result, with ties rounded away from zero.

```c
printf("Voltage: %m V\n",  12345);
printf("Voltage: %1m V\n", 12345);
printf("Voltage: %2m V\n", 12345);
printf("Voltage: %3m V\n", 12345);
```

Output:

```text
Voltage: 12 V
Voltage: 12.3 V
Voltage: 12.35 V
Voltage: 12.345 V
```

Unlike standard `printf` formatting, the digits following `%` specify decimal places rather than field width. The standard `-` flag is not supported; use a negative dynamic width with `*` for left alignment. For example, `%*2m` with arguments `12345, 8` produces "`   12.35`".

The `%m` specifier is specific to MCU Utils and is not portable to standard library implementations of `printf`.

## Portability and dependencies

MCU Utils is designed to be independent of the underlying microcontroller and development environment.

The library does not require a particular MCU architecture, vendor SDK, hardware abstraction layer, or operating system. It can be used in bare-metal firmware as well as in RTOS-based applications, provided the target toolchain supports the required C language features and types.

The library has no external dependencies and does not require a package manager or a dedicated build system.

This makes it suitable for projects where keeping the software stack small, reusable, and under direct control is important.

## Integration notes

- The string functions expect valid pointers to null-terminated strings unless their documentation explicitly states otherwise.
- Buffer-writing functions accept a destination size and avoid writing beyond the specified limit.
- The 16-bit and 32-bit memory-operation variants require pointers aligned to their respective element sizes. Misaligned accesses can cause a HardFault on Cortex-M0/M0+.
- The standard memory functions provided by the library always use their own CPU implementations. Overriding the weak `memory_fill...` or `memory_copy...` functions does not change the behavior of the standard functions.
- The formatting implementation does not support 64-bit integer conversions. The `ll` length modifier is handled explicitly as documented in `utils_string_format.h`.
- The `printf()` implementation requires the application to provide the `putc()` output hook. The application can also provide a more efficient `puts()` implementation.
- Memory operations are intended for ordinary memory buffers, not peripheral registers. They do not guarantee hardware-specific access widths or semantics.

## API reference

The public headers contain the function declarations, supported format specifiers, parameter requirements, return values, and additional implementation notes.

Refer to the corresponding header files for the complete API documentation.

## License

See the [LICENSE](LICENSE) file for licensing terms.
