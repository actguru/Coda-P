# Coda-P
Coda-C Property List Library

[![tests](https://github.com/actguru/Coda-P/actions/workflows/test.yml/badge.svg)](https://github.com/actguru/Coda-P/actions/workflows/test.yml)

## ⭐️ The Coda-C Property List Library ⭐️

Load a property list, JSON, YAML, TOML or INI file, and get the same Coda-C objects from each: dictionaries, arrays, strings, numbers, dates and data.
Change them in plain C, and save them in any format but INI.

```c
#include <coda-p.h>

int main() {
	cleanO Obj app=CodaAny_Load("app.yaml",0);                /* finds the format of the file */
	if (!app) { fprintf(stderr,"%s\n",OError()); return 1; }

	PList_takePath(app,"/servers/0/port",Huge_Value(8080));   /* set a value by its path */
	Array_take(PList_getPath(app,"/hosts"),Char_Value("new.example.com"));

	if (!CodaP_save("app.plist",app,PLIST_Apple))             /* save it as Apple XML */
		{ fprintf(stderr,"%s\n",OError()); return 1; }
	}                                                         /* everything is freed here */
```

## 🔵 Features:

**Formats**

| Format | Load | Save |
|---|---|---|
| Apple property lists, XML and binary | yes | yes |
| JSON | yes, and JSON5 | yes |
| YAML, with custom tags and files of several documents | yes | yes |
| TOML | yes | yes |
| NeXTSTEP (OpenStep) text, and `.strings` files | yes | yes |
| Coda-C XML ('codalist'), which keeps any C string byte for byte | yes | yes |
| INI | yes | no |
| C source: a function that makes the property list | no | yes |

**Working with the data**

* The objects are ordinary Coda-C objects, retain counted, and work in the rest of your program too
* Read, set and remove items by a path such as `/servers/0/port`
* Numbers are read and written the same way in every locale
* `coda-list`, a command line tool to view, change and convert files of every format

**Strict when you need it**

* One 64-bit flags word selects the formats to allow and narrows the parsing (`PLIST_Strict`, `PLIST_NoTrailing`, ...)
* Safe for untrusted input: size, depth and node limits, strict UTF-8 (except in Coda-C XML, which takes any byte), and bounds-checked binary plists
* A test suite with a mutation fuzzer, run on macOS, Linux and Windows
* A [reference manual](docs/REFERENCE.md), and man pages

New in 4.5: paths, YAML custom tags and several documents, saving `.strings` files, and INI values of several lines. See the [changelog](CHANGELOG.md).

## 🟤 Requirements

* gcc/clang, compiled with `-std=gnu17` (the GNU dialect of C17; the Makefile sets it)
* Coda-C [Library](https://github.com/actguru/Coda-C), version 4.4 or later. Use 4.5 for files you did not write: it resists keys made to collide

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

1. XML attributes like aaa in ( \<true aaa="x" /\> ) are not allowed.
2. Set is serialized to Array for Apple XML.
3. \<null\> is encoded as { CF$Null : true } for Apple XML.
4. Coda-C XML keeps any C string, UTF-8 or not, in values and in dictionary keys.  Apple XML refuses text that is not UTF-8.
5. Coda-C XML is written without the \<?xml ... encoding="UTF-8"?\> line since 4.3.  Files that have it still load.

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

## 🟠 Release notes YAML, TOML, NeXTSTEP, INI and C source:

1. `CodaAny_Load` finds the format of any file.  `CodaP_Load` still knows only XML, JSON and binary.
2. The top of a TOML file must be a dictionary.
3. NeXTSTEP text has only strings, data, arrays and dictionaries: numbers, dates and booleans are saved as text and load as strings.
4. An escaped NUL, such as "\\0", is refused.  A U+10FFFF is an ordinary character here; only JSON uses it for a NUL.
5. Comments, and YAML anchors, are not kept.
6. C source can only be saved, and INI only loaded.
7. INI is never detected.  Use `INI_Load`, or `PLIST_INI` with `CodaAny_Load`.
8. A YAML value with a custom tag, such as `!Ref B`, loads as a `Keyword`.  Apple XML, binary, JSON, TOML and NeXTSTEP can not save one.
9. Only the first document of a YAML file is loaded, unless `YAML_AllDocs` is set.

See [docs/FORMATS.md](docs/FORMATS.md).

## 🟠 Limits:

1. Files, and output that is written, are limited to 16 MiB.
2. Containers can nest 99 levels deep.
3. Writers and the binary loader stop at 1,048,576 nodes.
4. Unknown flag bits are an error, and flags are `uhuge` (unsigned 64-bit) since 4.1.

See [docs/LIMITS.md](docs/LIMITS.md) before loading files that you did not write.

# coda-list

### ⭐️ The "coda-list" Property List Utility ⭐️

This program slices and dices files of every format the library knows.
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
2. In a path, write a slash inside a key as `\/` and a backslash as `\\`, and put the path in single quotes: `coda-list app.json '+/a\/b=int:1'`.
3. Use 'man coda-list' for the online manual.
