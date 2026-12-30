# Formats

| Format | Flag | Load | Save |
|---|---|---|---|
| Apple XML (`<plist>`) | `PLIST_Apple` | yes | yes |
| Coda-C XML (`<codalist>`) | `PLIST_Coda_C` | yes | yes |
| Apple binary (`bplist0`) | `PLIST_Binary` | yes | yes |
| JSON | `PLIST_Json` | yes (JSON5 accepted) | yes (strict JSON, plus the options in [Flags](FLAGS.md)) |
| YAML 1.2 | `PLIST_Yaml` | yes (first document, or all) | yes |
| TOML 1.1 | `PLIST_Toml` | yes | yes (the top must be a `Dictionary`) |
| NeXTSTEP / OpenStep text | `PLIST_NextStep` | yes (`.strings` files too) | yes, as Xcode writes it, or as a `.strings` file |
| C source | `PLIST_CSource` | no | yes |
| INI | `PLIST_INI` | yes, only when asked for | no |

INI is new in 4.4, and the four before it in 4.3. Use them with the `CodaAny_` functions, or with their own (`Yaml_Load`, `Toml_save` and so on). `CodaP_Load` and `CodaP_save` handle the first four.

## Object types

Loaders produce the same classes whatever the source format. Integers always load as `Huge`.

**Integer range.** A decimal integer can be anything from -(2^64-1) to 2^64-1: a sign and a 64-bit magnitude. A decimal integer outside the range is refused, not rounded.
A binary plist can hold integers up to 128 bits, from -2^127 to 2^127-1, and all of them load. The ones outside the decimal range are written to XML, JSON and YAML in hexadecimal, such as
`0x10000000000000000` for 2^64, and load back as the same number. Standard JSON has no hexadecimal numbers, so `PLIST_Strict` and other programs refuse them. Integers do not need to be written as reals:
`1e30` loads as a `Real`, and `123456789012345678901234567890` is an error. To carry a larger value, store it as a string or as `Data`.

| Class | XML | JSON | Binary |
|---|---|---|---|
| `Dictionary` | `<dict>` | `{ }` | dict |
| `Array` | `<array>` | `[ ]` | array |
| `Char` (string) | `<string>` | `"..."` | ASCII or UTF-16 string |
| `Huge` (integer) | `<integer>` | number | int |
| `Real` | `<real>` | number | real |
| `Bool` | `<true/>` `<false/>` | `true` `false` | bool |
| `Data` | `<data>` base64 | `{ "CF$Data" : "base64" }` | data |
| `DateString` | `<date>` (ISO 8601, UTC) | `{ "CF$Date" : "YYYY-MM-DDThh:mm:ssZ" }` | date |
| `HugeUID` | Apple: `{ CF$UID : n }`. Coda-C: `<uid>` | `{ "CF$UID" : n }` | uid |
| `JsonNull` | Apple: `{ CF$Null : true }`. Coda-C: `<null/>` | `null` | null |
| Set (an `Array` marked as a set) | Apple: written as an array | written as an array | - |

And the newer formats:

| Class | YAML | TOML | NeXTSTEP |
|---|---|---|---|
| `Dictionary` | mapping | table | `{ key = value; }` |
| `Array` | sequence | array | `( a, b, )` |
| `Char` | string | string | string |
| `Huge`, `Real` | number | number | text, loads as a string |
| `Bool` | `true` `false` | `true` `false` | `YES` `NO`, loads as a string |
| `Data` | `!!binary` base64 | `{ "CF$Data" = "base64" }` | `<0fbd777c>` |
| `DateString` | timestamp | date-time with `Z` | text, loads as a string |
| `HugeUID` | `{CF$UID: n}` | `{ "CF$UID" = n }` | `{ CF$UID = n; }`, loads as a dictionary |
| null | `null` | `{ "CF$Null" = true }` | `{ CF$Null = YES; }` |
| Set | sequence | array | array |
| `Keyword` | custom tag, `!name value` | refused | refused |

A `null` inside an array loads as a plain `NULL` pointer in the array. In a dictionary it loads as a `JsonNull` placeholder, tested with `isa_JsonNull(obj)`.

**Numbers and the locale.** Loading and saving always use `.` as the decimal point. The program's locale makes no difference, and neither does a `setlocale()` in another thread.

