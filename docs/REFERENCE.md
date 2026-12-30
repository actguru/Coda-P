# Coda-P function reference

Generated from `coda-p.h` 4.5 and the entries in `entries.txt` by `mangen.py`. Do not edit by hand.

## Classes

### `CList_addLeaf`

Register a leaf type for Coda-C XML.

```c
void CList_addLeaf(char *xmltag, Obj cobj);
```

Registers the class `cobj` as the type that the Coda-C XML loader creates for leaf elements named `xmltag`, such as `integer` or `date`. Use it to add a leaf type of your own.

**Returns.** Nothing.

See also: [`PList_FromBlock`](#plist_fromblock)

## Cleanup

### `defer_call`, `defer_call_cleanup`, `defer_NOP`

Call a function when the scope ends.

```c
defer_call(fun, ptr);
void defer_call_cleanup(void *vp);
void defer_NOP(void *vp);
```

`defer_call()` declares a variable that, when the block it is in ends, calls `fun(ptr)`. The call happens on every way out of the block: falling off the end, `return`, `break` and `goto`. The value of `ptr` is the one it has where `defer_call()` is written. `defer_call_cleanup()` and `defer_NOP()` are the helpers it is made of; do not call them yourself.

**Returns.** Nothing.

```c
static void say(void *p) { printf("bye %s\n", (char *)p); }
int main(void) {
	defer_call(say, "one");
	printf("hello\n");
	return 0;
	}
```

See also: [`Array_sort`](#array_sort)

## Dates

### `DateString_Value`

Make a DateString object.

```c
DateString DateString_Value(char *string);
```

Creates a `DateString` with a copy of `string`. The text is not checked. The object has room for at least 32 bytes, so it can be reformatted in place. A property list date has the form `YYYY-MM-DDThh:mm:ssZ`, in UTC, 20 characters long. Use `DateString_toGmtime()` to check one.

**Returns.** A new object that the caller must release with `freeO()`.

See also: [`DateString_FromGmtime`](#datestring_fromgmtime), [`DateString_toGmtime`](#datestring_togmtime)

### `DateString_FromGmtime`

Make a DateString from a broken-down time.

```c
DateString DateString_FromGmtime(struct_tm *when);
```

Formats `when`, a `struct tm` in UTC, as `YYYY-MM-DDThh:mm:ssZ`. The fields are not checked; use `Gmtime_check()` first if they come from outside.

**Returns.** A new object that the caller must release with `freeO()`.

See also: [`DateString_Value`](#datestring_value), [`DateString_toGmtime`](#datestring_togmtime), [`Gmtime_check`](#gmtime_check)

### `DateString_toGmtime`

Read a DateString into a broken-down time.

```c
struct_tm* DateString_toGmtime(DateString self);
```

Parses `self`, which must be 20 characters in the form `YYYY-MM-DDThh:mm:ssZ`, and checks the month, day (including leap years), hour, minute and second.

**Returns.** A pointer to a `struct tm` that belongs to the calling thread and is overwritten by the next call, or `NULL` on error. The error says what is wrong, for example `bad date: month=12`. Include `<time.h>` to read the fields.

```c
cleanO DateString d = DateString_Value("2001-02-03T04:05:06Z");
struct tm *t = DateString_toGmtime(d);
printf("%d-%d-%d %d\n", t->tm_year + 1900, t->tm_mon + 1, t->tm_mday, t->tm_hour);
```

See also: [`DateString_FromGmtime`](#datestring_fromgmtime), [`Gmtime_check`](#gmtime_check)

### `Gmtime_check`

Check the fields of a broken-down time.

```c
pointer Gmtime_check(struct_tm *self);
```

Checks that the month is 0 to 11, the day fits the month and year, the hour is 0 to 23, the minute 0 to 59 and the second 0 to 60.

**Returns.** `self`, or `NULL` on error with the problem in `OError()`.

See also: [`DateString_toGmtime`](#datestring_togmtime), [`DateString_FromGmtime`](#datestring_fromgmtime)

## Debugging

### `codaInfo`, `codaValue`, `CodaInfoValue`, `CodaEqualsValue`, `ToInfo`

Print variables with their names.

```c
codaInfo(var, ...);
codaValue(var, ...);
void CodaInfoValue(char *var, Char value);
void CodaEqualsValue(char *var, Char value);
Char ToInfo(Obj obj);
```

`codaInfo()` prints each variable's name and its description as `name => text`, using `ToInfo()`. `codaValue()` prints `name = value`. They take from 1 to 9 variables, which can be any objects, and print with `Msg_()` to the standard error output. `CodaInfoValue()` and `CodaEqualsValue()` are the functions the macros call for each one, and take over the `Char` they are given. `ToInfo()` returns the description of `obj`, a new `Char`.

**Returns.** The macros return nothing. `ToInfo()` returns a new `Char` that the caller must release with `freeO()`.

See also: [`OError`](#oerror-oerrorobject-oerrorset)

## Errors

### `OError`, `OErrorObject`, `OErrorSet`

Read and set the last error.

```c
Char OError(void);
Obj OErrorObject(void);
Obj OErrorSet(Obj obj);
```

When a Coda-P function fails it returns `NULL` (or 0) and records an error. `OError()` returns the message as a `Char`, or `NULL` if there is no error. `OErrorObject()` returns the error object itself. The objects belong to the library; do not free them. The current error is kept per thread, so one thread's failure does not show up in another. An error object is a `Char`, or a `Dictionary` with a `description` key, and `OError()` returns the text of either.

`OErrorSet()` records `obj` as the current error for this thread, frees the one it replaces, and takes ownership of `obj`, which should be a new object. It returns `NULL`, so a function can fail with `return OErrorSet(Char_F("..."))`.

**Returns.** `OError()` and `OErrorObject()` return the current error or `NULL`. `OErrorSet()` always returns `NULL`.

**Notes.** The message is for people. Show it, log it, but do not parse it. A later error replaces the message, so read it right after the failing call.

The last error is not freed when its thread ends. Call `OErrorSet(NULL)` at the end of a thread that uses Coda-P.

```c
OErrorSet(Char_F("failed with code %d", 7));
printf("%s\n", OError());
```

See also: [`Error_F`](#error_f-oabort), [`CodaP_FromBlock`](#codap_fromblock)

### `Error_F`, `OAbort`

Record a formatted error, and fail.

```c
Error_F(format, ...);
OAbort(format, ...);
```

`Error_F()` formats a message like printf(3), records it with `OErrorSet()` and returns `NULL`. `OAbort()` is `return Error_F(...)`: it records the error and returns from the current function at once. Use `OAbort()` in a function that returns a pointer or an object. In spite of its name, it does not end the process.

**Returns.** `Error_F()` returns `NULL`.

See also: [`OError`](#oerror-oerrorobject-oerrorset)

## Files

### `Data_FromFile`

Read a whole file into a Data object.

```c
Data Data_FromFile(char *path);
```

Reads the regular file at `path`. The file must exist and be no larger than the object size limit of 16 MiB.

**Returns.** A new `Data` that the caller must release with `freeO()`, or `NULL` on error: the file does not exist, is not a regular file, is too big or cannot be read.

See also: [`Array_ToData`](#array_todata), [`FileMem_ToData`](#filemem_todata)

### `Array_ToData`

Join the elements of an array into one Data object.

```c
Data Array_ToData(Array array);
```

Copies the bytes of every element of `array`, in order, into one `Data`. The size of each element is its object size, `sizeO()`, so a `Char` contributes its terminating zero and any spare bytes after it. An element made with `Os()`, a string constant, is not supported. An empty array gives an empty `Data`.

**Returns.** A new `Data` that the caller must release with `freeO()`, or `NULL` if `array` is `NULL` or the total is over the object size limit.

```c
cleanO Array a = newO(Array);
Array_takeObject(a, Char_Value("ab"));
Array_takeObject(a, Char_Value("cd"));
cleanO Data d = Array_ToData(a);
printf("%d\n", (int)sizeO(d));
```

See also: [`Data_FromFile`](#data_fromfile), [`FileMem_array`](#filemem_array-filemem_flush)

### `FileMem_Open`

Open an in-memory file stream.

```c
FileMem FileMem_Open(Data optional);
```

Creates a `FileMem`, an object that collects text and bytes written to it with `oPrintf()`, `oWrite()` and `oPutc()`, and can be read with `oRead()` and `oGetc()`. It is what the writers use for `PLIST_ObjectStream`. If `optional` is not `NULL`, its bytes are the start of the file. The `FileMem` keeps its own reference to `optional`, so release yours as usual.

It holds at most 16 MiB. A write that would pass the limit returns -1 and sets an error, and so do all writes after it.

A `FileMem` responds to the six stream functions, which you call with `obj_()`: oPrintf(stream, format, ...) formats text and returns the number of bytes written. oWrite(stream, buffer, length) writes bytes and oPutc(stream, cc) one byte. oRead(stream, buffer, length) and oGetc(stream) read from the start. oTell(stream) returns the number of bytes the stream holds, which counts any data it was opened with. `File_protocol()` tests for them.

**Returns.** A new object that the caller must release with `freeO()`.

```c
cleanO FileMem fm = FileMem_Open(NULL);
obj_(oPrintf, fm, "n=%d", 5);
cleanO Data d = FileMem_ToData(fm);
printf("%.*s\n", (int)sizeO(d), (char *)d);
```

See also: [`FileMem_ToData`](#filemem_todata), [`FileMem_array`](#filemem_array-filemem_flush), [`FileMem_flush`](#filemem_array-filemem_flush), [`File_protocol`](#file_protocol), [`CodaP_toStream`](#codap_tostream)

### `FileMem_ToData`

Get everything written to a FileMem.

```c
Data FileMem_ToData(FileMem self);
```

Flushes `self` and joins all it holds into one `Data`.

**Returns.** A new `Data` that the caller must release with `freeO()`, or `NULL` if a write failed because it would pass the object size limit of 16 MiB.

See also: [`FileMem_Open`](#filemem_open), [`FileMem_array`](#filemem_array-filemem_flush)

### `FileMem_array`, `FileMem_flush`

Flush a FileMem, or get its chunks.

```c
Array FileMem_array(FileMem self);
void FileMem_flush(FileMem self);
```

`FileMem_flush()` moves the bytes still in the write buffer into the array of chunks. `FileMem_array()` flushes `self` and returns that array. The array belongs to the `FileMem`; do not release it.

**Returns.** `FileMem_array()` returns the `Array` of `Data` chunks. `FileMem_flush()` returns nothing.

See also: [`FileMem_Open`](#filemem_open), [`FileMem_ToData`](#filemem_todata)

### `File_protocol`

Test that an object can be used as a stream.

```c
bool File_protocol(Obj obj);
```

Tests that `obj` responds to all six stream functions: `oPrintf()`, `oWrite()`, `oPutc()`, `oGetc()`, `oRead()` and `oTell()`. An object that does, such as a `FileMem`, may be passed as the stream to a writer with `PLIST_ObjectStream`.

**Returns.** True if it does. Otherwise false, and `OError()` names the missing function.

See also: [`FileMem_Open`](#filemem_open), [`CodaP_toStream`](#codap_tostream)

### `file_Folder`

List the names in a folder.

```c
Array file_Folder(char *path);
```

Reads the folder at `path`. The names are returned in the order the system gives them, without `.` and `..`, and without the path.

**Returns.** A new `Array` of `Char` named `path`, that the caller must release with `freeO()`, or `NULL` if the folder cannot be opened.

**Notes.** If `path` starts with `!`, the name of the array gets a `\` before it, because an array whose name starts with `!` loads from Coda-C XML as a `Keyword`. Use `file_folder_name()` to get the path.

See also: [`file_folder_name`](#file_folder_name)

### `file_folder_name`

Get the path of an array that file_Folder made.

```c
char * file_folder_name(Array array);
```

Gives the path that `array` was made from, without the `\` that `file_Folder()` puts before a path that starts with `!`. It works also after the array was saved as Coda-C XML and loaded again.

**Returns.** The path, or `NULL` if `array` has no name. It is part of `array`: do not release it, and do not use it after `array` is released or gets another name.

See also: [`file_Folder`](#file_folder)

### `file_getCs`

Read a line from a FILE.

```c
int file_getCs(FILE *f, char *s, int mx);
```

Reads characters from `f` into `s` up to the end of the line, and stores a terminating zero. The newline is not stored. At most {mx}-1 characters are stored, and the rest of a long line is left to the next call.

**Returns.** The number of characters stored, or -1 at the end of the file when nothing was read.

## Flags

### `PList_chunk_set`, `PList_chunk`

Set or read the chunk-width field of a flag word.

```c
PList_chunk_set(n);
PList_chunk(flags);
```

`PList_chunk_set()` makes a flag value that sets the base-64 line width for `Data` to `n` characters. `n` is taken modulo 4096, so it is 0 to 4095, and 0 means do not wrap. The field is bits 51 to 62 of the flag word. `PList_chunk()` returns the width held in `flags`. No other flag changes the width.

**Returns.** `PList_chunk_set()` returns a flag value to combine with `|`. `PList_chunk()` returns the width as an int.

```c
long long f = PLIST_Apple | PList_chunk_set(76);
printf("%d %d\n", PList_chunk(f), PList_chunk(PLIST_Json));
```

See also: [`PList_formats`](#plist_formats-plist_oneformat-plist_hasreserved), [`PList_hasReserved`](#plist_formats-plist_oneformat-plist_hasreserved)

### `PList_formats`, `PList_oneFormat`, `PList_hasReserved`

Inspect the format bits of a flag word.

```c
PList_formats(flags);
PList_oneFormat(flags);
PList_hasReserved(flags);
```

`PList_formats()` returns the format bits of `flags`, bits 0 to 15. `PList_oneFormat()` is true when exactly one format bit is set. `PList_hasReserved()` is true when `flags` has a bit that Coda-P does not define, which every loader and writer rejects.

**Returns.** `PList_formats()` returns the format bits. The others return a true or false value.

```c
printf("%d %d %d\n", PList_oneFormat(PLIST_Json), PList_oneFormat(PLIST_Json | PLIST_Apple), PList_hasReserved(1LL << 21));
```

See also: [`PList_chunk_set`](#plist_chunk_set-plist_chunk), [`CodaP_toStream`](#codap_tostream)

## Keypaths

### `PList_getPath`

Get an item of a property list by its path.

```c
Obj PList_getPath(Obj root, const char *path);
```

Looks up `path` from the container `root`. A path is a slash and a name for each level, such as `/servers/0/port`. In a `Dictionary` the name is a key, in an `Array` it is an index from 0, and in a `Keyword` it is 0. The path `/` is `root` itself.

In a key, `\/` is a slash and `\\` is a backslash, so the key `a/b` is `/a\/b`. In C source each backslash is written twice.

**Returns.** The item, or `NULL` if it is not there. The item is borrowed: do not release it, and use `keepO()` to hold it longer than its container.

**Errors.** A key that is not there, an index that is not a number or is too large, a path that goes on after a value that is not a container, a path without a slash at the start, a `\` that is not before a slash or another `\`, or a `NULL` argument. `OError()` has the message. If the item is a null in an `Array`, the result is `NULL` and so is `OError()`.

```c
char *text = "{ servers: [ { name: 'a', port: 80 } ], 'x/y': 'slash' }";
cleanO Obj plist = CodaP_FromBlock((int)strlen(text), text, 0);
Obj port = PList_getPath(plist, "/servers/0/port");
if (port && isa_(port, Huge)) printf("%lld\n", *(Huge)port);
printf("%s\n", (char *)PList_getPath(plist, "/x\\/y"));
if (!PList_getPath(plist, "/servers/5")) printf("%s\n", OError());
```

See also: [`PList_takePath`](#plist_takepath), [`PList_removePath`](#plist_removepath), `Dictionary_subKey(3coda-c)`, `Array_subInt(3coda-c)`

### `PList_takePath`

Set an item of a property list by its path.

```c
bool PList_takePath(Obj root, const char *path, Obj obj);
```

Puts `obj` at `path` in the container `root`, and replaces the item that is there. `PList_getPath()` describes the path. In an `Array`, the name `+` or an index equal to the number of items appends. The containers on the way must exist.

The function takes over your reference to `obj`, also when it fails. Pass `keepO()` of an object that you want to keep.

If `obj` is `NULL`, an `Array` gets a null and a `Dictionary` loses the key, as with `Dictionary_takeKey()`. Use `JsonNull_Value()` for a null in a `Dictionary`.

**Returns.** True, or false on error. After an error nothing has changed, and `OError()` has the message.

**Errors.** The path `/`, a container on the way that is not there, a bad index, or a `NULL` `root` or `path`.

**Notes.** Do not put a container into itself: such a plist can't be saved and is never released.

```c
cleanO Dictionary plist = newO(Dictionary);
PList_takePath(plist, "/list", newO(Array));
PList_takePath(plist, "/list/+", Huge_Value(1));
PList_takePath(plist, "/list/+", Char_Value("two"));
PList_takePath(plist, "/list/0", Bool_Value(1));
if (!PList_takePath(plist, "/none/x", Huge_Value(3))) printf("%s\n", OError());
Json_toStream(stdout, plist, 0);
printf("\n");
```

See also: [`PList_getPath`](#plist_getpath), [`PList_removePath`](#plist_removepath), `Dictionary_takeKey(3coda-c)`

### `PList_removePath`

Remove an item of a property list by its path.

```c
bool PList_removePath(Obj root, const char *path);
```

Removes the item at `path` from its `Dictionary` or `Array` in `root`, and releases it. `PList_getPath()` describes the path. Items of an `Array` after it move down by one.

**Returns.** True if an item was removed. False if there was nothing to remove or on error. If only the last key of the path is not there, `OError()` is `NULL`; after an error it has the message.

**Errors.** The path `/`, a container on the way that is not there, a bad index, the item of a `Keyword`, or a `NULL` argument.

```c
char *text = "{ a: [1, 2, 3], b: 4 }";
cleanO Obj plist = CodaP_FromBlock((int)strlen(text), text, 0);
PList_removePath(plist, "/a/0");
PList_removePath(plist, "/b");
if (!PList_removePath(plist, "/b") && !OError()) printf("no b\n");
Json_toStream(stdout, plist, 0);
printf("\n");
```

See also: [`PList_getPath`](#plist_getpath), [`PList_takePath`](#plist_takepath), `Dictionary_removeKey(3coda-c)`, `Array_removeAt(3coda-c)`

## Loading

### `CodaP_FromBlock`

Load a property list from memory, detecting its format.

```c
Obj CodaP_FromBlock(int count, pointer block, uhuge flags);
```

Parses `count` bytes at `block` as an XML, JSON or binary property list and returns the new object. The format is chosen from the first bytes. The text `bplist0` means Apple binary. After an optional byte-order mark, white space and comments, a `<` means XML and a `{` or `[` means JSON. Anything else is tried as JSON, so a bare string or number loads.

The format bits of `flags` are the set of formats that may be read, and none means all three. YAML, TOML and NeXTSTEP text need `CodaAny_FromBlock()`. If the format found is not in the set, the call fails; it never falls back to another format. The other flags narrow the parsing, for example `PLIST_Strict` and `PLIST_NoTrailing`. See coda-p-flags(7).

The block is not modified and does not need a terminator. Its size is not limited here, only by `CodaP_Load()`.

**Returns.** A new object that the caller must release with `freeO()`, or `NULL` on error. After an error, `OError()` has the message. `PList_lastLoadType()` returns the format that was read.

**Errors.** A `NULL` `block`, unknown flag bits, a format that is not allowed, malformed input, nesting deeper than 100 levels, or more than 1,048,576 nodes.

```c
char *text = "{ name: 'tea', cups: 3, // JSON5 is accepted\n  tags: ['a','b'] }";
cleanO Obj plist = CodaP_FromBlock((int)strlen(text), text, 0);
if (!plist) { printf("failed: %s\n", OError()); return 1; }
printf("%s with %d keys\n", kindO(plist), (int)Dictionary_count(plist));
```

See also: [`CodaP_Load`](#codap_load), [`CodaAny_FromBlock`](#codaany_fromblock-codaany_load), [`PList_FromBlock`](#plist_fromblock), [`Json_FromBlock`](#json_fromblock), [`ABin_FromBlock`](#abin_fromblock), [`PList_lastLoadType`](#plist_lastloadtype-plist_set_lastloadtype), [`CodaP_toStream`](#codap_tostream)

### `CodaP_Load`

Load a property list from a file, detecting its format.

```c
Obj CodaP_Load(char *file, uhuge flags);
```

Reads the whole file at `file` and passes it to `CodaP_FromBlock()` with `flags`. The format is detected from the contents, not from the file name.

The file is limited to 16 MiB.

**Returns.** A new object that the caller must release with `freeO()`, or `NULL` on error. After an error, `OError()` has the message.

**Errors.** The file cannot be read, is larger than 16 MiB, or fails to parse as an allowed format.

```c
cleanO Obj plist = CodaP_Load("/nonexistent/file.plist", PLIST_Stricter);
printf("%s\n", plist ? "loaded" : "not loaded");
```

See also: [`CodaP_FromBlock`](#codap_fromblock), [`CodaP_Loader`](#codap_loader), [`PList_Load`](#plist_load), [`Json_Load`](#json_load), [`ABin_Load`](#abin_load), [`CodaP_save`](#codap_save)

### `CodaP_Loader`

Load a file with a block loader of your choice.

```c
Obj CodaP_Loader(char *file, uhuge flags, Obj (*FromBlock)(int count,pointer block,uhuge flags));
```

Reads the whole file at `file` and passes the bytes to `FromBlock`, which has the same signature as `CodaP_FromBlock()`. `CodaP_Load()`, `PList_Load()`, `Json_Load()` and `ABin_Load()` are this function with a fixed loader. Use it to wrap a loader of your own.

**Returns.** What `FromBlock` returns, or `NULL` if the file cannot be read.

See also: [`CodaP_Load`](#codap_load), [`PList_Load`](#plist_load), [`Json_Load`](#json_load), [`ABin_Load`](#abin_load)

### `PList_FromBlock`

Load an XML property list from memory.

```c
Obj PList_FromBlock(int count, pointer block, uhuge flags);
```

Parses `count` bytes at `block` as XML. The root tag decides the dialect: `<plist>` is Apple and `<codalist>` is Coda-C. The dialect must be in the allowed set given by the format bits of `flags`. With none set, both are allowed. Input in another format is refused and is not passed on to another loader.

Strings and keys in a `<codalist>` can hold any byte but NUL, and load exactly as they are. In a `<plist>` they must be UTF-8. UTF-16 text that starts with a byte order mark is converted to UTF-8 first.

Flag bits that are not defined are an error. `PLIST_Strict` makes duplicate keys an error; without it the last one wins. `PLIST_NoTrailing` rejects anything but white space after the closing root tag.

**Returns.** A new object that the caller must release with `freeO()`, or `NULL` on error.

**Errors.** Unknown flag bits, a dialect that is not allowed, malformed XML (the message has a line number), invalid UTF-8 in Apple XML or a nesting depth over 100.

See also: [`CodaP_FromBlock`](#codap_fromblock), [`PList_Load`](#plist_load), [`Json_FromBlock`](#json_fromblock), [`ABin_FromBlock`](#abin_fromblock), [`PList_toStream`](#plist_tostream)

### `PList_Load`

Load an XML property list from a file.

```c
Obj PList_Load(char *file, uhuge flags);
```

Reads the file at `file` and calls `PList_FromBlock()` with `flags`.

**Returns.** A new object that the caller must release with `freeO()`, or `NULL` on error.

See also: [`PList_FromBlock`](#plist_fromblock), [`CodaP_Loader`](#codap_loader), [`CodaP_Load`](#codap_load)

### `Json_FromBlock`

Load a JSON or JSON5 property list from memory.

```c
Obj Json_FromBlock(int count, pointer block, uhuge flags);
```

Parses `count` bytes at `block` as JSON. Unless `PLIST_Strict` is set, JSON5 is accepted: comments, single-quoted and unquoted keys and strings, and trailing commas. A plist that is a single leaf, such as a string or number, is valid.

The one-key dictionaries `{ "CF$Data": "..." }`, `{ "CF$Date": "..." }` and `{ "CF$UID": n }` load as `Data`, `DateString` and `HugeUID`. If the text is not base64 or a date, the dictionary is kept as it is. `PLIST_Strict` turns that conversion off. Integers load as `Huge` and other numbers as `Real`.

`PLIST_NoTrailing` rejects anything but white space and a comment after the top-level value. With `PLIST_Strict` a trailing comment is rejected too.

**Returns.** A new object that the caller must release with `freeO()`, or `NULL` on error.

**Errors.** Unknown flag bits, the JSON format not being in the allowed set, a syntax error (the message has a line number) or a nesting depth over 100.

```c
char *text = "{\"n\": 1, \"x\": 2.5, \"s\": \"hi\"}";
cleanO Obj plist = Json_FromBlock((int)strlen(text), text, 0);
printf("%s %s %s\n", kindO(Dictionary_subKey(plist, "n")), kindO(Dictionary_subKey(plist, "x")), kindO(Dictionary_subKey(plist, "s")));
```

See also: [`CodaP_FromBlock`](#codap_fromblock), [`Json_Load`](#json_load), [`PList_FromBlock`](#plist_fromblock), [`ABin_FromBlock`](#abin_fromblock), [`Json_toStream`](#json_tostream)

### `Json_Load`

Load a JSON property list from a file.

```c
Obj Json_Load(char *file, uhuge flags);
```

Reads the file at `file` and calls `Json_FromBlock()` with `flags`.

**Returns.** A new object that the caller must release with `freeO()`, or `NULL` on error.

See also: [`Json_FromBlock`](#json_fromblock), [`CodaP_Loader`](#codap_loader), [`CodaP_Load`](#codap_load)

### `ABin_FromBlock`

Load an Apple binary property list from memory.

```c
Obj ABin_FromBlock(int count, pointer block, uhuge flags);
```

Parses `count` bytes at `block` as an Apple binary property list (`bplist0`). Offsets, object counts, references and nesting are checked, and reference cycles are refused. An object referred to more than 60,000 times is copied instead of shared, so the result can always be freed.

If a dictionary has the same key twice, the first value is kept, as in Apple's loader. `PLIST_Strict` makes it an error.

The flags must name no format other than `PLIST_Binary`, and undefined bits are an error.

**Returns.** A new object that the caller must release with `freeO()`, or `NULL` on error.

**Errors.** Unknown flag bits, a bad header or trailer, an offset or reference outside the block, a dictionary key that is not a string, a cycle, nesting deeper than 100 levels, more than 1,048,576 nodes, or more than 256 MiB of strings and data.

See also: [`CodaP_FromBlock`](#codap_fromblock), [`ABin_Load`](#abin_load), [`PList_FromBlock`](#plist_fromblock), [`Json_FromBlock`](#json_fromblock), [`ABin_toStream`](#abin_tostream)

### `ABin_Load`

Load an Apple binary property list from a file.

```c
Obj ABin_Load(char *file, uhuge flags);
```

Reads the file at `file` and calls `ABin_FromBlock()` with `flags`.

**Returns.** A new object that the caller must release with `freeO()`, or `NULL` on error.

See also: [`ABin_FromBlock`](#abin_fromblock), [`CodaP_Loader`](#codap_loader), [`CodaP_Load`](#codap_load)

### `CodaAny_FromBlock`, `CodaAny_Load`

Load a property list in any format, YAML, TOML and NeXTSTEP text included.

```c
Obj CodaAny_FromBlock(int count, pointer block, uhuge flags);
Obj CodaAny_Load(char *file, uhuge flags);
```

`CodaAny_FromBlock()` is `CodaP_FromBlock()` for all seven formats: it picks the format with `CodaAny_Detect()` and runs only that loader, so an error message is about the right format. `CodaAny_Load()` does the same with the contents of the file `file`.

The format bits of `flags` are the set of formats that may be read, and none means all of them. With exactly one of `PLIST_Yaml`, `PLIST_Toml` and `PLIST_NextStep`, that loader gets the text whatever it looks like. `PLIST_CSource` alone is an error, because C source can only be saved.

INI is never detected, because most INI files look like TOML. The text is read as INI only if `PLIST_INI` is the one format bit; next to others it does nothing.

**Returns.** A new object that the caller must release with `freeO()`, or `NULL` on error. `PList_lastLoadType()` returns the format that was read.

**Errors.** Unknown flag bits, a format that is not allowed, and the errors of the loader.

```c
char *text = "cups: 3\ntags: [a, b]\n";
cleanO Obj plist = CodaAny_FromBlock((int)strlen(text), text, 0);
printf("%s %d\n", kindO(plist), PList_lastLoadType() == PLIST_Yaml);
```

See also: [`CodaAny_Detect`](#codaany_detect), [`CodaAny_toStream`](#codaany_tostream-codaany_save), [`CodaP_FromBlock`](#codap_fromblock), [`Yaml_FromBlock`](#yaml_fromblock-yaml_load), [`Toml_FromBlock`](#toml_fromblock-toml_load), [`NextStep_FromBlock`](#nextstep_fromblock-nextstep_load), [`INI_FromBlock`](#ini_fromblock-ini_load), [`PList_lastLoadType`](#plist_lastloadtype-plist_set_lastloadtype)

### `CodaAny_Detect`

Tell the format of a property list without loading it.

```c
uhuge CodaAny_Detect(int count, pointer block);
```

Looks at the start of the `count` bytes at `block` and returns the format they most likely are. The text is not checked, so loading can still fail.

XML is always `PLIST_Apple`, because only the loader sees which XML it is. Text that looks like none of the others is `PLIST_Json`. INI is never the answer, see `INI_FromBlock()`.

**Returns.** One of `PLIST_Apple`, `PLIST_Binary`, `PLIST_Json`, `PLIST_Yaml`, `PLIST_Toml` and `PLIST_NextStep`.

```c
char *text = "{ isa = PBXGroup; }";
printf("%d\n", CodaAny_Detect((int)strlen(text), text) == PLIST_NextStep);
```

See also: [`CodaAny_FromBlock`](#codaany_fromblock-codaany_load)

### `Yaml_FromBlock`, `Yaml_Load`

Load a YAML file.

```c
Obj Yaml_FromBlock(int count, pointer block, uhuge flags);
Obj Yaml_Load(char *file, uhuge flags);
```

`Yaml_FromBlock()` parses `count` bytes at `block` as YAML 1.2, and `Yaml_Load()` reads the file `file`. Only the first document is loaded, and `PLIST_NoTrailing` makes a second one an error. With `YAML_AllDocs` every document is loaded, and the result is always an `Array` with one item per document. An alias refers to the same object as its anchor. A key must be a string.

A `!!binary` value loads as `Data`, and a full date and time as `DateString`. Unless `PLIST_Strict` is set, `<<` merges maps, and the one-key dictionaries `CF$Data`, `CF$Date` and `CF$UID` are converted as in JSON. With it, duplicate keys are an error.

A value with a custom tag loads as a `Keyword`: the word is the tag, and the item is the value without it. `!Ref B` is the same as `Keyword_Value("!Ref",B)`, and the item can also be an `Array` or a `Dictionary`.

If `flags` names formats, `PLIST_Yaml` must be one of them.

**Returns.** A new object that the caller must release with `freeO()`, or `NULL` on error.

**Errors.** Bad flags, a syntax error (the message has a line number), a custom tag on a key, an escaped NUL, invalid UTF-8, nesting deeper than 100 levels or more than 1,048,576 nodes.

```c
char *text = "base: &b {x: 1}\nmore:\n  <<: *b\n  y: 2.5\n";
cleanO Obj plist = Yaml_FromBlock((int)strlen(text), text, 0);
Obj more = Dictionary_subKey(plist, "more");
printf("%d %s\n", (int)Dictionary_count(more), kindO(Dictionary_subKey(more, "y")));
```

See also: [`CodaAny_FromBlock`](#codaany_fromblock-codaany_load), [`Yaml_toStream`](#yaml_tostream-yaml_save), [`Json_FromBlock`](#json_fromblock)

### `Toml_FromBlock`, `Toml_Load`

Load a TOML file.

```c
Obj Toml_FromBlock(int count, pointer block, uhuge flags);
Obj Toml_Load(char *file, uhuge flags);
```

`Toml_FromBlock()` parses `count` bytes at `block` as TOML 1.1, and `Toml_Load()` reads the file `file`. `PLIST_Strict` allows only TOML 1.0.

A date and time with a zone loads as a `DateString` in UTC, without the fraction of the second. Dates and times without a zone load as strings. The one-key tables `CF$Data`, `CF$Date`, `CF$UID` and `CF$Null` are converted, unless `PLIST_Strict` is set.

If `flags` names formats, `PLIST_Toml` must be one of them.

**Returns.** A new `Dictionary` that the caller must release with `freeO()`, or `NULL` on error.

**Errors.** Bad flags, a syntax error (the message has a line number), a key that is defined twice, an escaped NUL, invalid UTF-8, nesting deeper than 100 levels or more than 1,048,576 nodes.

```c
char *text = "[tea]\ncups = 3\n";
cleanO Obj plist = Toml_FromBlock((int)strlen(text), text, 0);
Huge cups = Dictionary_subKey(Dictionary_subKey(plist, "tea"), "cups");
printf("%lld\n", *cups);
```

See also: [`CodaAny_FromBlock`](#codaany_fromblock-codaany_load), [`Toml_toStream`](#toml_tostream-toml_save)

### `NextStep_FromBlock`, `NextStep_Load`

Load a NeXTSTEP (OpenStep) property list.

```c
Obj NextStep_FromBlock(int count, pointer block, uhuge flags);
Obj NextStep_Load(char *file, uhuge flags);
```

`NextStep_FromBlock()` parses `count` bytes at `block` as a NeXTSTEP text property list, such as an Xcode `project.pbxproj`, and `NextStep_Load()` reads the file `file`. A `.strings` file, which has no outer braces, loads as a `Dictionary`. UTF-16 text that starts with a byte order mark, as in many `.strings` files, is converted to UTF-8 first.

Every word is a string, with or without quotes, so numbers load as `Char`. `<0fbd77>` loads as `Data`. GNUstep's typed values, such as `<*I5>`, are accepted unless `PLIST_Strict` is set. With it, duplicate keys and a missing last semicolon are errors too.

If `flags` names formats, `PLIST_NextStep` must be one of them.

**Returns.** A new object that the caller must release with `freeO()`, or `NULL` on error.

**Errors.** Bad flags, a syntax error (the message has a line number), an escaped NUL, invalid UTF-8, nesting deeper than 100 levels or more than 1,048,576 nodes.

```c
char *text = "{ version = 1.10; }";
cleanO Obj plist = NextStep_FromBlock((int)strlen(text), text, 0);
printf("%s\n", (Char)Dictionary_subKey(plist, "version"));
```

See also: [`CodaAny_FromBlock`](#codaany_fromblock-codaany_load), [`NextStep_toStream`](#nextstep_tostream-nextstep_save)

### `INI_FromBlock`, `INI_Load`

Load an INI file.

```c
Obj INI_FromBlock(int count, pointer block, uhuge flags);
Obj INI_Load(char *file, uhuge flags);
```

`INI_FromBlock()` parses `count` bytes at `block` as INI, and `INI_Load()` reads the file `file`. Each `[section]` is a `Dictionary` in the top one, which also holds the keys before the first section. A section that comes twice is one section. INI cannot be saved.

Every value is a string, without the white space around it and without a pair of quotes around all of it. A `\` is an ordinary character. A line that starts with `;` or `#` is a comment; after a value it is part of the value.

A line after a key that is indented more than the key is one more line of its value, as in Python's `configparser`. The lines are joined with a line feed, also if they hold a `=` or start with `[`. Empty lines inside the value are kept, and comment lines are left out. Keys that are all indented by the same amount are separate keys.

With `INI_Typed` a value without quotes that is a number as JSON writes it loads as `Huge` or `Real`, and `true` or `false`, in any letter case, as `Bool`. All others stay strings, such as `01234`, `0x1F`, `yes` and a number that is out of range.

For a key that comes twice in a section the last value wins, or it is an error if `PLIST_Strict` is set. If `flags` names formats, `PLIST_INI` must be one of them.

**Returns.** A new `Dictionary` that the caller must release with `freeO()`, or `NULL` on error.

**Errors.** Bad flags, a line without `=`, a bad section line, a section with the name of a key at the top, a control character, text that is not UTF-8 (each of these with a line number), or more than 1,048,576 nodes.

```c
char *text = "[server]\nport = 8080\nzip = 01234\n";
cleanO Obj plain = INI_FromBlock((int)strlen(text), text, 0);
cleanO Obj typed = INI_FromBlock((int)strlen(text), text, INI_Typed);
printf("%s %s\n", kindO(Dictionary_subKey(Dictionary_subKey(plain, "server"), "port")),
	kindO(Dictionary_subKey(Dictionary_subKey(plain, "server"), "zip")));
printf("%s %s\n", kindO(Dictionary_subKey(Dictionary_subKey(typed, "server"), "port")),
	kindO(Dictionary_subKey(Dictionary_subKey(typed, "server"), "zip")));
```

See also: [`CodaAny_FromBlock`](#codaany_fromblock-codaany_load), [`Toml_FromBlock`](#toml_fromblock-toml_load)

### `PList_lastLoadType`, `PList_set_lastLoadType`

The format of the last successful load.

```c
huge PList_lastLoadType(void);
void PList_set_lastLoadType(huge flag);
```

`PList_lastLoadType()` returns the format bit of the last property list that a loader read: `PLIST_Coda_C`, `PLIST_Apple`, `PLIST_Binary`, `PLIST_Json`, `PLIST_Yaml`, `PLIST_Toml`, `PLIST_NextStep` or `PLIST_INI`. `PList_set_lastLoadType()` sets it. The loaders do that themselves, so you rarely need it.

**Returns.** The format bit.

**Notes.** The value is kept per thread, so a load in one thread does not change what another thread sees.

See also: [`CodaP_FromBlock`](#codap_fromblock), [`PList_FromBlock`](#plist_fromblock)

## Saving

### `CodaP_toStream`

Write a property list to a stream in the chosen format.

```c
Obj CodaP_toStream(Obj stream, Obj container, uhuge flags);
```

Writes `container` to `stream` in the format named by the format bit in `flags`. With no format bit the output is JSON. The formats are XML, JSON and binary; `CodaAny_toStream()` has the others too. `stream` is a `FILE *`, unless `PLIST_ObjectStream` is set, when it is a Coda-C object that responds to `oPrintf()`, such as the result of `FileMem_Open()`.

Numbers always use a period as the decimal point, whatever locale the program has set.

Undefined flag bits are an error. A flag word that names more than one format is an error in the format-specific writers.

**Returns.** A non-NULL value on success, or `NULL` on error.

**Errors.** A `NULL` `container`, unknown flag bits, a value that cannot be written in the format (see PLIST_Strict), nesting deeper than 100 levels, more than 1,048,576 nodes, output over 16 MiB, or a write that the stream reports as failed. Bad flags are rejected before anything is written. Other errors can leave part of the output in the stream.

```c
cleanO Obj plist = Json_FromBlock(7, "[1,2,3]", 0);
cleanO FileMem fm = FileMem_Open(NULL);
if (CodaP_toStream(fm, plist, PLIST_ObjectStream | PLIST_Json)) {
	cleanO Data d = FileMem_ToData(fm);
	printf("%.*s\n", (int)Data_count(d), (char *)d);
	}
```

See also: [`CodaP_save`](#codap_save), [`PList_toStream`](#plist_tostream), [`Json_toStream`](#json_tostream), [`ABin_toStream`](#abin_tostream), [`CodaP_FromBlock`](#codap_fromblock)

### `CodaP_save`

Write a property list to a file in the chosen format.

```c
Obj CodaP_save(char *file, Obj cntr, uhuge flags);
```

Writes `cntr` to the file `file` in the format named by the format bit in `flags`, or as JSON if there is none. The output is built in memory first, then written.

The file is not written to a temporary name and renamed, so a crash or full disk during the final write can leave a truncated file.

**Returns.** A non-NULL value on success, or `NULL` on error.

**Errors.** The same as `CodaP_toStream()`, and a file that cannot be opened or written.

See also: [`CodaP_toStream`](#codap_tostream), [`CodaP_saver`](#codap_saver), [`PList_save`](#plist_save), [`Json_save`](#json_save), [`ABin_save`](#abin_save), [`CodaP_Load`](#codap_load)

### `CodaP_saver`

Write a file with a stream writer of your choice.

```c
Obj CodaP_saver(char *file, Obj container, uhuge flags, Obj (*toStream)(Obj stream,Obj container,uhuge flags));
```

Calls `toStream`, which has the same signature as `CodaP_toStream()`, with a memory stream and `cntr`, then writes the result to `file`. `CodaP_save()`, `PList_save()`, `Json_save()` and `ABin_save()` are this function with a fixed writer. `PLIST_ObjectStream` is set for you.

**Returns.** A non-NULL value on success, or `NULL` on error.

See also: [`CodaP_save`](#codap_save), [`PList_save`](#plist_save), [`Json_save`](#json_save), [`ABin_save`](#abin_save)

### `PList_toStream`

Write an XML property list to a stream.

```c
Obj PList_toStream(Obj stream, Obj container, uhuge flags);
```

Writes `container` as XML to `stream`. With `PLIST_Apple` set the output is an Apple `<plist>`. Otherwise it is a Coda-C `<codalist>`. Setting both dialect bits, any other format bit, or an undefined bit is an error, and nothing is written.

Dictionary keys are written in the order they were added, or sorted if `PLIST_SortKeys` is set. The XML options in coda-p-flags(7) change the header and layout.

Coda-C XML keeps any C string exactly, UTF-8 or not, in values and in keys. It is the only format that can load such a string back. Apple XML refuses text that is not UTF-8. The `<?xml version="1.0" encoding="UTF-8"?>` line is written for Apple XML only, unless `PLIST_NoEncoding` is set.

A null is written as `{ CF$Null: true }` and a set as an array in Apple XML, or refused if `PLIST_Strict` is set. A `Float` cannot be written.

**Returns.** A non-NULL value on success, or `NULL` on error.

**Errors.** Bad flags, invalid UTF-8 in Apple XML, a type XML cannot hold, nesting over 100 levels, more than 1,048,576 nodes, or a write that the stream reports as failed.

See also: [`CodaP_toStream`](#codap_tostream), [`PList_save`](#plist_save), [`Json_toStream`](#json_tostream), [`ABin_toStream`](#abin_tostream), [`PList_FromBlock`](#plist_fromblock)

### `PList_save`

Write an XML property list to a file.

```c
Obj PList_save(char *file, Obj cntr, uhuge flags);
```

Writes `cntr` as XML to the file `file` using `PList_toStream()` with `flags`.

**Returns.** A non-NULL value on success, or `NULL` on error.

See also: [`PList_toStream`](#plist_tostream), [`CodaP_saver`](#codap_saver), [`CodaP_save`](#codap_save)

### `Json_toStream`

Write a JSON property list to a stream.

```c
Obj Json_toStream(Obj stream, Obj container, uhuge flags);
```

Writes `container` as JSON to `stream`. A `Data`, `DateString` or `HugeUID` is written as a one-key dictionary (`CF$Data`, `CF$Date`, `CF$UID`), or refused if `PLIST_Strict` is set. A real with a whole value is written without a decimal point and loads back as an integer. NaN and infinities cannot be written. An integer wider than 64 bits is written in hexadecimal.

`JSON_Pretty`, `JSON_NoEscapeSlash`, `JSON_HTML` and `JSON5_NoEscLF` change the layout, as described in coda-p-flags(7). Another format's bit, or an undefined bit, is an error and nothing is written.

**Returns.** A non-NULL value on success, or `NULL` on error.

**Errors.** Bad flags, a value JSON cannot hold, a string over 16 MiB after escaping, nesting over 100 levels, more than 1,048,576 nodes, or a write that the stream reports as failed.

See also: [`CodaP_toStream`](#codap_tostream), [`Json_save`](#json_save), [`PList_toStream`](#plist_tostream), [`ABin_toStream`](#abin_tostream), [`Json_FromBlock`](#json_fromblock)

### `Json_save`

Write a JSON property list to a file.

```c
Obj Json_save(char *file, Obj cntr, uhuge flags);
```

Writes `cntr` as JSON to the file `file` using `Json_toStream()` with `flags`.

**Returns.** A non-NULL value on success, or `NULL` on error.

See also: [`Json_toStream`](#json_tostream), [`CodaP_saver`](#codap_saver), [`CodaP_save`](#codap_save)

### `ABin_toStream`

Write an Apple binary property list to a stream.

```c
Obj ABin_toStream(Obj stream, Obj container, uhuge flags);
```

Writes `container` as an Apple binary property list to `stream`. Equal strings and integers are stored once and referred to by index. `BINARY_NoComp` turns that off, and `BINARY_MaxComp` also shares equal booleans, reals, data, floats and nulls. Strings are written as ASCII when possible and as UTF-16 otherwise.

Another format's bit, or an undefined bit, is an error and nothing is written. The output is limited to 16 MiB.

**Returns.** A non-NULL value on success, or `NULL` on error.

**Errors.** Bad flags, a type binary plists cannot hold, nesting over 100 levels, more than 1,048,576 nodes, output over 16 MiB, or a write that the stream reports as failed.

See also: [`CodaP_toStream`](#codap_tostream), [`ABin_save`](#abin_save), [`PList_toStream`](#plist_tostream), [`Json_toStream`](#json_tostream), [`ABin_FromBlock`](#abin_fromblock)

### `ABin_save`

Write an Apple binary property list to a file.

```c
Obj ABin_save(char *file, Obj cntr, uhuge flags);
```

Writes `cntr` as an Apple binary property list to the file `file` using `ABin_toStream()` with `flags`.

**Returns.** A non-NULL value on success, or `NULL` on error.

See also: [`ABin_toStream`](#abin_tostream), [`CodaP_saver`](#codap_saver), [`CodaP_save`](#codap_save)

### `CodaAny_toStream`, `CodaAny_save`

Write a property list in any format, YAML, TOML, NeXTSTEP text and C source included.

```c
Obj CodaAny_toStream(Obj stream, Obj container, uhuge flags);
Obj CodaAny_save(char *file, Obj cntr, uhuge flags);
```

`CodaAny_toStream()` writes `container` to `stream` in the format named by the format bit in `flags`, or as JSON if there is none. `CodaAny_save()` writes to the file `file`. `stream` is a `FILE *`, or with `PLIST_ObjectStream` an object that responds to `oPrintf()`.

C source needs a name for its function. `CodaAny_save()` makes it from the file name with `CSource_funName()`, and `CodaAny_toStream()` uses `new_plist`. To choose the name, use `CSource_save()`.

**Returns.** A non-NULL value on success, or `NULL` on error.

**Errors.** Unknown flag bits, more than one format, `PLIST_INI`, which can only be loaded, and the errors of the writer.

```c
cleanO Obj plist = Json_FromBlock(7, "{a:[1]}", 0);
cleanO FileMem fm = FileMem_Open(NULL);
if (CodaAny_toStream(fm, plist, PLIST_ObjectStream | PLIST_NextStep)) {
	cleanO Data d = FileMem_ToData(fm);
	printf("%.*s", (int)Data_count(d), (char *)d);
	}
```

See also: [`CodaAny_FromBlock`](#codaany_fromblock-codaany_load), [`CodaP_toStream`](#codap_tostream), [`Yaml_toStream`](#yaml_tostream-yaml_save), [`Toml_toStream`](#toml_tostream-toml_save), [`NextStep_toStream`](#nextstep_tostream-nextstep_save), [`CSource_toStream`](#csource_tostream-csource_save-csource_funname)

### `Yaml_toStream`, `Yaml_save`

Write a YAML file.

```c
Obj Yaml_toStream(Obj stream, Obj container, uhuge flags);
Obj Yaml_save(char *file, Obj cntr, uhuge flags);
```

`Yaml_toStream()` writes `container` as YAML to `stream`, and `Yaml_save()` to the file `file`. Keys are written in the order they were added, or sorted if `PLIST_SortKeys` is set. A string that a YAML reader could take for something else gets quotes, and text of several lines is written as a `|` block. `Data` is written as `!!binary`.

A `Keyword` whose word is a custom tag, such as `!Ref`, is written as the tag and its item. Any other word is an error.

With `YAML_AllDocs` `container` must be an `Array`, and each item is written as a document of its own.

A `HugeUID` is written as `{CF$UID: n}` and a set as a sequence, or refused if `PLIST_Strict` is set. `flags` must not name a format other than `PLIST_Yaml`.

**Returns.** A non-NULL value on success, or `NULL` on error.

**Errors.** Bad flags, a type that cannot be written, invalid UTF-8, nesting over 100 levels, more than 1,048,576 nodes, or a write that the stream reports as failed.

```c
cleanO Obj plist = Json_FromBlock(27, "{a:1,b:['no',2.5],c:'x\\ny'}", 0);
cleanO FileMem fm = FileMem_Open(NULL);
if (Yaml_toStream(fm, plist, PLIST_ObjectStream)) {
	cleanO Data d = FileMem_ToData(fm);
	printf("%.*s", (int)Data_count(d), (char *)d);
	}
```

See also: [`CodaAny_toStream`](#codaany_tostream-codaany_save), [`Yaml_FromBlock`](#yaml_fromblock-yaml_load)

### `Toml_toStream`, `Toml_save`

Write a TOML file.

```c
Obj Toml_toStream(Obj stream, Obj container, uhuge flags);
Obj Toml_save(char *file, Obj cntr, uhuge flags);
```

`Toml_toStream()` writes `container`, which must be a `Dictionary`, as TOML to `stream`, and `Toml_save()` to the file `file`. In each table the plain values come first and then the tables inside it. Apart from that, keys are written in the order they were added, or sorted if `PLIST_SortKeys` is set.

TOML has no null, uid or data. They are written as the one-key tables `CF$Null`, `CF$UID` and `CF$Data`, and a set as an array, or refused if `PLIST_Strict` is set. `flags` must not name a format other than `PLIST_Toml`.

**Returns.** A non-NULL value on success, or `NULL` on error.

**Errors.** Bad flags, a top object that is not a `Dictionary`, a type that cannot be written, invalid UTF-8, nesting over 100 levels, more than 1,048,576 nodes, or a write that the stream reports as failed.

```c
cleanO Obj plist = Json_FromBlock(20, "{t:{x:true},a:[1,2]}", 0);
cleanO FileMem fm = FileMem_Open(NULL);
if (Toml_toStream(fm, plist, PLIST_ObjectStream)) {
	cleanO Data d = FileMem_ToData(fm);
	printf("%.*s", (int)Data_count(d), (char *)d);
	}
```

See also: [`CodaAny_toStream`](#codaany_tostream-codaany_save), [`Toml_FromBlock`](#toml_fromblock-toml_load)

### `NextStep_toStream`, `NextStep_save`

Write a NeXTSTEP (OpenStep) property list as Xcode does.

```c
Obj NextStep_toStream(Obj stream, Obj container, uhuge flags);
Obj NextStep_save(char *file, Obj cntr, uhuge flags);
```

`NextStep_toStream()` writes `container` as NeXTSTEP text to `stream`, and `NextStep_save()` to the file `file`. The first line, tabs, quotes and commas are as in the files that Xcode writes. Keys are written in the order they were added, or sorted if `PLIST_SortKeys` is set.

The format has only strings and data. A number, a `DateString` and a `Bool` (`YES` or `NO`) are written as text, and load as strings. A null and a `HugeUID` are written as one-key dictionaries and a set as an array, or refused if `PLIST_Strict` is set. `flags` must not name a format other than `PLIST_NextStep`.

With `NextStep_Strings` the text is that of a `.strings` file: one `"key" = "value";` line per key, without the outer braces and the first line, and with quotes around every key and value. `container` must be a `Dictionary`, and an `Array`, a `Dictionary`, a null or a `HugeUID` in it is an error. An empty `Dictionary` makes an empty file, which the loader refuses.

**Returns.** A non-NULL value on success, or `NULL` on error.

**Errors.** Bad flags, a type that cannot be written, invalid UTF-8, nesting over 100 levels, more than 1,048,576 nodes, or a write that the stream reports as failed.

See also: [`CodaAny_toStream`](#codaany_tostream-codaany_save), [`NextStep_FromBlock`](#nextstep_fromblock-nextstep_load)

### `CSource_toStream`, `CSource_save`, `CSource_funName`

Write C source that makes a property list.

```c
Obj CSource_toStream(Obj stream, Obj container, char *name, uhuge flags);
Obj CSource_save(char *file, Obj cntr, char *name, uhuge flags);
Char CSource_funName(char *file);
```

`CSource_toStream()` writes a C file to `stream` with a function `Obj name(void)`. Each call of that function makes a new copy of `container`, which the caller releases with `freeO()`. `name` must be a C name. `CSource_save()` writes to the file `file`. If the property list is large, the file has several functions.

`CSource_funName()` makes a name from a file name: `src/my-set.c` gives `my_set_plist`, and `NULL` gives `new_plist`.

Every class keeps its type. C source cannot be loaded; compile it, and link it with Coda-P and Coda-C. `flags` must not name a format other than `PLIST_CSource`.

**Returns.** `CSource_toStream()` and `CSource_save()` return a non-NULL value on success, or `NULL` on error. `CSource_funName()` returns a new `Char` that the caller must release with `freeO()`.

**Errors.** Bad flags, a `name` that is not a C name, a class that cannot be written, nesting over 100 levels, more than 1,048,576 nodes, or a write that the stream reports as failed.

```c
cleanO Obj plist = Json_FromBlock(5, "{a:1}", 0);
cleanO Char name = CSource_funName("src/my-set.c");
cleanO FileMem fm = FileMem_Open(NULL);
if (CSource_toStream(fm, plist, name, PLIST_ObjectStream)) {
	cleanO Data d = FileMem_ToData(fm);
	printf("%.*s", (int)Data_count(d), (char *)d);
	}
```

See also: [`CodaAny_toStream`](#codaany_tostream-codaany_save)

## Sorting

### `pointer_sort`

Sort an array of pointers with a comparison function.

```c
void pointer_sort(pointer base, int nel, void *IfunVVC, void *context);
```

Sorts the `nel` pointers at `base` in place. The comparison function is passed as `IfunVVC`. It has the type `int (*)(const void *a, const void *b, void *context)` and is passed two elements, not the addresses of two elements, and `context`. It returns a number below 0, 0 or above 0 as `a` sorts before, equal to or after `b`. Nothing happens if `nel` is below 2 or `base` is `NULL`.

Write the function with exactly that type. Calling a function through a pointer of another type is undefined behavior in C.

**Returns.** Nothing.

**Notes.** The sort is not stable.

```c
#include <coda-p.h>
static int bylen(const void *a, const void *b, void *context) {
	(void)context;
	return (int)strlen(a) - (int)strlen(b);
	}
int main(void) {
	char *w[3] = { "ccc", "a", "bb" };
	pointer_sort(w, 3, bylen, NULL);
	printf("%s %s %s\n", w[0], w[1], w[2]);
	return 0;
	}
```

See also: [`pointer_sort2`](#pointer_sort2)

### `pointer_sort2`

Sort an array of pointers, without a context.

```c
void pointer_sort2(pointer base, int nel, void *IfunVV);
```

Like `pointer_sort()`, but the comparison function `IfunVV` has the type `int (*)(const void *a, const void *b)` and no context.

**Returns.** Nothing.

```c
#include <coda-p.h>
static int bylen(const void *a, const void *b) { return (int)strlen(a) - (int)strlen(b); }
int main(void) {
	char *w[3] = { "ccc", "a", "bb" };
	pointer_sort2(w, 3, bylen);
	printf("%s %s %s\n", w[0], w[1], w[2]);
	return 0;
	}
```

See also: [`pointer_sort`](#pointer_sort)

### `Array_sort`

Sort an array of pointers with a comparison function.

```c
void Array_sort(Array array, void *IcmpfunVVC, void *context);
```

Sorts the elements of `array` in place. The comparison function is passed as `IcmpfunVVC`. It has the type `int (*)(const void *a, const void *b, void *context)` and is passed two elements, not the addresses of two elements, and `context`. It returns a number below 0, 0 or above 0 as `a` sorts before, equal to or after `b`.

Write the function with exactly that type. Calling a function through a pointer of another type is undefined behavior in C.

**Returns.** Nothing.

**Notes.** The sort is not stable.

```c
#include <coda-p.h>
static int bylen(const void *a, const void *b, void *context) {
	(void)context;
	return (int)strlen(a) - (int)strlen(b);
	}
int main(void) {
	cleanO Array a = Char_Split("ccc,a,bb", ",");
	Array_sort(a, bylen, NULL);
	printf("%s %s %s\n", (char *)Array_sub(a, 0), (char *)Array_sub(a, 1), (char *)Array_sub(a, 2));
	return 0;
	}
```

See also: [`Array_sort2`](#array_sort2)

### `Array_sort2`

Sort an array of pointers, without a context.

```c
void Array_sort2(Array array, void *IcmpfunVV);
```

Like `Array_sort()`, but the comparison function `IcmpfunVV` has the type `int (*)(const void *a, const void *b)` and no context.

**Returns.** Nothing.

See also: [`Array_sort`](#array_sort)

## Strings

### `Char_Split`

Split a string at a delimiter.

```c
Array Char_Split(char* string, char* delimiter);
```

Cuts `string` at each place `delimiter` occurs and returns the pieces in order. There is always one more piece than there are delimiters, and a piece can be empty. A delimiter that is empty is never found, so the result is the whole string.

**Returns.** A new `Array` of `Char` that the caller must release with `freeO()`.

```c
cleanO Array a = Char_Split("a,b,,c", ",");
printf("%d [%s]\n", (int)Array_count(a), (char *)Array_sub(a, 2));
```

See also: [`Array_sort`](#array_sort)

## Values

### `Bool_Value`

Make a Bool object.

```c
Bool Bool_Value(bool value);
```

Creates a `Bool` holding `value`.

**Returns.** A new object that the caller must release with `freeO()`.

See also: [`Huge_Value`](#huge_value), [`Real_Value`](#real_value)

### `Huge_Value`

Make a Huge (64-bit integer) object.

```c
Huge Huge_Value(huge value);
```

Creates a `Huge` holding `value`. The property list loaders create a `Huge` for every integer.

**Returns.** A new object that the caller must release with `freeO()`.

```c
cleanO Huge h = Huge_Value(1234567890123LL);
printf("%lld %d\n", *h, Huge_count(h));
```

See also: [`HugeUID_Value`](#hugeuid_value), [`Huge_NewBlock`](#data_newblock-float_newblock-huge_newblock-int4_newblock-real_newblock-short_newblock), [`Huge2_ToString`](#huge2_tostring), [`Int4_Value`](#int4_value)

### `HugeUID_Value`

Make a HugeUID object.

```c
HugeUID HugeUID_Value(huge value);
```

Creates a `HugeUID`, a `Huge` that stands for a keyed-archive UID. It is written as `{ CF$UID: n }` in JSON and Apple XML, as `<uid>` in Coda-C XML, and as a uid in binary.

**Returns.** A new object that the caller must release with `freeO()`.

See also: [`Huge_Value`](#huge_value)

### `Int4_Value`

Make an Int4 (32-bit integer) object.

```c
Int4 Int4_Value(int4 value);
```

Creates an `Int4` holding `value`.

**Returns.** A new object that the caller must release with `freeO()`.

See also: [`Huge_Value`](#huge_value), [`Short_Value`](#short_value), [`Int4_NewBlock`](#data_newblock-float_newblock-huge_newblock-int4_newblock-real_newblock-short_newblock), [`Int4_length`](#int4_length-short_length)

### `Short_Value`

Make a Short (16-bit integer) object.

```c
Short Short_Value(short value);
```

Creates a `Short` holding `value`. A `Short` is also the element type of UTF-16 text.

**Returns.** A new object that the caller must release with `freeO()`.

See also: [`Int4_Value`](#int4_value), [`Short_NewBlock`](#data_newblock-float_newblock-huge_newblock-int4_newblock-real_newblock-short_newblock), [`Short_length`](#int4_length-short_length)

### `Real_Value`

Make a Real (double) object.

```c
Real Real_Value(double value);
```

Creates a `Real` holding `value`. The loaders create a `Real` for every number with a fraction or exponent.

**Returns.** A new object that the caller must release with `freeO()`.

See also: [`Float_Value`](#float_value), [`Real_NewBlock`](#data_newblock-float_newblock-huge_newblock-int4_newblock-real_newblock-short_newblock)

### `Float_Value`

Make a Float (single precision) object.

```c
Float Float_Value(float value);
```

Creates a `Float` holding `value`.

**Returns.** A new object that the caller must release with `freeO()`.

**Notes.** The XML and JSON writers cannot write a `Float`. Convert it to a `Real` first.

See also: [`Real_Value`](#real_value), [`Float_NewBlock`](#data_newblock-float_newblock-huge_newblock-int4_newblock-real_newblock-short_newblock)

### `Data_NewBlock`, `Float_NewBlock`, `Huge_NewBlock`, `Int4_NewBlock`, `Real_NewBlock`, `Short_NewBlock`

Make an array object from a block of values.

```c
Data Data_NewBlock(Data self, int count, pointer address);
Float Float_NewBlock(Float self, int count, pointer address);
Huge Huge_NewBlock(Huge self, int count, pointer address);
Int4 Int4_NewBlock(Int4 self, int count, pointer address);
Real Real_NewBlock(Real self, int count, pointer address);
Short Short_NewBlock(Short self, int count, pointer address);
```

Creates a new object of the class in the function's name holding a copy of `count` elements at `address`. For `Data` the elements are bytes. For the other classes they are values of the class's C type, so a `Huge` takes `huge` values and a `Short` takes `short` values. `self` is not used; pass `NULL`.

**Returns.** A new object that the caller must release with `freeO()`, or `NULL` if `count` is not above 0 (for `Data`, if `count` is negative or over the object size limit).

```c
cleanO Data d = Data_NewBlock(NULL, 3, "abc");
huge w[2] = { 1, 2 };
cleanO Huge h = Huge_NewBlock(NULL, 2, w);
printf("%d %d %lld\n", Data_count(d), Huge_count(h), h[1]);
```

See also: [`Huge_Value`](#huge_value), [`Data_FromFile`](#data_fromfile)

### `Int4_length`, `Short_length`

Count the elements before the first zero.

```c
int Int4_length(Int4 self);
int Short_length(Short self);
```

Returns the number of elements in `self` before the first element that is 0, as strlen(3) does for characters. It is for zero-terminated arrays of `Int4` or `Short`, such as UTF-32 and UTF-16 text, and is useful when converting it.

**Returns.** The length, or 0 if `self` is `NULL`.

See also: [`Data_NewBlock`](#data_newblock-float_newblock-huge_newblock-int4_newblock-real_newblock-short_newblock), [`Int4_Value`](#int4_value), [`Short_Value`](#short_value)

### `Data_base64encode`

Encode bytes as base 64.

```c
int Data_base64encode(char *dp, int dlen, char *sp, int slen, int addpad);
```

Encodes `slen` bytes at `sp` as base-64 text in `dp`, which has room for `dlen` bytes. If `addpad` is not 0 the text is padded with `=` to a multiple of 4. No terminating zero is written.

**Returns.** The number of characters written, or -2 if `dlen` is too small. Allow 4 bytes of output for every 3 bytes of input.

```c
char out[16];
int n = Data_base64encode(out, sizeof out, "Hello", 5, 1);
printf("%.*s %d\n", n, out, Data_base64encode(out, 4, "Hello", 5, 1));
```

See also: [`Data_base64decode`](#data_base64decode)

### `Data_base64decode`

Decode base 64 text to bytes.

```c
int Data_base64decode(char *dp, int dlen, char *sp, int slen);
```

Decodes the base-64 text of `slen` characters at `sp` into `dp`, which has room for `dlen` bytes. White space, `=` and any character outside the base-64 alphabet are skipped, and missing padding is accepted. Because bad characters are skipped and not reported, this function cannot tell you that the text was not base 64.

**Returns.** The number of bytes written, or -2 if `dlen` is too small.

```c
char out[16];
int n = Data_base64decode(out, sizeof out, "SGVs bG8", 8);
printf("%.*s\n", n, out);
```

See also: [`Data_base64encode`](#data_base64encode)

### `Huge2_ToString`

Convert a one- or two-word Huge to text.

```c
Char Huge2_ToString(Huge self);
```

Returns the decimal text of `self`. A `Huge` of two 64-bit words, which holds an integer wider than 64 bits, is written as a decimal number if it fits in an unsigned or negative 64-bit value, and otherwise as hexadecimal with a `0x` prefix.

**Returns.** A new `Char` that the caller must release with `freeO()`.

See also: [`Huge2_FromString`](#huge2_fromstring), [`Huge_Value`](#huge_value)

### `Huge2_FromString`

Convert text to a one- or two-word Huge.

```c
Huge Huge2_FromString(char *string);
```

Reads an integer from `string`: optional white space, an optional sign, then decimal digits or a `0x` hexadecimal number. A value that does not fit in 64 bits becomes a `Huge` of two words.

**Returns.** A new `Huge` that the caller must release with `freeO()`, or `NULL` on error. The error is an empty value, a repeated sign, a hexadecimal number below -(2^127-1), or a character that is not part of a number.

```c
cleanO Huge a = Huge2_FromString("  -42");
cleanO Huge b = Huge2_FromString("0x123456789ABCDEF0123");
cleanO Char s = Huge2_ToString(b);
printf("%lld %d %s\n", *a, Huge_count(b), s);
```

See also: [`Huge2_ToString`](#huge2_tostring), [`Huge_Value`](#huge_value)

### `JsonNull_Value`, `isa_JsonNull`

Make or test the null placeholder.

```c
Void JsonNull_Value(void);
bool isa_JsonNull(Obj obj);
```

`JsonNull_Value()` creates the object that stands for a JSON null in a dictionary: a `Void` of size 0. `isa_JsonNull()` tests whether `obj` is one. A null inside an array is a plain `NULL` pointer, not this object.

**Returns.** `JsonNull_Value()` returns a new object that the caller must release with `freeO()`. `isa_JsonNull()` returns true or false.

```c
cleanO Obj d = Json_FromBlock(8, "{a:null}", 0);
printf("%d\n", isa_JsonNull(Dictionary_subKey(d, "a")));
```

See also: [`Json_FromBlock`](#json_fromblock)
