# API

All functions are declared in `coda-p.h`. A `huge` is a signed 64-bit integer. Every `flags` argument is a `uhuge`, an unsigned 64-bit integer (`unsigned long long`); a `huge` or `long long` argument converts.

## Loading

Every loader takes a block of memory and returns a new object, or `NULL` with a message available from `OError()`.

| Function | Reads |
|---|---|
| `CodaAny_FromBlock(count, block, flags)` | Any format, YAML, TOML and NeXTSTEP text included. Looks at the text to choose |
| `CodaP_FromBlock(count, block, flags)` | XML, JSON or binary. Looks at the first bytes to choose |
| `PList_FromBlock(count, block, flags)` | XML only (`<plist>` or `<codalist>`) |
| `Json_FromBlock(count, block, flags)` | JSON and JSON5 only |
| `ABin_FromBlock(count, block, flags)` | Apple binary only |
| `Yaml_FromBlock(count, block, flags)` | YAML only |
| `Toml_FromBlock(count, block, flags)` | TOML only |
| `NextStep_FromBlock(count, block, flags)` | NeXTSTEP (OpenStep) text only |

Each has a file version that reads the whole file first: `CodaAny_Load`, `CodaP_Load`, `PList_Load`, `Json_Load`, `ABin_Load`, `Yaml_Load`, `Toml_Load`, `NextStep_Load` take `(char *file, uhuge flags)`.
`CodaP_Loader(file, flags, FromBlock)` is the general form if you have your own block loader.

**How `CodaP_FromBlock` chooses a format.** `bplist0` at the start means binary. After an optional byte-order mark,
whitespace and comments, `<` means XML and `{` or `[` means JSON. Anything else is tried as JSON, so a bare scalar such as `"text"` or `42` loads.
If the format you sniffed is not in your allowed set, it fails instead of falling back to another format.

**How `CodaAny_FromBlock` chooses a format.** It picks one format from the start of the text and runs only that loader, so an error message is about the right format:

| The text starts with | Format |
|---|---|
| `bplist0` | binary |
| `<`, but not `<` hex digits `>` | XML |
| `// !$*UTF8*$!`, `(`, `<` hex digits `>`, `{ name =`, or `name = value;` | NeXTSTEP |
| `name = value` or a `[table]` line | TOML |
| `---`, `- `, `name: ` | YAML |
| `{` or `[` | JSON, or YAML if there is a `#` comment before it |
| anything else | JSON |

`CodaAny_Detect(count, block)` returns that choice as a format flag, without loading. XML is always `PLIST_Apple` there, because the loader is what sees which XML it is.
The format bits work as in `CodaP_FromBlock`. With exactly one of `PLIST_Yaml`, `PLIST_Toml` and `PLIST_NextStep` there is nothing to choose, so that loader gets the text whatever it looks like.
`CodaP_FromBlock` is unchanged and does not look for the three newer formats.

**Format-specific loaders check their own format only.** `PList_FromBlock` does not hand binary or JSON input to another loader; it fails.
Use `CodaP_FromBlock` when you do not know what you have.

After a successful load `PList_lastLoadType()` returns the format bit that was read (for XML, `PLIST_Apple` or `PLIST_Coda_C`).
For the newer formats it is `PLIST_Yaml`, `PLIST_Toml` or `PLIST_NextStep`.

## Saving

Writers send output to a stream.

| Function | Writes |
|---|---|
| `CodaAny_toStream(stream, obj, flags)` | The format named by the format bit, all seven and C source; JSON if no bit is set |
| `CodaP_toStream(stream, obj, flags)` | The format named by the format bit (binary, then XML, then JSON; JSON if no bit is set) |
| `PList_toStream(stream, obj, flags)` | XML. `PLIST_Apple` writes `<plist>`; without it you get Coda-C `<codalist>`, which keeps [any C string](FORMATS.md#coda-c-xml-keeps-any-c-string). Rejects both dialect bits together |
| `Json_toStream(stream, obj, flags)` | JSON |
| `ABin_toStream(stream, obj, flags)` | Apple binary |
| `Yaml_toStream(stream, obj, flags)` | YAML |
| `Toml_toStream(stream, obj, flags)` | TOML |
| `NextStep_toStream(stream, obj, flags)` | NeXTSTEP text, as Xcode writes it |
| `CSource_toStream(stream, obj, name, flags)` | C source: a function `Obj name(void)` that makes a new copy of the plist |

Each format-specific writer rejects a flag word that carries a different format's bit (for example `PLIST_Json` passed to `PList_toStream`), and rejects unknown bits.

`stream` is a `FILE *` by default. Pass `PLIST_ObjectStream` and it is a Coda-C object that responds to `oPrintf`
(for example `FileMem_Open(0)`, then `FileMem_ToData(fm)` to get the bytes).

File versions: `CodaAny_save`, `CodaP_save`, `PList_save`, `Json_save`, `ABin_save`, `Yaml_save`, `Toml_save`, `NextStep_save` take `(char *file, Obj plist, uhuge flags)`,
and `CSource_save` takes `(char *file, Obj plist, char *name, uhuge flags)`. `CodaAny_save` with `PLIST_CSource` makes the function name from the file name, as `CSource_funName(file)` does: `my-set.c` gets `my_set_plist`.
They build the output in memory, then open the file and write it in one go. They do not write to a temporary file and rename,
so a crash or full disk during the final write can leave a truncated file. If that matters, use `*_toStream` into a `FileMem`
and do the rename yourself.

Writers return non-`NULL` on success and `NULL` on failure, with a message in `OError()`.
Bad flags are rejected before anything is written. Other failures (a value that cannot be written in that format, a size limit) can stop partway,
so a stream may already hold part of the output; discard it.

A write that the stream reports as failed makes the writer return `NULL`. A `FILE *` is buffered, so a full disk may only show when the buffer is flushed:
check the result of `fflush()` or `fclose()` after the last write, as with any C output. The `*_save` functions do this for you.

## Ownership

Coda-C objects are retain counted.

* Anything a loader returns is yours. Release it with `freeO(obj)`, or declare it `cleanO Obj plist = ...;` to release it at end of scope.
* Objects you read out of a container (`Dictionary_subKey`, `Array_subInt`) are borrowed. Use `keepO(obj)` to hold one past the container's life.
* The count is 16 bits and saturates at 65,535 (such an object is never freed). The binary loader caps sharing at 60,000 references per object, so a hostile file cannot reach that.

## Errors

Failures never end the process. They set an error object read with `OError()` (text) or `OErrorObject()`, and return `NULL`.
The text is for people: include it in logs, do not parse it. Errors in text formats include a line number.

## Threads

Several threads can load and save at the same time, each with its own objects. Objects are not locked, so do not change one while another thread uses it.
`OError()` and `PList_lastLoadType()` are kept per thread.

## Types you will meet

`Dictionary`, `Array` and `Char` (string) come from Coda-C. Coda-P adds `Bool`, `Data`, `DateString`, `Float`, `Huge`, `HugeUID`,
`Int4`, `Real`, `Short`, and the null placeholder `JsonNull_Value()` (test with `isa_JsonNull(obj)`).
Defining `CODA_C_RAW` before the include adds the helpers in [REFERENCE-RAW.md](REFERENCE-RAW.md). With the value 1, `strtod` and `strtof` are also marked
deprecated, because they follow the program's locale: use `coda_strtod` and `coda_strtof`. With the value 2 you get the helpers without that warning.
`kindO(obj)` returns a class name for display. The mapping to each format is in [Formats](FORMATS.md).
