# Coda-P tests

Self-contained C tests for the Coda-P loaders and writers (Apple XML, Coda-C XML, binary plist, JSON/JSON5, YAML, TOML, NeXTSTEP text), the INI loader and the C source writer.
They build the real `coda-c.c` and `../coda-p.c` with AddressSanitizer and UBSan. Any memory error or
undefined behavior stops the run, and each test also fails if it leaves Coda-C objects alive (`Object_Counter`).

## Requirements

A copy of the Coda-C **source**: the folder that holds `coda-c.c` and `coda-c.h`.  The tests compile it together with `../coda-p.c`
under the sanitizers, so the installed Coda-C library does not do.  The Makefile looks in `../../Coda-C`, next to the Coda-P folder;
set `CODAC=/path/to/Coda-C` to use another copy.  The sanitizers need a gcc or clang that supports `-fsanitize=address,undefined`;
`make SAN=` builds without them.

On Windows the tests run in an [MSYS2](https://www.msys2.org) UCRT64 shell, with its `make` and `gcc` packages: `make CC=gcc CODAC=/path/to/Coda-C`.
The sanitizers are off there, because gcc does not have them on Windows.

## Run

    make                      # everything, about a minute
    make quick                # all but the fuzzer
    make fuzz FUZZ=600        # a 10 minute fuzz run
    make build/t_json && build/t_json     # one program
    make CODAC=/path/to/Coda-C            # where coda-c.c and coda-c.h are (default ../../Coda-C)
    make SAN= CC=clang                    # no sanitizers, another compiler
    make V=1                              # show the full compiler commands
    NO_COLOR=1 make                       # no colors

## What is covered

| Program | What it checks |
|---|---|
| `t_flags.c` | The 64-bit flag layout, the allowed-format sets, reserved and sign bits, wrong or doubled format bits on writers, `PList_lastLoadType`, `Strict` vs `NoTrailing` vs `Stricter`, the chunk-width field. Also the order of keys in every format, with and without `PLIST_SortKeys`. |
| `t_json.c` | About 90 JSON and JSON5 inputs with the exact output expected, `PLIST_Strict` leniency rules, `CF$` dictionaries, writer options, depth limit, NaN refusal. |
| `t_xml.c` | Apple and Coda-C XML: values, entities, bad ones in long strings, CDATA, base64 with white space, malformed documents, dialect checks, writer layout and escaping, top-level null. Every byte from 1 to 255 in values and keys: Coda-C XML keeps them all, the other formats refuse what is not UTF-8. |
| `t_bplist.c` | Hand-built binary plists (cycles, bad references, huge counts, truncated reals, bad dates), every truncation and a sweep of byte flips of a valid file, UTF-16 strings, compression options and what `BINARY_MaxComp` shares, 2^30 shared-container expansion, dictionary keys that are not strings. |
| `t_roundtrip.c` | Seeded random object graphs through every writer and back. XML and binary must match exactly. Dictionaries that only look like a `CF$` value come back unchanged. JSON is lossy by design, so it is checked for stability after one reload. |
| `t_limits.c` | `PLIST_MAX_NODES`, the 16 MiB output and file limits (also for a small plist that would be 30 GB as text), the node limit of the JSON and XML loaders, that every depth a format saves also loads, `PLIST_MAX_SHARE`, `MAX_PLEVEL`, and the integer range (-(2^64-1) to 2^64-1 in every format, wider values refused). Also the binary loader's node and text limits, the binary writer's node limit, JSON strings that escaping makes too long, and a dictionary with too many keys. |
| `t_utf8.c` | UTF-8 validation: the scanner against a reference validator (every 1- and 2-byte string, boundary bytes for 3 and 4), and JSON and Apple XML refusing overlong forms, surrogates and values above U+10FFFF. |
| `t_threads.c` | Eight threads doing the first load of a process at the same moment, in 200 new processes (40 on Windows) for each of Apple XML, Coda-C XML, JSON, YAML, TOML and NeXTSTEP text. Also deeply nested XML in a thread with a 256 KB stack, and that `OErrorSet(NULL)` frees a thread's last error. |
| `t_yaml.c` | YAML inputs with the exact result, each also written as YAML and loaded again; the layout the writer makes, words that need quotes, dates, anchors, merges, custom tags as `Keyword`, limits and random round trips. |
| `t_toml.c` | The same for TOML: 1.0 and 1.1 rules, dates, tables that are defined twice, the order of keys and tables. |
| `t_nextstep.c` | The same for NeXTSTEP text: Xcode's layout and quotes, loading and saving `.strings` files, GNUstep's typed values, escapes. |
| `t_ini.c` | The INI loader: sections, quotes, comments, values of several lines, what `INI_Typed` converts and what it leaves, that INI is never guessed and never saved, limits and damaged text. |
| `t_path.c` | `PList_getPath`, `PList_takePath` and `PList_removePath`: keys with a slash or a backslash, empty keys, appending, `Keyword` items, bad paths and indexes, that a failed call changes nothing and releases the object, and very long paths. |
| `t_csource.c` | The C source writer. `csource_sample.c` is its output; it is compiled into the test, and what it makes is compared with the original. After a change that is meant to alter the text, run `build/t_csource csource_sample.c`. |
| `t_detect.c` | Which format `CodaAny_Detect` picks for a table of texts and for the output of every writer, and the format flags of the `CodaAny_` functions. |
| `t_list.sh` | The default display of `coda-list`: the exact text, the order of keys with and without `-sorted`, where it cuts strings, data, arrays, dictionaries and levels, that cut output never loads, how INI files are recognized, keypaths, `-info`, and that output with nothing cut loads as the same plist. A shell script; `make list` runs only this. |
| `t_misc.c` | `Data_base64encode`/`decode` edge cases and all lengths 0 to 300, `FileMem` and its size limit, a `NULL` block or object, line numbers in JSON errors, `Array_ToData`, saving and loading files in all formats, the name of a `file_Folder` array, null at the top level in every format, error reporting, failed writes, long pieces from `Char_Split`, the text and values of `coda_snprintf`, `coda_strtod` and `coda_strtof`, and numbers under a comma-decimal locale, also while another thread keeps calling `setlocale()`. |
| `t_fuzz.c` | Damages valid documents of every format, loads them with random flag sets, rewrites whatever loads in all formats. Passes if nothing crashes, leaks or trips a sanitizer, and if what was saved as YAML, TOML or NeXTSTEP text loads again. Seeded, so a failure repeats (`t_fuzz SECONDS SEED`). `FUZZ_DUMP=file` keeps the input being tried, for finding the cause of a sanitizer report. |

## Notes

* The locale tests in `t_misc.c`, `t_yaml.c`, `t_toml.c`, `t_nextstep.c`, `t_ini.c` and `t_csource.c` need a locale with a decimal comma, such as `de_DE.UTF-8`. Without one they print a note and are skipped.
  On Debian and Ubuntu, `sudo locale-gen de_DE.UTF-8` installs it (package `locales`). `locale -a` lists what you have.
* The full-disk checks in `t_misc.c` write to `/dev/full`, so they run on Linux only. A read-only stream covers failed writes elsewhere.
* On Windows `t_list.sh` leaves out the checks with an `é` in an argument, unless the code page of the system is UTF-8, and prints how many.
* Tests that pin a current limitation say so in a comment (see `known_declaration_strictness` in `t_xml.c`). If you fix the
  limitation, the test fails on purpose, and you flip it.
* Write directly with `PList_toStream`, `Json_toStream` or `ABin_toStream` to a `FileMem` only with `PLIST_ObjectStream` set.
  Without it the stream is taken to be a `FILE *`.
* Not included because they take too long or too much disk: the hash-flooding timing (about 17 s at 65,536 colliding keys) and
  multi-megabyte attack files. `t_limits.c` builds the small ones in memory.
