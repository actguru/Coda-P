# Flags

Every loader and writer takes a `uhuge` (unsigned 64-bit, `unsigned long long`) flag word. Before 4.1 it was a signed `huge`; callers that still pass a `huge` or `long long` compile unchanged. Combine flags with `|`.

**The design rule: with no flags set you get the most flexibility.** Flags only narrow what loaders accept or
change how writers format. A flag word of `0` loads any supported format with comments, single quotes and the other JSON5 allowances.

## Layout

| Bits | Group | Flags |
|---|---|---|
| 0-15 | Formats | `PLIST_Coda_C` (bit 0), `PLIST_Apple` (1), `PLIST_Binary` (2), `PLIST_Json` (3), `PLIST_Yaml` (4), `PLIST_Toml` (5), `PLIST_NextStep` (6), `PLIST_CSource` (7), `PLIST_INI` (8). Bits 9-15 are reserved. Mask: `PLIST_FORMATS` |
| 16-23 | Common | `PLIST_Strict` (16), `PLIST_NoTrailing` (17), `PLIST_UnsortedDict` (18, does nothing since 4.4), `JSON_Pretty` (19), `PLIST_SortKeys` (20). Bits 21-23 free |
| 24-31 | XML options | `PLIST_NL4Leafs` (24), `PLIST_AddComputer` (25), `PLIST_Amp38` (26), `PLIST_NoEncoding` (27), `PLIST_NoDoctype` (28), `PLIST_NoPVersion` (29). Bits 30-31 free |
| 32-39 | JSON options | `JSON_HTML` (32), `JSON_NoEscapeSlash` (33), `JSON5_NoEscLF` (34). Bits 35-39 free |
| 40-43 | Binary options | `BINARY_NoComp` (40), `BINARY_MaxComp` (41). Bits 42-43 free |
| 44-50 | Other | `PLIST_ObjectStream` (44), `INI_Typed` (45), `YAML_AllDocs` (46), `NextStep_Strings` (47). Bits 48-50 free |
| 51-62 | Chunk width | 12-bit number: `PList_chunk_set(n)` sets it, `PList_chunk(flags)` reads it |
| 63 | Never used | Reserved; a set bit is rejected like any other unknown bit |

`PLIST_KNOWN` is the mask of every flag that exists. **Any bit outside it makes every loader and writer fail** with
`bad flags 0x... for ...`. That is deliberate: free bits are reserved for future formats and options, and an old library
must not silently ignore a flag it does not understand.

## Formats

* **Loaders: the format bits are an allowed set.** `0` allows everything. `PLIST_Apple | PLIST_Json` allows only those two.
  A file in another format is refused. `PList_FromBlock` also checks the root tag (`<plist>` means Apple, `<codalist>` means Coda-C) against the set.
* **Writers: the format bit chooses the output.** A format-specific writer refuses a different format's bit.
  `CodaP_toStream` and `CodaP_save` use the format bit to pick the writer, and write JSON if none is set.
* **`PLIST_Yaml`, `PLIST_Toml`, `PLIST_NextStep` and `PLIST_CSource`** (since 4.3) are for the `CodaAny_` functions, which take all format bits in the same two ways. `CodaP_toStream` refuses them, and `CodaP_FromBlock` never reads those formats.
  `PLIST_CSource` is for saving only. The `Yaml_`, `Toml_`, `NextStep_` and `CSource_` functions take their own bit or none.
* **`PLIST_INI`** (since 4.4) is for loading only, with `CodaAny_Load`, `CodaAny_FromBlock` or the `INI_` functions. INI is never found from the contents, because most INI files look like TOML.
  So the `CodaAny_` loaders read INI only if `PLIST_INI` is the one format bit; next to others it does nothing, and with `0` INI is not tried.

## Common flags

| Flag | Loading | Saving |
|---|---|---|
| `PLIST_Strict` | JSON must be RFC 8259: no comments, single quotes, unquoted keys, trailing commas, raw control characters, bad escapes or unpaired surrogates. The special `CF$` encodings are not converted. For a duplicate key the last value wins, as without the flag. XML and binary property lists refuse duplicate keys. XML still converts `CF$UID` and `CF$Null`, because Apple XML has no other way to hold them | JSON refuses `Data`, `DateString`, `HugeUID` and `Set` instead of encoding them. Apple XML refuses `null` and `Set` (it would otherwise write a `Set` as an array and `null` as `{ CF$Null : true }`) |
| `PLIST_NoTrailing` | Anything but whitespace after the top-level value is an error. By default it is ignored. In YAML it also refuses a second document, unless `YAML_AllDocs` is set. JSON still allows a trailing comment unless `PLIST_Strict` is also set; XML does not allow one | - |
| `PLIST_Stricter` | `PLIST_Strict \| PLIST_NoTrailing` | Same as `PLIST_Strict` |
| `PLIST_SortKeys` | - | Sort dictionary keys with `strcmp`, at every level. By default they are written in the order they were added, which for a loaded file is the order in the file (since 4.4; before that, sorted was the default). TOML writes the plain values of a table before the tables in it, in either order |
| `PLIST_UnsortedDict` | - | Deprecated. It does nothing, because unsorted is the default since 4.4. With `PLIST_SortKeys` the keys are sorted. The compiler warns where it is used; remove it |
| `JSON_Pretty` | - | Indent JSON |