## XML

* The root tag decides the dialect: `<plist>` is Apple, `<codalist>` is Coda-C. The dialect must be in the allowed set (see [Flags](FLAGS.md)).
* The `<!DOCTYPE ...>` line may be missing. If it is there, it must name `plist` (`PUBLIC` or `SYSTEM`) or `codalist SYSTEM`. The file it points to is never read.
* `<key/>` is an empty dictionary key, the same as `<key></key>`, which is what the writer saves.
* Line ends in strings and keys load as they are, so a file with Windows line ends keeps its `\r`. Apple's loader does the same; a general XML parser turns `\r\n` into `\n`. The writer saves `\r` as `&#13;`, which every parser reads back as `\r`.
* In Coda-C XML a `<keyword>` before an `<array>` or a `<dict>` is its name, unless the word starts with `!`. Then it loads as a `Keyword` that holds the array or dictionary, so a [YAML custom tag](#yaml) is kept. An array or dictionary whose own name starts with `!` loads as such a `Keyword` too, so `file_Folder` puts a `\` before such a name.
* Attributes on value tags (for example `<true aaa="x"/>`) are not allowed.
* Apple XML cannot hold a `Set` or a `null`, so the writer converts them as shown above, or refuses under `PLIST_Strict`.
* Numeric character references (`&#65;`, `&#x41;`) take digits only, at most 8 of them, with a value from 1 to 0x10FFFF that is not a surrogate. Only a lowercase `x` is accepted. Anything else is a load error.
* An `<integer>` may be hexadecimal, with or without a sign: `-0x10` is -16.
* In Apple XML, strings and keys must be valid UTF-8. See [Text encoding](#text-encoding).
* Apple XML starts with `<?xml version="1.0" encoding="UTF-8"?>`. The loader takes any valid form of this line for version 1.0: single quotes, no encoding, `utf-8` in lowercase, `standalone`. Another encoding is an error. Coda-C XML has no such line, because its text need not be UTF-8. Files written before 4.3 have it, and still load.

### Coda-C XML keeps any C string

A C string can hold every byte but NUL, and Coda-C XML is the only format that saves such a string and loads it back exactly:

| String | Coda-C XML | Apple XML, binary, JSON, YAML, TOML, NeXTSTEP |
|---|---|---|
| UTF-8 text, control characters included | same | same |
| Any other bytes, such as Latin-1 `caf\xE9` | same | the writer refuses it |

* This holds for values and for dictionary keys, with or without `PLIST_Strict`.
* Control characters are written as `&#1;` and so on, and other bytes as they are.
* Use it when strings come from file names, old files or other sources that may not be UTF-8. To send such bytes in another format, store them as `Data`.
* Other XML programs take a file without an encoding line for UTF-8, so they may refuse one with other bytes in it.
* C source keeps any C string too, but it cannot be loaded.

## JSON

* Input may be JSON5: comments, single-quoted and unquoted keys and strings, trailing commas. `PLIST_Strict` turns all of that off.
* A `//` comment ends at a line feed or a carriage return, so files with old Mac line ends load as well.
* `NaN`, `Infinity` and `inf`, with or without a sign and in any letter case, load as strings, as if they had quotes: `-Infinity` is `"-Infinity"`. JSON cannot write them as numbers.
* Strings take the JSON5 escapes too: `\x41` is `A`, `\v` is a vertical tab, `\0` is the same as `\u0000`, and a `\` at the end of a line joins it to the next one. `\0` before a digit is an error.
* JSON5's other white space, such as a vertical tab, a form feed or a no-break space, is skipped between values, and it ends a name without quotes.
* A name without quotes may have `\uXXXX` escapes for letters, digits, `_` and `$`: `{\u0061: 1}` has the key `a`. A hexadecimal number may have a sign: `-0x10` is -16.
* `true`, `false` and `null` may be keys without quotes: `{true: 1}` has the key `"true"`.
* Output is always valid JSON unless you ask for `JSON5_NoEscLF` or save an integer that needs hexadecimal (see the integer range above).
* A top-level plist that is a single leaf must be a quoted string, number, `true`, `false` or `null`.
* **Special encodings.** XML types with no JSON equivalent travel as one-key dictionaries: `{ "CF$Data" : "..." }`, `{ "CF$UID" : n }`, `{ "CF$Date" : "..." }`. If the text is not base64 or a date, the dictionary stays a dictionary. YAML, TOML and NeXTSTEP text work the same way.
  A dictionary whose only key is one of those is converted back on load. `PLIST_Strict` disables both directions
  (the loader leaves them as dictionaries, the writer refuses to write the type).
  This is a Coda-P convention. JSON has no standard way to hold binary data, so other tools will see an ordinary dictionary.
* **Data** is base64. White space and missing padding are accepted. Any other character, text after the `=` padding, and a text that is cut short are load errors in XML `<data>` and YAML `!!binary`. In a `CF$Data` dictionary they mean that it stays a dictionary.
* **Reals that are whole numbers.** `5.0` is written `5`, so it loads back as a `Huge`. `-0.0` is written `-0` and loads as integer `0`.
  `NaN` and infinities cannot be written to JSON.
* **Integers wider than 64 bits** (from a binary plist, a hexadecimal number or code) are written in hexadecimal. See the integer range above.
* `\u0000` in a string is mapped to code point U+10FFFF, because C strings cannot hold NUL.

## Binary

* The loader validates offsets, object counts and nesting, and detects reference cycles.
* A dictionary key must be a string. Any other object used as a key is a load error.
* If a dictionary has the same key twice, the first value is kept, as in Apple's loader, or the file is refused under `PLIST_Strict`. In the text formats the last one wins.
* The writer shares equal strings and integers by default (see `BINARY_NoComp`, `BINARY_MaxComp`).
* The file or output may not exceed 16 MiB (see [Limits](LIMITS.md)).
* Strings are written as ASCII when possible and UTF-16 otherwise.
* A date can have a fraction of a second. A `DateString` holds whole seconds, so the loader drops the fraction, as `plutil` does when it writes XML.

## YAML

* Loads YAML 1.2: block and flow style, all five string styles, comments, anchors, aliases and `<<` merges. Only the first document is loaded.
* With `YAML_AllDocs` every document is loaded, and the result is always an `Array` with one item per document, also for a file with a single one. An empty document is null (`NULL` in the array), so a `---` at the end of a file adds one. Anchors, `%YAML` and `%TAG` lines count for one document only. An error in any document fails the whole load.
  The writer with `YAML_AllDocs` takes such an `Array` and writes each item as a document of its own.
* Lines inside `[ ]`, `{ }` and quotes must be indented more than the key or `-` they belong to, so a forgotten bracket or quote does not take in the lines after it. A line that starts with the closing `]`, `}` or quote may stand at the margin, as many files have it, unless `PLIST_Strict` is set.
* `true`, `false`, `null`, `~`, numbers, `.inf` and `.nan` are read by the YAML 1.2 rules. `yes`, `no`, `on` and `off` are strings. The writer puts quotes on every word that some reader takes for something else.
* A full date and time, such as `2001-01-01T00:00:00Z`, loads as a `DateString`.
* A key must be a string. `5: x` has the key `"5"`. A list or a map as a key is an error.
* Tags: `!!str`, `!!int`, `!!float`, `!!bool`, `!!null`, `!!binary`, `!!timestamp`, `!!map` and `!!seq`. A `? ` key inside `[ ]` is not supported.
* Any other tag, such as `!Ref`, `!!set` or `!<tag:x.org,2026:y>`, loads as a `Keyword`. Its `word` is the tag with the `!`, and its `item` is the value, which loads as it would without the tag:
  `!Ref B` is `Keyword_Value("!Ref","B")`, and the item of `!GetAtt [A, B]` is an `Array`. So `!Port 80` holds a `Huge` and `!Version 1.10` the `Real` 1.1; put quotes around a value that must stay a string.
* A `Keyword` is saved as its tag and its item. The word must be a tag of at most 255 bytes that is not one of the standard ones, and the item can't be another `Keyword`. `Data` in a `Keyword` is written as `{CF$Data: "..."}`, because a value has only one tag; `PLIST_Strict` refuses it.
* A key can't have such a tag, and neither can an alias.
* A `%TAG` line gives a short name to the start of a tag, for the document it stands before. After `%TAG !e! tag:x.org,2026:` the tag `!e!y` is `!<tag:x.org,2026:y>`, and that is the word of the `Keyword`. It is saved in that long form, which means the same; the `%TAG` line is not kept. A short name for `tag:yaml.org,2002:` gives the standard tags. `!e!y` without a `%TAG` line for `!e!` is an error.
* An alias refers to the same object, so an anchored container is shared, not copied. Saving writes it in full each time.
* A real always has a `.`, so `5.0` stays a `Real`.

## TOML

* Loads TOML 1.1, and 1.0 under `PLIST_Strict`.
* A date with a time and a zone becomes a `DateString` in UTC, without the fraction of the second. Dates and times without a zone load as strings, because a `DateString` cannot say that the zone is unknown.
* Integers may go beyond TOML's signed 64 bits, as in the other formats, unless `PLIST_Strict` is set.
* TOML has no null, uid or data, so they are written as one-key tables, as in JSON.

## NeXTSTEP

* The writer follows Xcode's `project.pbxproj`: the first line `// !$*UTF8*$!`, tabs, a comma after the last item, and quotes only where Xcode puts them. Comments are not kept.
* Every word loads as a string, with or without quotes: `1.10` stays `"1.10"`.
* A `.strings` file (`"key" = "value";` without the outer braces) loads as a `Dictionary`.
* `NextStep_Strings` saves a `Dictionary` as such a file, in UTF-8, with quotes around every key and value. Numbers, dates and booleans become strings, and data is written as `<0102>`.
  Arrays, dictionaries, nulls and UIDs in it are an error. The notes for translators in a `.strings` file are comments, so loading and saving one loses them.
  An empty `Dictionary` makes an empty file, which the loader refuses.
