# Coda-P
Coda-C Property List Library

[![tests](https://github.com/actguru/Coda-P/actions/workflows/test.yml/badge.svg)](https://github.com/actguru/Coda-P/actions/workflows/test.yml)

## ⭐️ The Coda-C Property List Library ⭐️

This library provides a classed system of objects that model the Apple Property List or 'plist'.
A plist is any one of the supported objects where containers reference
supported objects, but is most often a Dictionary.
Plists are easy to create and modify programmatically, and even easier to save and load from disk.

## 🔵 Features:

* Supports XML serialization in 'plist' or 'codalist' formats
* Coda-C XML ('codalist') saves and reloads any C string exactly, byte for byte; the other formats hold only UTF-8 text
* Supports JSON, and allows JSON5 input
* Supports Binary Property List serialization
* Supports YAML, TOML and NeXTSTEP (OpenStep) text, as Xcode writes it
* Reads INI files, with every value a string or with numbers and booleans converted (`INI_Typed`)
* Writes a property list as C source: a function that makes it
* Numbers are read and written the same way in every locale
* Native C object types.
* Retain counted objects simplify changes to plists
* A pure C source and API for increased portability
* One 64-bit flags word selects the formats to allow and narrows the parsing (`PLIST_Strict`, `PLIST_NoTrailing`, ...)
* Safe for untrusted input: size, depth and node limits, strict UTF-8 (except in Coda-C XML, which takes any byte), and bounds-checked binary plists
* A test suite with a mutation fuzzer, a [reference manual](docs/REFERENCE.md), and man pages

## 🟤 Requirements

* gcc/clang, compiled with `-std=gnu17` (the GNU dialect of C17; the Makefile sets it)
* Coda-C [Library](https://github.com/actguru/Coda-C), version 4.4 or later

## 🟢 Building

You need a modern C compiler.  Testing has been done for 64-bit Apple and Linux systems with gcc/clang.
A Makefile is provided to install the dynamic library, headers, and 'coda-list' in /usr/local or /usr for Linux.
Note:  For Linux, "sudo ldconfig" should be run after "sudo make install".

Windows support is experimental, and Coda-P needs Windows 10 or later.  There is nothing to install: put `coda-c.c`, `coda-c.h`, `coda-p.c` and `coda-p.h` next to
your program and compile them together with MinGW-w64 gcc or clang:

    gcc -std=gnu17 -I. prog.c coda-c.c coda-p.c -o prog.exe

The compiler must use the current Windows C runtime, UCRT.  A MinGW-w64 compiler for the older `msvcrt.dll`
stops with an error; in MSYS2, use the UCRT64 environment, not MINGW64.  Microsoft's `cl` compiler does not have the GNU C extensions Coda-C needs.
`make install` is for macOS and Linux.  The tests also run on Windows, in an [MSYS2](https://www.msys2.org) UCRT64 shell.
File names, and the arguments of `coda-list`, are in the code page of the system on Windows, which is mostly not UTF-8.
So put text with other than ASCII letters in a file, not on the command line of `coda-list`.

The tests need a copy of the Coda-C **source** (`coda-c.c` and `coda-c.h`), not just the installed library, because they compile
it together with `coda-p.c` using the sanitizers.  Point `CODAC` at that folder (the default is `../../Coda-C`) and run `make` in the `test` folder:

    cd test
    make CODAC=../../Coda-C      # all test programs, then 20 seconds of fuzzing
    make quick                   # no fuzzing
    make fuzz FUZZ=300           # fuzz for 5 minutes

Each program prints one ` PASS ` or ` FAIL ` line, and the run ends with ` ALL TESTS PASSED `.
The tests build with AddressSanitizer and UBSan.  See [test/README.md](test/README.md).

The man pages are generated from `coda-p.h` and `man/entries.txt`.  In the `man` folder, `make man` rebuilds them,
`make check` verifies they are current, and `make install` installs them.  `make man-raw` builds the pages for the
opt-in functions that need `CODA_C_RAW` defined as 1 before `coda-p.h` is included.

## 🟣 Links

* Documentation:  [docs/](docs/README.md): [Quick start](docs/QUICKSTART.md), [API](docs/API.md), [Flags](docs/FLAGS.md), [Formats](docs/FORMATS.md), [Limits](docs/LIMITS.md), [Reference](docs/REFERENCE.md)
* Changes:  [CHANGELOG.md](CHANGELOG.md)
* Homepage:  [Coda-C](https://coda-c.com/)

## 🟠 Release notes XML:

1. "\<key/\>" is not allowed for blank dictionary keys.
2. XML attributes like aaa in ( \<true aaa="x" /\> ) are not allowed.
3. Set is serialized to Array for Apple XML.
4. \<null\> is encoded as { CF$Null : true } for Apple XML.
5. Coda-C XML keeps any C string, UTF-8 or not, in values and in dictionary keys.  Apple XML refuses text that is not UTF-8.
6. Coda-C XML is written without the \<?xml ... encoding="UTF-8"?\> line since 4.3.  Files that have it still load.

## 🟠 Release notes JSON:

1. Single leaf plists must "quote" the string.
2. \<data\> is encoded as { CF$Data : "BASE64 data..." }.
3. \<uid\> is encoded as { CF$UID : ival }.
4. \<date\> is encoded as { CF$Date : "YYYY-MM-DDThh:mm:ssZ" }.
5. Special encodings may be disabled.
6. \\u0000 is mapped to 0x10FFFF inside the library, so a literal U+10FFFF in JSON text is refused.
   (XML and binary plists still accept a U+10FFFF, which a save as JSON writes as \\u0000.)
7. Decimal integers run from -(2^64-1) to 2^64-1.  A larger one is refused, not rounded.  Binary property lists can hold 128-bit integers, and the larger ones are written to text formats in hexadecimal.
8. Invalid UTF-8 is refused, including overlong forms, surrogates, and values above U+10FFFF.

## 🟠 Release notes YAML, TOML, NeXTSTEP and C source (new in 4.3):

1. `CodaAny_Load` finds the format of any file.  `CodaP_Load` still knows only XML, JSON and binary.
2. The top of a TOML file must be a dictionary.
3. NeXTSTEP text has only strings, data, arrays and dictionaries: numbers, dates and booleans are saved as text and load as strings.
4. An escaped NUL, such as "\\0", is refused.  A U+10FFFF is an ordinary character here; only JSON uses it for a NUL.
5. Comments, and YAML anchors, are not kept.
6. C source can only be saved, and INI (new in 4.4) only loaded.
7. INI is never detected.  Use `INI_Load`, or `PLIST_INI` with `CodaAny_Load`.

See [docs/FORMATS.md](docs/FORMATS.md).

## 🟠 Limits:

1. Files, and output that is written, are limited to 16 MiB.
2. Containers can nest 99 levels deep.
3. Writers and the binary loader stop at 1,048,576 nodes.
4. Unknown flag bits are an error, and flags are `uhuge` (unsigned 64-bit) since 4.1.

See [docs/LIMITS.md](docs/LIMITS.md) before loading files that you did not write.

# coda-list

### ⭐️ The "coda-list" Property List Utility ⭐️

This program slices and dices plists of various formats.
Each argument to this program is an instruction for inspecting, loading, saving, or altering plists, etc.

### 🔵 Features:

* Create specific new objects or add JSON branches
* Combine and prune plists
* BASE-64 data extraction and file insertions
* Easily convert formats 
* A pure C source for increased portability

### 🟢 Building

This program is built as a command line tool while making the PList library.

### 🟠 Release notes:

1. Single leaf \<data\> plist save as raw data.
2. Use 'man coda-list' for the online manual.