In the newer formats `PLIST_Strict` means:

| Format | Loading | Saving |
|---|---|---|
| YAML | Duplicate keys, unpaired surrogates, and a closing `]`, `}` or quote that is not indented are errors. `<<` is an ordinary key, and the `CF$` encodings are not converted | `HugeUID` and `Set` are refused |
| TOML | TOML 1.0 only: no line ends or last comma in `{ }`, no `\e` or `\x`, no times without seconds. Integers must fit in a signed 64-bit number. The `CF$` encodings are not converted | null, `HugeUID`, `Data`, `Set` and integers over 64 bits are refused |
| NeXTSTEP | Duplicate keys, a missing last `;`, unpaired surrogates and the GNUstep `<*` values are errors. The `CF$` encodings are not converted | null, `HugeUID` and `Set` are refused |
| INI | The same key twice in a section is an error | - |

`PLIST_Strict` does not imply `PLIST_NoTrailing`; use `PLIST_Stricter` for both.

## XML options (writers)

| Flag | Effect |
|---|---|
| `PLIST_NL4Leafs` | In a dictionary, put each leaf value on its own line below its key. `Data` always does this |
| `PLIST_AddComputer` | Doctype reads `Apple Computer`, as old iTunes files did |
| `PLIST_Amp38` | Write `&` as `&#38;` instead of `&amp;`, in values and keys |
| `PLIST_NoEncoding` | Omit the `<?xml ...?>` declaration. Only Apple XML has one, so this does nothing for Coda-C XML |
| `PLIST_NoDoctype` | Omit the `<!DOCTYPE ...>` line |
| `PLIST_NoPVersion` | Write `<plist>` instead of `<plist version="1.0">` |

`PLIST_ITUNES` is `PLIST_AddComputer | PLIST_Amp38`.

## JSON options (writers)

| Flag | Effect |
|---|---|
| `JSON_NoEscapeSlash` | Write `/` as is. By default it is written `\/` |
| `JSON_HTML` | Escape `/` only after `<`, so `</script>` cannot end an HTML script block |
| `JSON5_NoEscLF` | Write newlines inside strings as real newlines. The result is JSON5, not strict JSON |

## Binary options (writers)

By default the writer stores each distinct string and integer once and refers to it by index.
`BINARY_NoComp` turns that off. `BINARY_MaxComp` also shares equal booleans, reals, data, floats and nulls.

## INI options (loader)

| Flag | Effect |
|---|---|
| `INI_Typed` | A value that is plainly a number, `true` or `false` loads as a `Huge`, `Real` or `Bool`. By default every value is a string. [Formats](FORMATS.md#ini) has the exact rules |

## YAML options

| Flag | Loading | Saving |
|---|---|---|
| `YAML_AllDocs` | Loads every document of the file, not only the first. The result is always an `Array` with one item per document | The object must be an `Array`; each item is written as a document |

With the `CodaAny_` loaders, name the format as well (`PLIST_Yaml | YAML_AllDocs`) if the file can start with `{` or `[`. It is taken for JSON otherwise, and the other formats let this flag pass.

## NeXTSTEP options (writer)

| Flag | Effect |
|---|---|
| `NextStep_Strings` | Writes a `.strings` file: `"key" = "value";` lines, without the outer `{ }`. The object must be a `Dictionary` without other containers in it. The loader finds such files by itself, so it needs no flag |

## Other

* `PLIST_ObjectStream`: the output stream is a Coda-C object that responds to `oPrintf`, not a `FILE *`. The `*_save` functions set it for you.
* **Chunk width** (`PList_chunk_set(n)`): wrap `Data` base64 text after `n` characters per line. `0`, the default, does not wrap.
  The field is 12 bits, so `n` is 0 to 4095, and it is read only from bits 51-62, so option bits never change line lengths.

## Presets

    PLIST_Stricter                     /* reject sloppy input */
    PLIST_Apple | PLIST_ITUNES         /* iTunes-style XML */
    PLIST_Json | JSON_Pretty           /* readable JSON */
    PLIST_Json | JSON_Pretty | PLIST_SortKeys   /* the same text whatever order the keys were added in */
    PLIST_Binary | BINARY_MaxComp      /* smallest bplist */
    PLIST_Yaml | PLIST_Toml            /* CodaAny_Load: only these two */
    PLIST_Yaml | YAML_AllDocs          /* every document of a YAML file, as an Array */
    PLIST_NextStep | NextStep_Strings  /* CodaAny_save: a .strings file */
    PLIST_INI | INI_Typed              /* CodaAny_Load: an INI file, with numbers and booleans */

## Checking flags in your own code

    PList_hasReserved(f)    /* true if f has a bit outside PLIST_KNOWN */
    PList_formats(f)        /* the format bits of f */
    PList_oneFormat(f)      /* true if exactly one format bit is set */

Keep flag variables `uhuge` (or `unsigned long long`). The enumerators are 64-bit constants, which C23 allows and earlier GNU C accepts as an extension, so a strict `-std=c99 -pedantic` build may warn about them.
