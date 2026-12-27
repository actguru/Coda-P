
# 🔱 Changes Logged Here 🔱

============================================================

## 4.4 (2026-12-27) CURRENT VERSION

### 🔴 Dictionary keys are no longer sorted by default

- **Every format now writes dictionary keys in the order they were added.** For a loaded file that is the order in the file, so loading and saving no longer moves keys around. Before 4.4 keys were sorted unless `PLIST_UnsortedDict` was set
- **If your code relies on sorted output, add `PLIST_SortKeys`** (new, bit 20), for example where saved files are compared byte by byte. The compiler cannot warn about this. The data is the same; only the order of the keys differs
- `PLIST_UnsortedDict` is deprecated and does nothing. Code that uses it still compiles, and programs built with an older version still work. If both flags are set, the keys are sorted
- `PLIST_ITUNES` no longer includes `PLIST_UnsortedDict`. Its output is the same
- TOML still writes the plain values of a table before the tables in it
- `coda-list`: `-sorted` sorts the keys, in files and in every display, and `+sorted` turns that off. **`-unsorted` and `+unsorted` are removed**, so a script that uses them stops with "unknown argument": delete them there. The displays, which were always sorted, now show the plist's own order

### 🔴 strtod and strtof give a deprecation warning

- **Every program that includes `coda-p.h` now gets a warning where it calls `strtod` or `strtof`**, because they follow the program's locale. Before 4.4 only code that defined `CODA_C_RAW` as 1 did. Define `CODA_C_RAW` as 2 to turn the warning off
- `CODA_C_RAW` is now made of bits: 1 declares the helpers, such as `coda_strtod`, and 2 turns the warning off. **Code that defines it as 2 to get the helpers without the warning must now use 3**

### 🟢 INI files