* Line ends inside a quoted string load as they are, so a file with Windows line ends keeps its `\r`. Apple's loader does the same. The writer saves them as `\n` and `\r` escapes.
* The loader also takes GNUstep's typed values (`<*I5>`, `<*R2.5>`, `<*BY>`, `<*D2001-12-31 23:59:59 +0000>`, `<[base64]>`), unless `PLIST_Strict` is set. The writer does not make them.

## INI

INI files can be loaded, not saved, because there is no standard that says how to write one. Load them with `INI_Load`, or with `CodaAny_Load` and `PLIST_INI`.
`CodaAny_Load` never takes a file for INI by itself: most INI files look like TOML.

| In the file | Loads as |
|---|---|
| `[server]` | A `Dictionary` with the key `server`. `[a.b]` is one section with the name `a.b` |
| `port = 8080` | The string `"8080"`, without the spaces and tabs around it |
| `key =` | An empty string |
| `name = "Jane Doe"` | The string without the quotes, `"` or `'`, if they are around the whole value and not inside it too. Spaces inside the quotes are kept |
| Lines after a key that are indented more than the key | More lines of its value, with a line feed between them. See below |
| Keys before the first section | Keys of the top `Dictionary` |
| A line that starts with `;` or `#` | A comment. It may also follow the `]` of a section. After a value it is part of the value: `8080 ; web` |
| The same section twice | One section with the keys of both |
| The same key twice in a section | The last value, or an error with `PLIST_Strict` |
| A line without `=`, a section without a name, a section with the name of a key at the top | An error with the line number |

