
# 🔱 Changes Logged Here 🔱

============================================================

## 4.1 (2026-12-19) CURRENT TEST VERSION
 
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
