# Coda-P tests

Self-contained C tests for the Coda-P loaders and writers (Apple XML, Coda-C XML, binary plist, JSON/JSON5).
They build the real `coda-c.c` and `../coda-p.c` with AddressSanitizer and UBSan. Any memory error or
undefined behavior stops the run, and each test also fails if it leaves Coda-C objects alive (`Object_Counter`).

## Requirements

A copy of the Coda-C **source**: the folder that holds `coda-c.c` and `coda-c.h`.  The tests compile it together with `../coda-p.c`
under the sanitizers, so the installed Coda-C library does not do.  The Makefile looks in `../../Coda-C`, next to the Coda-P folder;
set `CODAC=/path/to/Coda-C` to use another copy.  The sanitizers need a gcc or clang that supports `-fsanitize=address,undefined`;
`make SAN=` builds without them.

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
| `t_flags.c` | The 64-bit flag layout, the allowed-format sets, reserved and sign bits, wrong or doubled format bits on writers, `PList_lastLoadType`, `Strict` vs `NoTrailing` vs `Stricter`, the chunk-width field. |
| `t_json.c` | About 90 JSON and JSON5 inputs with the exact output expected, `PLIST_Strict` leniency rules, `CF$` dictionaries, writer options, depth limit, NaN refusal. |
| `t_xml.c` | Apple and Coda-C XML: values, entities, CDATA, base64 with white space, malformed documents, dialect checks, writer layout and escaping, top-level null. |
| `t_bplist.c` | Hand-built binary plists (cycles, bad references, huge counts, truncated reals, bad dates), every truncation and a sweep of byte flips of a valid file, UTF-16 strings, compression options, 2^30 shared-container expansion. |
| `t_roundtrip.c` | Seeded random object graphs through every writer and back. XML and binary must match exactly. JSON is lossy by design, so it is checked for stability after one reload. |
| `t_limits.c` | `PLIST_MAX_NODES`, the 16 MiB output and file limits, `PLIST_MAX_SHARE`, `MAX_PLEVEL`, and the integer range (-(2^64-1) to 2^64-1 in every format, wider values refused). |
| `t_utf8.c` | UTF-8 validation: the scanner against a reference validator (every 1- and 2-byte string, boundary bytes for 3 and 4), and JSON and XML refusing overlong forms, surrogates and values above U+10FFFF. |
| `t_misc.c` | `Data_base64encode`/`decode` edge cases and all lengths 0 to 300, `FileMem`, `Array_ToData`, saving and loading files in all formats, null at the top level in every format, error reporting. |
| `t_fuzz.c` | Damages valid documents of every format, loads them with random flag sets, rewrites whatever loads in all formats. Passes if nothing crashes, leaks or trips a sanitizer. Seeded, so a failure repeats (`t_fuzz SECONDS SEED`). `FUZZ_DUMP=file` keeps the input being tried, for finding the cause of a sanitizer report. |

## Notes

* Tests that pin a current limitation say so in a comment (see `known_declaration_strictness` in `t_xml.c`). If you fix the
  limitation, the test fails on purpose, and you flip it.
* Write directly with `PList_toStream`, `Json_toStream` or `ABin_toStream` to a `FileMem` only with `PLIST_ObjectStream` set.
  Without it the stream is taken to be a `FILE *`.
* Not included because they take too long or too much disk: the hash-flooding timing (about 17 s at 65,536 colliding keys) and
  multi-megabyte attack files. `t_limits.c` builds the small ones in memory.
