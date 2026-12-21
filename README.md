# Coda-P
Coda-C Property List Library

## ⭐️ The Coda-C Property List Library ⭐️

This library provides a classed system of objects that model the Apple Property List or 'plist'.
A plist is any one of the supported objects where containers reference
supported objects, but is most often a Dictionary.
Plists are easy to create and modify programmatically, and even easier to save and load from disk.

## 🔵 Features:

* Supports XML serialization in 'plist' or 'codalist' formats
* Supports JSON, and allows JSON5 input
* Supports Binary Property List serialization
* Native C object types.
* Retain counted objects simplify changes to plists
* A pure C source and API for increased portability
* One 64-bit flags word selects the formats to allow and narrows the parsing (`PLIST_Strict`, `PLIST_NoTrailing`, ...)
* Safe for untrusted input: size, depth and node limits, strict UTF-8, and bounds-checked binary plists
* A test suite with a mutation fuzzer, a [reference manual](docs/REFERENCE.md), and man pages

## 🟤 Requirements

* gcc/clang, compiled with `-std=gnu17` (the GNU dialect of C17; the Makefile sets it)
* Coda-C [Library](https://github.com/actguru/Coda-C)

## 🟢 Building

You need a modern C compiler.  Testing has been done for 64-bit Apple and Linux systems with gcc/clang.
A Makefile is provided to install the dynamic library, headers, and 'coda-list' in /usr/local or /usr for Linux.
Note:  For Linux, "sudo ldconfig" should be run after "sudo make install".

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
opt-in functions that need `CODA_C_RAW` defined before `coda-p.h` is included.

## 🟣 Links

* Documentation:  [docs/](docs/README.md): [Quick start](docs/QUICKSTART.md), [API](docs/API.md), [Flags](docs/FLAGS.md), [Formats](docs/FORMATS.md), [Limits](docs/LIMITS.md), [Reference](docs/REFERENCE.md)
* Changes:  [CHANGELOG.md](CHANGELOG.md)
* Homepage:  [Coda-C](https://coda-c.com/)

## 🟠 Release notes XML:

1. "\<key/\>" is not allowed for blank dictionary keys.
2. XML attributes like aaa in ( \<true aaa="x" /\> ) are not allowed.
3. Set is serialized to Array for Apple XML.
4. \<null\> is encoded as { CF$Null : true }.

## 🟠 Release notes JSON:

1. Single leaf plists must "quote" the string.
2. \<data\> is encoded as { CF$Data : "BASE64 data..." }.
3. \<uid\> is encoded as { CF$UID : ival }.
4. \<date\> is encoded as { CF$Date : "YYYY-MM-DDThh:mm:ssZ" }.
5. Special encodings may be disabled.
6. \\u0000 is mapped to 0x10FFFF inside the library, so a literal U+10FFFF in JSON text is refused.
   (XML and binary plists still accept a U+10FFFF, which a save as JSON writes as \\u0000.)
7. Integers run from -(2^64-1) to 2^64-1.  A larger integer is refused, not rounded.
8. Invalid UTF-8 is refused, including overlong forms, surrogates, and values above U+10FFFF.

## 🟠 Limits:

1. Files, and output that is written, are limited to 16 MiB.
2. Containers can nest 99 levels deep.
3. Writers stop at 1,048,576 nodes.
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
