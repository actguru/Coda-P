# Quick start

## Build and link

Install Coda-C 4.4 or later first, then build Coda-P (see the top-level README for `make`, `make install` and, on Linux, `sudo ldconfig`).
Link with both libraries:

    cc myprog.c -lcoda-p -lcoda-c -o myprog

## Load, inspect, save

[`examples/quickstart.c`](../examples/quickstart.c) is a complete program. The core of it:

```c
#include <coda-p.h>

cleanO Obj plist = CodaP_Load("settings.json", 0);      /* XML, JSON or binary, most lenient */
if (!plist) { fprintf(stderr, "load failed: %s\n", OError()); return 1; }

Obj cups = Dictionary_subKey(plist, "cups");             /* borrowed, do not free */

if (!CodaP_save("settings.plist", plist, PLIST_Apple))   /* write Apple XML */
	fprintf(stderr, "save failed: %s\n", OError());
```

Things to know on day one:

* **Flags `0` means "accept anything".** Loaders sniff the format (binary, XML or JSON) and parse leniently.
  Flags only narrow what is accepted. See [Flags](FLAGS.md).
* **Name the format when you save.** `CodaP_save` and `CodaP_toStream` write JSON if you pass no format bit, which is easy to do by accident. Pass `PLIST_Apple`, `PLIST_Coda_C`, `PLIST_Binary` or `PLIST_Json`.
* **YAML, TOML and NeXTSTEP text** need `CodaAny_Load`, which finds the format of any file, or `Yaml_Load`, `Toml_Load`, `NextStep_Load`. Save them with `CodaAny_save` and `PLIST_Yaml`, `PLIST_Toml` or `PLIST_NextStep`.
* **INI files** can be loaded, not saved. Ask for it with `INI_Load("old.ini", 0)`, because `CodaAny_Load` does not guess INI. Values are strings; `INI_Typed` converts numbers, `true` and `false`.
* **Strings that may not be UTF-8** need Coda-C XML (`PLIST_Coda_C`), the only format that saves and reloads any C string exactly. The others refuse to save them.
* **Failure returns `NULL`/`0` and sets a message.** Read it with `OError()`. Nothing exits the process on bad input.
* **Objects are retain counted.** `cleanO` frees a variable at end of scope. Objects you get from a container are borrowed.
  Details in [API](API.md).
* **Integers load as `Huge`**, floating point as `Real`, text as `Char`, and so on. See the type table in [Formats](FORMATS.md).

## Examples

Each program in [`examples/`](../examples) is one short file, and its first lines say how to compile it:

| Program | What it does |
|---|---|
| [`quickstart.c`](../examples/quickstart.c) | Loads JSON5 text, saves it in three formats and loads one back |
| [`build.c`](../examples/build.c) | Builds a property list in code, with every common type, and saves it as XML |
| [`settings.c`](../examples/settings.c) | Reads settings, with a default for each one that is missing or has the wrong type |
| [`launches.c`](../examples/launches.c) | Loads a file, changes it and saves it again. Starts a new file only if there is none |
| [`walk.c`](../examples/walk.c) | Visits every object of a property list and prints its path, class and value |
| [`convert.c`](../examples/convert.c) | Converts a file of any format, also `.ini`, to the format of the new file's suffix |
| [`formats.c`](../examples/formats.c) | Loads YAML and prints it as TOML, NeXTSTEP text and JSON |
| [`datesdata.c`](../examples/datesdata.c) | Makes dates and binary data, saves them in JSON and reads them back |
| [`inmemory.c`](../examples/inmemory.c) | Saves to memory instead of a file, as JSON and as binary, and loads from it |
| [`csource.c`](../examples/csource.c) | Turns a property list into C source, to build defaults into a program |

## Command-line equivalent

    coda-list settings.json -ea -w:settings.plist

converts the file to Apple XML. See [coda-list](CODA-LIST.md).