- New `INI_FromBlock` and `INI_Load` load INI files. There is no writer, because INI has no standard. Saving with `PLIST_INI` is an error
- **Every value is a string.** With the new flag `INI_Typed` (bit 45) a value that is plainly a number, `true` or `false` becomes a `Huge`, `Real` or `Bool`. `01234`, `yes` and values in quotes stay strings
- `CodaAny_Load` never guesses INI, because most INI files look like TOML. It reads INI when the new `PLIST_INI` (bit 8) is the only format flag
- `coda-list` loads a file whose name ends in `.ini` as INI, or any file after `-ini`. `-typed` converts numbers and booleans. **A `.ini` file with other contents, such as TOML, now needs `+ini` before it**
- [docs/FORMATS.md](docs/FORMATS.md#ini) has the rules

### 🟢 coda-list shows JSON

- `coda-list` displays JSON at the end by default, with long items cut: strings after 60 characters, data after 20 base64 characters, arrays after 10 items, dictionaries after 50 keys, and nesting after 10 levels. The cut place says how much is missing, as in `[1, 2, 3, ... 9997 more]`
- **Scripts that read the old default output will see a change.** `-dl` displays the old list, with types such as `<huge>` and `<real>`
- Cut output does not load, so `coda-list a.plist > b.json` can't lose data without an error later. If nothing is cut the output is JSON that loads again. What JSON can't hold is shown in `<>`, such as `<Float 1.5>`, and does not load either
- `-l:20` shows 20 items of each array, and `-l:0` cuts nothing. `-p:N`, the number of levels, is now in the help
- `-dj` is as before: all of the plist as JSON, never cut

### 🟢 Crashes and memory

- The XML loader no longer crashes on a bad escape, such as `&bad;`, in a string or key of over 4,096 bytes. The error message read past a buffer; for shorter strings it could show stray bytes
- Saving stops as soon as the output passes 16 MiB. All of it was built in memory first, so a 1 MB binary plist could use up all memory and end the program
- A `FileMem` holds at most 16 MiB. A write past that fails with "output is over the limit", and `FileMem_ToData` then returns an error, not the part that fits
- The JSON and XML loaders stop at 1,048,576 nodes, as the other loaders do. A 16 MB JSON file could take 2.5 GB of memory
- Loading deeply nested XML dictionaries needs much less stack: it took 4 KB more for each level, which could crash a thread with a small stack
- `CodaP_FromBlock` with a `NULL` block is an error. It crashed
- The docs say that a thread should call `OErrorSet(NULL)` before it ends, which frees its last error

### 🟢 Data and loading

- Whatever nesting a format can save, it can load again. Binary could save one level more than it loads, and so could JSON with an empty container at the deepest level
- A dictionary such as `{ "CF$Date" : "tomorrow" }` or `{ "CF$Data" : "hello!" }`, whose text is not a date or base64, loads as an ordinary dictionary from JSON, YAML, TOML and NeXTSTEP text. It could be saved, but then the whole file failed to load
- An `<integer>` in XML needs a digit after its sign. `+ -5` loaded as 18446744073709551611, and `-` followed by a space as 0. White space between the sign and the digits is still allowed, as in Apple's loader
- -9223372036854775808 loads from text as one 64-bit `Huge`, and is 8 bytes in a binary plist. It was a 128-bit one
- The `CodaAny_` loaders and `CodaAny_Detect` find YAML when the first key has an apostrophe, as in `don't: 1`
- `{ CF$Null : false }` in XML loads as a dictionary. It loaded as null
- The XML loader takes any valid `<?xml ...?>` line for version 1.0 in UTF-8: with single quotes, extra white space, no encoding, or `standalone`. `UTF-8` can be in any case, but `standalone` must be lowercase `yes` or `no`

### 🟢 Examples

- Nine new programs in `examples/`: `build`, `convert`, `csource`, `datesdata`, `formats`, `inmemory`, `launches`, `settings` and `walk`. [docs/QUICKSTART.md](docs/QUICKSTART.md#examples) lists them

### 🟢 Windows

- **Coda-P needs Windows 10 or later**, and a compiler that uses the current Windows C runtime, UCRT. With the older `msvcrt.dll`, `coda-p.c` stops with an `#error`; it did not link there before
- Every NaN `Real` is saved in XML as `nan` or `-nan`, as on Linux. Some, such as the result of `0.0/0.0`, were saved as `-nan(ind)`, which did not load again
- Saving to a `FILE *` that can't be written returns `NULL`. On Windows `fprintf` can report success then, so a failed save in any format but binary could look fine
- `coda-list` reads `<stdin>` and writes `<stdout>` unchanged. Windows turned each line feed into two bytes, which damaged a binary plist
- `CSource_funName` takes `\` and `:` in a path as it does `/`
- `coda-list` takes a path with a drive letter as a value too, as in `+/key=C:/dir/a.plist:/ref`. Only a path that starts with `.` or `/` worked there
- The tests run there, in an MSYS2 UCRT64 shell, and on GitHub

### 🟢 Speed, small fixes and docs

- `BINARY_MaxComp` is fast with many different values: 80,000 reals take 0.1 seconds. They took 8, and twice as many took four times as long
- `PLIST_Amp38` also applies to dictionary keys, so every `&` is written as `&#38;`
- The XML and binary writers refuse a `NULL` object with "Void container?", as the other writers do. They wrote a null, and then returned `NULL` with no message
- Every error of the JSON loader about the text has a line number, except the one for a NUL byte, which has its offset
- `coda-list -v` says so when `+/key=null` adds nothing to a dictionary, and the help points to `jsonnull`. Its help says what `-strict` does. Setting the item of a keyword no longer leaks it
- The docs say what happens when memory runs out, and which `CF$` dictionaries XML converts with `PLIST_Strict`

============================================================

## 4.3 (2026-12-25)
 
### 🟢 YAML, TOML, NeXTSTEP, C source

- YAML: new `Yaml_FromBlock`, `Yaml_Load`, `Yaml_toStream` and `Yaml_save`. Loads YAML 1.2 with anchors, aliases and `<<` merges
- TOML: new `Toml_FromBlock`, `Toml_Load`, `Toml_toStream` and `Toml_save`. Loads TOML 1.1, or 1.0 with `PLIST_Strict`
- NeXTSTEP (OpenStep) text: new `NextStep_FromBlock`, `NextStep_Load`, `NextStep_toStream` and `NextStep_save`. Writes what Xcode writes, and loads `.strings` files too. Every word loads as a string
- C source, save only: new `CSource_toStream` and `CSource_save` write a C function that makes the property list, and `CSource_funName` makes its name from a file name
- New `CodaAny_Load`, `CodaAny_FromBlock`, `CodaAny_toStream` and `CodaAny_save` handle every format, and `CodaAny_Detect` tells which one a text is. The `CodaP_` functions still handle XML, JSON and binary only
- New flags `PLIST_Yaml`, `PLIST_Toml`, `PLIST_NextStep` and `PLIST_CSource` (bits 4 to 7, which were reserved)
- `coda-list` loads all formats. `-ey`, `-et`, `-ex` and `-es` save as YAML, TOML, NeXTSTEP text and C source, `-es:NAME` names the C function, and `-dy`, `-dt`, `-dx` and `-ds` display them. `-t` tests all formats
- Coda-C XML is written without the `<?xml version="1.0" encoding="UTF-8"?>` line, which was wrong there: Coda-C XML keeps any C string, UTF-8 or not. Files with the line still load. Apple XML still has it
- The docs say that Coda-C XML is the one format that saves and reloads any C string exactly, in values and in keys. New tests in `t_xml.c`
- The JSON loader refuses `{"a":,}` and `{"a"::}`. They loaded as the strings `,` and `:`, also with `PLIST_Strict`
- The JSON loader refuses invalid UTF-8 in a string without quotes. It loaded, and could not be saved
- `<null/>` after `<keyword>` in Coda-C XML loads as a null. It loaded as the string `<null>`
- The binary loader refuses a string or key with a NUL inside. It was cut short there, so two keys could become one and an entry was lost. NULs at the end are still dropped
- The binary loader refuses an ASCII string that is not valid UTF-8. It loaded, and could not be saved as JSON
- A dictionary key may be as long as any other string. XML could save a key of over 4,096 characters that it could not load again, less with many `&`, `<` or `>`, and XML and JSON could not save one of over about 8,190
- Bad base64 in `Data` is a load error in every format. Bad characters were skipped, so damaged data loaded as something else. `Data_base64decode` still skips them
- The JSON loader takes any number of comments in a row. About 100 failed with "too many levels"
- The XML loader takes `encoding="utf-8"` in lowercase
- The XML loader refuses white space in the wrong place in a tag, such as `<tr ue/>`, `< true/>` and `</ dict>`. It was skipped. `<true />` and `</dict >` still load
- The XML loader refuses a root tag that only starts with `plist`, such as `<plistfoo>`, and an empty `<plist/>` with a value after it. `<codalist >` loads
- With `PLIST_Strict` the XML loader refuses duplicate keys, as the YAML and NeXTSTEP loaders do. Without it the last one wins, as before
- A hex integer with the top bit set, such as `0xFFFFFFFFFFFFFFFF` in JSON5 or XML, loads as the positive number. It loaded as -1
- The 128-bit binary integer -2^64 is written to XML, JSON and YAML as `0xFFFFFFFFFFFFFFFF0000000000000000`. It was written as `-0`, and loaded as 0. The docs now say how integers wider than 64 bits load and save
- Makefile: the macOS `install_name` no longer includes `DESTDIR`, and changes to `coda-p.h` or `coda-list.c` cause a rebuild
- `make uninstall` in `man/` removes the installed pages. It removed nothing
- The JSON loader takes `-Infinity`, `+Infinity`, `-NaN` and `+NaN` as strings, as it does `Infinity` and `NaN`. They were an error
- The JSON loader reads the JSON5 escapes `\x41`, `\v` and `\0`, and joins lines at a `\` before a line end. They loaded as `x41`, `v`, `0` and a line feed. `\x` without two hex digits, and `\0` before a digit, are errors
- The JSON loader skips JSON5's Unicode white space, such as a no-break space. It became part of a string, so `true` with one after it loaded as a string
- The JSON loader takes the rest of JSON5's numbers, names and white space: `-0x10`, `\u0061` in a name without quotes, vertical tab and form feed. They were an error
- The JSON loader takes `true`, `false` and `null` as keys without quotes: `{true:1}` has the key `"true"`. It was an error
- Windows, experimental: `coda-p.c` compiles there with MinGW-w64 gcc or clang. Its own date functions replace `timegm` and `gmtime_s` on Windows only, because those are missing or stop at the years 1970 and 3000. See the README
- New tests `t_yaml.c`, `t_toml.c`, `t_nextstep.c`, `t_csource.c` and `t_detect.c`. The fuzzer and `t_threads.c` cover the new formats

============================================================

## 4.2 (2026-12-24)
 
### 🟢 Locale, threads, limits, write errors

- Needs Coda-C 4.4 (`Dictionary_AllKeysC`, `Char_Fmax`)
- Numbers no longer follow the program's locale: loading and saving always use `.` as the decimal point. Under a comma locale such as `de_DE`,
  3.25 was saved as `3,25`, and `3.25` in a file failed to load. A `setlocale()` in another thread has no effect either
- New `coda_strtod`, `coda_strtof`, `coda_strtoull` and `coda_snprintf` (declared inside `#if CODA_C_RAW`) work as the C functions do, but always in the C locale
- `cs_toReal` uses `coda_strtod`, so it no longer follows the program's locale
- `strtod` and `strtof` are marked deprecated when `CODA_C_RAW` is 1. Define `CODA_C_RAW` as 2 to turn that off
- The first XML load is now safe in several threads at once. A shared table of tags was filled on first use, and another thread could see it half filled
- The binary loader stops at 1,048,576 nodes and at 256 MiB of strings and data. A small file with nested shared containers could ask for billions of objects
- The binary writer stops at 1,048,576 nodes, as the XML and JSON writers do
- The binary loader refuses a dictionary key that is not a string, also when that object was already loaded elsewhere in the file
- Saving a string with many control characters as JSON no longer ends the program when the escaped text is too long for one object: it is an error.
  The length is now counted exactly for the flags in use, so some long strings that were refused can be saved
- Saving a dictionary with too many keys for one object is an error, and no longer ends the program
- `Char_Split` no longer cuts a piece at 4,095 characters
- The XML and JSON writers return `NULL` when the stream reports a failed write. They used to ignore it
- `coda-list` reports a failed write, such as a full disk, and exits with an error
- New `$FALLTHRU` and `$FORMAT34` macros in `coda-p.h`
- New tests for numbers, limits, dictionary keys, JSON strings, write errors and threads (`t_threads.c`). The locale tests are skipped if no comma-decimal locale is installed

============================================================

## 4.1 (2026-12-19)
 
### 🟢 Unsigned flags, fixes, tests

- Flags are now unsigned: every `flags` parameter is `uhuge` (`unsigned long long`) and the flag enumerators use `ULL` constants.
  Callers that pass `huge` or `long long` still compile. Bit 63 stays reserved, and a set sign bit is still rejected as a bad flag
- `PList_chunk_set(n)`, `PList_chunk(f)`, `PList_formats(f)` and `PList_hasReserved(f)` work on `uhuge`
- `PLIST_Chunk(n)` is renamed `PList_chunk_set(n)`, to pair with `PList_chunk(f)`. The two old names differed only in case, which cannot be told apart on macOS or Windows file systems (man pages overwrote each other). Replace `PLIST_Chunk(` with `PList_chunk_set(`
- `Json_data2os` reads the chunk width with `PList_chunk(flags)`
- A top-level `<null/>` or `{CF$Null:true}` in XML now loads as null instead of returning the loader's internal marker
- Fixed a call to `cs_blockCmp` with a null pointer in the binary writer's duplicate search (`Unique_obj`), found by the fuzzer
- `uhuge` is defined in `coda-p.h`
- `PLIST_MAX_NODES`, `PLIST_MAX_SHARE`, `MAX_PLEVEL` and `UTF8max` moved from `coda-p.h` into `coda-p.c`; they are no longer public
- The `cc_*`, `cs_*`, `uc_*`/`u2_*`/`u4_*` and `file_size`/`file_time`/`file_typeCode` helpers (and their macros) are declared in `coda-p.h` only inside `#if CODA_C_RAW`;
  `Data_base64s` is no longer declared. `Array_sort`, `Char_Split`, `defer_call`, `file_Folder` and `file_getCs` stay public
- UTF-8 is validated strictly (`uc_scan`): overlong forms, surrogates, values above U+10FFFF, `C0`, `C1` and `F5`..`FF` are faults, so JSON, XML and binary
  loaders refuse them. Before, only `F8`..`FF`, stray continuation bytes and truncated sequences were refused
- `uN_Convert` (and so `uc_ToU2`, `uc_ToU4`, `u2_ToUc`, `u2_ToU4`, `u4_ToUc`, `u4_ToU2`) counts every ill-formed sequence, unpaired surrogate and
  out-of-range UTF-32 value once in `faults` and writes U+FFFD, so its output is always well-formed. UTF-32 values were not checked and wrapped at 21 bits
- XML numeric character references accept digits only, at most 8, from 1 to 0x10FFFF, and not a surrogate. `&#4294967361;` used to load as `A`
- The JSON loader refuses U+10FFFF in a string or key (raw bytes or `\udbff\udfff`), because the library carries an embedded NUL as U+10FFFF and the two could not be told apart.
  XML and binary plists still accept a real U+10FFFF. It is saved to XML and binary as U+10FFFF, but a save as JSON writes it as `\u0000` (pinned in `t_utf8.c`)
- `coda-p.h` includes `<stdarg.h>` and `<stddef.h>` first
- OS tests use the compiler's `__linux__` and `__APPLE__` instead of `LINUX` and `APPLE`
- New `test/` folder: `make` builds and runs eight test programs and a mutation fuzzer under AddressSanitizer and UBSan
  (flags, JSON, XML, binary plist, round trips, limits, base64/FileMem/files, UTF-8/16/32). See `test/README.md`.
  Each program ends with a ` PASS ` or ` FAIL ` line (colored on a terminal; `NO_COLOR=1` turns it off), `make` ends with ` ALL TESTS PASSED ` or ` TESTS FAILED `,
  and compiles print one short line (`make V=1` shows the commands)
- New `docs/` (Markdown guides and `REFERENCE.md`), `man/` (generator, `entries.txt`, and the `.3coda-p` pages as a txtar) and `examples/`
- `man/Makefile`: `make man-raw`, `check-raw`, `install-raw` and `uninstall-raw` build and install pages for the `CODA_C_RAW` names as an add-on
  (`entries-raw.txt`, `coda-p-raw-man3.txtar`, `docs/REFERENCE-RAW.md`); `mangen.py` gained `--raw` and `--known`. `make man` leaves those names out

============================================================

## 4.0 (2026-12-17)
 
### 🟢 Rework interface

- Renamed the loaders and writers, with no compatibility aliases:
  `codap_*` -> `CodaP_*` (`CodaP_FromBlock`, `CodaP_Load`, `CodaP_Loader`, `CodaP_toStream`, `CodaP_save`, `CodaP_saver`),
  `PList_BinaryLoad` -> `ABin_FromBlock`, `PList_BinaryWrite` -> `ABin_toStream`
- One loader and one writer per format: `PList_FromBlock` (XML), `Json_FromBlock`, `ABin_FromBlock`;
  `PList_toStream`, `Json_toStream`, `ABin_toStream`. Each loads or writes only its own format, and none redirects to another
- Plugin API removed; `Json_lastLoadType` removed, use `PList_lastLoadType` (returns the format bit)
- Every loader and writer now rejects unknown or reserved flag bits (`flags&~PLIST_KNOWN`)
- Writers reject a wrong or multiple format bit. The XML check now runs first, so a bad flag writes no output
- Fixed signed left shift (undefined behaviour) in the binary writer's UTF-16 byte swap, hit by any non-ASCII string
- Dictionary key lookup in the JSON writer now uses `Dictionary_keywordFromWord`, as the XML writer does
- `PLIST_MAX_NODES` lowered from 4M to 1M nodes, so a bplist with shared containers that expand on write fails sooner
- Fixed the stale function name in the binary writer's 16 MiB error message
- Added `ushort` and `uint` typedefs


============================================================

## 3.8 (2026-12-15)
 
### 🟢 Rework flags

- New 64-bit flag layout (signed `huge`; bit 63 is never used):
  bits 0-15 format bits (`PLIST_Coda_C`, `PLIST_Apple`, `PLIST_Binary`, `PLIST_Json`),
  16-23 common (`PLIST_Strict`, `PLIST_NoTrailing`, `PLIST_UnsortedDict`, `JSON_Pretty`),
  24-31 XML options, 32-39 JSON options, 40-43 binary options, 44-50 other (`PLIST_ObjectStream`),
  51-62 a 12-bit chunk-width field (`PLIST_Chunk(n)`, `PList_chunk(f)`)
- Format bits are an allowed-format set for loaders, and exactly one bit for writers
- With no flags set loaders accept the most; flags only narrow. `PLIST_Stricter` = `PLIST_Strict | PLIST_NoTrailing`
- Added `PLIST_FORMATS`, `PLIST_KNOWN`, `PList_hasReserved`, `PList_fmtBad` and `PList_knownFmtBad`
- Chunk width is read only from the chunk field (3.8b), so option bits no longer change how data is wrapped
- `PList_FromBlock` and `Json_FromBlock` check the allowed-format set, including the XML root tag (`<plist>` = Apple, `<codalist>` = Coda-C)
- Added `codap_FromBlock`, which sniffs the format and applies the allowed set. It accepts scalar JSON and JSON that starts with a comment
- A trailing `//` comment with no final newline is accepted under `PLIST_NoTrailing`
- `coda-list` opens XML, binary and JSON files in any order, and from stdin


============================================================

## 3.7 (2026-12-10)
 
### 🟢 huge (8 byte flags)

============================================================

## 3.6 (2026-12-09)
 
### 🟢 Object size limits

============================================================

## 3.5 (2026-11-29)
 
### 🟢 Hardening

============================================================

## 3.4 (2026-11-26)
 
### 🟢 gcc -Wextra

============================================================

## 3.3 (2026-10-06)
 
### 🟢 Binary circular detection

============================================================

## 3.1 (2026-10-01)
 
### 🟢 Initial Release