* **Every value is a string**, because the file can't say what is a number: a zip code such as `01234` must not become 1234.
* **`INI_Typed` converts what is plainly a number or a boolean.** A number as JSON writes it becomes a `Huge` or a `Real`, and `true` and `false`, in any letter case, become a `Bool`.
  All else stays a string: `01234`, `+5`, `0x1F`, `.5`, `1.2.3`, `yes`, `off`, a number too large for its type, and every value in quotes.
  A version number such as `1.10` does look like a number and becomes 1.1, so leave the flag out if a file has those, or put them in quotes.
* A `\` is an ordinary character, so `C:\dir\file` is kept. At the end of a line it does not join the next one.
* **Values of several lines** follow the rule of Python's `configparser`, which reads files such as `setup.cfg`:

  | In the file | Loads as |
  |---|---|
  | `needs = a`, then the indented line `b=2` | One key, `needs`, with the string `"a\nb=2"` |
  | `needs =`, then the indented lines `a` and `b` | `"\na\nb"`: the first line is the empty one after the `=` |
  | An empty line between two lines of a value | Is kept, as an empty line of the value. At the end of the value it is left out |
  | A comment line between two lines of a value | Is left out |
  | Keys that are all indented by the same amount, as in `.gitconfig` | Separate keys |

  The spaces and tabs at the start of a line are counted, and a tab counts as one. White space around each line is left out. An indented `[name]` line after a key is also part of the value.
  A quote around the whole value may span its lines. `INI_Typed` leaves a value of several lines a string.
* Upper and lower case differ in names: `[Server]` and `[server]` are two sections.
* The text must be UTF-8. Convert older files, such as Latin-1 or Windows' UTF-16, first.

## C source

* The output is a C file with one function, `Obj name(void)`. Each call makes a new copy of the property list; free it with `freeO()`. Compile the file and link it with Coda-P and Coda-C.
* Strings are written as `Os("...")` constants, so they are not allocated and every copy shares them. Do not change their bytes in place; replace the object instead.
* A large property list becomes several functions, because compilers are slow with a very long one.
* Every class keeps its type, `Float`, `Short`, `Int4` and `Set` included.

## Known limitations

* `Float` (single precision) objects cannot be written to XML or JSON. Convert them to `Real` first.
* A two-word `HugeUID` loses its upper word when loaded.
* `<true></true>` (an element with separate end tag) is not accepted; write `<true/>`.
* A single `Data` object larger than about 12 MB cannot be written to XML or JSON, because its base64 text must fit in one 16 MiB object.
* The JSON and YAML loaders do not convert `{ "CF$Null" : true }` to null, but the Apple XML, TOML and NeXTSTEP loaders do.

## Text encoding

In every format but Coda-C XML text is UTF-8, and [UTF-16](#utf-16) is loaded in two of them. The loader refuses text that is not well-formed (RFC 3629), and the writer refuses a string that is not.
[Coda-C XML](#coda-c-xml-keeps-any-c-string) takes any bytes, and C source writes any. For the others:

* Overlong forms (`C0 80`, `C0 AF`, `E0 80 AF`, `F0 80 80 AF`), surrogates (`ED A0 80` to `ED BF BF`), values above U+10FFFF (`F4 90 80 80` and up), the bytes `C0`, `C1` and `F5` to `FF`, and stray or truncated sequences are all errors.
* Noncharacters such as U+FFFE are accepted.
* In JSON, an unpaired `\uD800` to `\uDFFF` escape becomes U+FFFD, or is an error under `PLIST_Strict`.
* In a binary plist, a UTF-16 string with an unpaired surrogate is a load error. So is a NUL inside a string or key, and an ASCII string that is not valid UTF-8. NULs at the end of a string or key are dropped.
* An embedded NUL is carried as U+10FFFF inside the library. So that a real U+10FFFF cannot be mistaken for it, the JSON loader refuses U+10FFFF in a string or key, as raw bytes or as `\udbff\udfff`. `\u0000` is fine. XML and binary plists do not check yet: they load and save a real U+10FFFF as U+10FFFF. Only a save as JSON writes it as `\u0000`, and a `\u0000` loaded from JSON is saved to XML and binary as U+10FFFF.
* In YAML, TOML, NeXTSTEP text, INI and C source a U+10FFFF is an ordinary character, loaded and saved as it is. An escaped NUL (`"\0"`, `"\u0000"`) is an error there, because a C string cannot hold it.

The `CODA_C_RAW` converters (`uc_ToU2`, `u2_ToUc`, `u4_ToUc` and the others) never produce ill-formed text. Each bad input sequence, unit or value is counted once in `faults` and written as U+FFFD.

### UTF-16

Many `.strings` files are UTF-16, because Apple's own tools wrote them that way for years. The XML and NeXTSTEP loaders take such text if it starts with a byte order mark (`FF FE` or `FE FF`), and so do `CodaP_FromBlock()`, `CodaAny_FromBlock()` and `coda-list`. The strings in memory are UTF-8, and saving writes UTF-8.

* Without the mark the text is taken for UTF-8. UTF-32 is not loaded.
* An unpaired surrogate, a NUL inside the text or an odd number of bytes is an error. NULs at the end are dropped.
* The first line of the XML may say `encoding="UTF-16"`, `encoding="UTF-8"` or nothing. The mark decides.
* JSON, YAML, TOML and INI must be UTF-8.
