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
| `Yaml_FromBlock(count, block, flags)` | YAML only. The first document, or all in an `Array` if `YAML_AllDocs` is set |
| `Toml_FromBlock(count, block, flags)` | TOML only |
| `NextStep_FromBlock(count, block, flags)` | NeXTSTEP (OpenStep) text only |
| `INI_FromBlock(count, block, flags)` | INI only. Every value is a string, unless `INI_Typed` is set |

Each has a file version that reads the whole file first: `CodaAny_Load`, `CodaP_Load`, `PList_Load`, `Json_Load`, `ABin_Load`, `Yaml_Load`, `Toml_Load`, `NextStep_Load`, `INI_Load` take `(char *file, uhuge flags)`.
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
| `name = value`, or a `[table]` line with more after it | TOML |
| `---`, `- `, `name: ` | YAML |
| `{` or `[` | JSON, or YAML if there is a `#` comment before it |
| anything else | JSON |

An empty file is an error, and `[name]` with nothing after it is a JSON array, as in `CodaP_FromBlock`. Both are valid TOML: use `PLIST_Toml` for files that you know are TOML.

`CodaAny_Detect(count, block)` returns that choice as a format flag, without loading. XML is always `PLIST_Apple` there, because the loader is what sees which XML it is.
The format bits work as in `CodaP_FromBlock`. With exactly one of `PLIST_Yaml`, `PLIST_Toml` and `PLIST_NextStep` there is nothing to choose, so that loader gets the text whatever it looks like.
INI is never found this way, because most INI files look like TOML. `PLIST_INI` as the only format reads the text as [INI](FORMATS.md#ini); next to other format bits it does nothing.
`CodaP_FromBlock` is unchanged and does not look for the three newer formats.

**Format-specific loaders check their own format only.** `PList_FromBlock` does not hand binary or JSON input to another loader; it fails.
Use `CodaP_FromBlock` when you do not know what you have.

After a successful load `PList_lastLoadType()` returns the format bit that was read (for XML, `PLIST_Apple` or `PLIST_Coda_C`).
For the newer formats it is `PLIST_Yaml`, `PLIST_Toml`, `PLIST_NextStep` or `PLIST_INI`.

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
INI has no writer: `PLIST_INI` is an error in every one of these.

`stream` is a `FILE *` by default. Pass `PLIST_ObjectStream` and it is a Coda-C object that responds to `oPrintf`
(for example `FileMem_Open(0)`, then `FileMem_ToData(fm)` to get the bytes). A `FileMem` holds at most 16 MiB; a write past that fails.

File versions: `CodaAny_save`, `CodaP_save`, `PList_save`, `Json_save`, `ABin_save`, `Yaml_save`, `Toml_save`, `NextStep_save` take `(char *file, Obj plist, uhuge flags)`,
and `CSource_save` takes `(char *file, Obj plist, char *name, uhuge flags)`. `CodaAny_save` with `PLIST_CSource` makes the function name from the file name, as `CSource_funName(file)` does: `my-set.c` gets `my_set_plist`.
They build the output in memory, then open the file and write it in one go. They do not write to a temporary file and rename,
so a crash or full disk during the final write can leave a truncated file. If that matters, use `*_toStream` into a `FileMem`
and do the rename yourself.

Writers return non-`NULL` on success and `NULL` on failure, with a message in `OError()`. A `NULL` object is an error; use `JsonNull_Value()` to save a null at the top.
Bad flags are rejected before anything is written. Other failures (a value that cannot be written in that format, a size limit) can stop partway,
so a stream may already hold part of the output; discard it.

A write that the stream reports as failed makes the writer return `NULL`. A `FILE *` is buffered, so a full disk may only show when the buffer is flushed:
check the result of `fflush()` or `fclose()` after the last write, as with any C output. The `*_save` functions do this for you.

## Keypaths

A keypath names an item inside a plist: `/servers/0/port` is the key `port` in the first item of the array `servers`. `coda-list` uses the same paths.

| Function | Does |
|---|---|
| `PList_getPath(root, path)` | Returns the item, borrowed: use `keepO` to hold it. `NULL` if it is not there |
| `PList_takePath(root, path, obj)` | Adds or replaces the item. Takes over your reference to `obj`, also when it fails |
| `PList_removePath(root, path)` | Removes the item |

    Obj port = PList_getPath(plist, "/servers/0/port");
    if (!PList_takePath(plist, "/servers/+", newO(Dictionary))) printf("%s\n", OError());

* A path starts with a slash. `/` by itself is the top, which can be read but not replaced or removed.
* An array takes an index from 0. `PList_takePath` appends with `+`, or with the number of items as the index. The item of a `Keyword` has the index 0.
* In a key, `\/` is a slash and `\\` is a backslash. A backslash before anything else is an error. The key `a/b` is `/a\/b`, which is `"/a\\/b"` in C source.
* Containers on the way are not made: `/a/b` needs a container at `/a`.
* A `NULL` object adds a null to an array, and removes the key from a dictionary, as `Dictionary_takeKey` does. Use `JsonNull_Value()` for a null in a dictionary.
* These functions work on Coda-C objects only, so the format that the plist came from does not matter.

Errors return `NULL` or `false`, with a message in `OError()`, and change nothing. In two cases there is no message, and `OError()` is `NULL`:
`PList_getPath` found a null in an array, or `PList_removePath` did not find the last key in its dictionary, so there was nothing to remove.

## Ownership

Coda-C objects are retain counted.

* Anything a loader returns is yours. Release it with `freeO(obj)`, or declare it `cleanO Obj plist = ...;` to release it at end of scope.
* Objects you read out of a container (`Dictionary_subKey`, `Array_subInt`) are borrowed. Use `keepO(obj)` to hold one past the container's life.
* The count is 16 bits and saturates at 65,535 (such an object is never freed). The binary loader caps sharing at 60,000 references per object, so a hostile file cannot reach that.

## Errors

A bad file, a value that cannot be saved or a failed write never ends the process. It sets an error object read with `OError()` (text) or `OErrorObject()`, and the function returns `NULL`.
The exception is running out of memory: Coda-C then prints a message and ends the process. The [limits](LIMITS.md) keep a hostile file from causing that on a normal system.

The text is for people: include it in logs, do not parse it. When the text of a file is wrong, the error includes a line number, or an offset for a NUL byte.

## Threads

Several threads can load and save at the same time, each with its own objects. Objects are not locked, so do not change one while another thread uses it.
`OError()` and `PList_lastLoadType()` are kept per thread. The last error is not freed when its thread ends: call `OErrorSet(NULL)` at the end of a thread that loads or saves, or each such thread can leave one object behind.

## Types you will meet

`Dictionary`, `Array` and `Char` (string) come from Coda-C. Coda-P adds `Bool`, `Data`, `DateString`, `Float`, `Huge`, `HugeUID`,
`Int4`, `Real`, `Short`, and the null placeholder `JsonNull_Value()` (test with `isa_JsonNull(obj)`).
`coda-p.h` marks `strtod` and `strtof` as deprecated, because they follow the program's locale. `CODA_C_RAW`, defined before the include, is made of bits:

* 1 adds the helpers in [REFERENCE-RAW.md](REFERENCE-RAW.md), with `coda_strtod` and `coda_strtof` to use instead
* 2 leaves `strtod` and `strtof` without that warning
* 3 does both

`kindO(obj)` returns a class name for display. The mapping to each format is in [Formats](FORMATS.md).
