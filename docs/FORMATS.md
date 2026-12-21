# Formats

| Format | Flag | Load | Save |
|---|---|---|---|
| Apple XML (`<plist>`) | `PLIST_Apple` | yes | yes |
| Coda-C XML (`<codalist>`) | `PLIST_Coda_C` | yes | yes |
| Apple binary (`bplist0`) | `PLIST_Binary` | yes | yes |
| JSON | `PLIST_Json` | yes (JSON5 accepted) | yes (strict JSON, plus the options in [Flags](FLAGS.md)) |

## Object types

Loaders produce the same classes whatever the source format. Integers always load as `Huge`.

**Integer range.** A loaded integer can be anything from -(2^64-1) to 2^64-1: a sign and a 64-bit magnitude. That includes every value a binary plist can hold, and the
whole range survives a round trip through XML, JSON and binary. A JSON integer outside the range is refused, not rounded. Integers do not need to be written as reals:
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

A `null` inside an array loads as a plain `NULL` pointer in the array. In a dictionary it loads as a `JsonNull` placeholder, tested with `isa_JsonNull(obj)`.

## XML

* The root tag decides the dialect: `<plist>` is Apple, `<codalist>` is Coda-C. The dialect must be in the allowed set (see [Flags](FLAGS.md)).
* `<key/>` is not allowed as a blank dictionary key.
* Attributes on value tags (for example `<true aaa="x"/>`) are not allowed.
* Apple XML cannot hold a `Set` or a `null`, so the writer converts them as shown above, or refuses under `PLIST_Strict`.
* Numeric character references (`&#65;`, `&#x41;`) take digits only, at most 8 of them, with a value from 1 to 0x10FFFF that is not a surrogate. Only a lowercase `x` is accepted. Anything else is a load error.
* Strings must be valid UTF-8. See [Text encoding](#text-encoding).

## JSON

* Input may be JSON5: comments, single-quoted and unquoted keys and strings, trailing commas. `PLIST_Strict` turns all of that off.
* Output is always valid JSON unless you ask for `JSON5_NoEscLF`.
* A top-level plist that is a single leaf must be a quoted string, number, `true`, `false` or `null`.
* **Special encodings.** XML types with no JSON equivalent travel as one-key dictionaries: `{ "CF$Data" : "..." }`, `{ "CF$UID" : n }`, `{ "CF$Date" : "..." }`.
  A dictionary whose only key is one of those is converted back on load. `PLIST_Strict` disables both directions
  (the loader leaves them as dictionaries, the writer refuses to write the type).
  This is a Coda-P convention. JSON has no standard way to hold binary data, so other tools will see an ordinary dictionary.
* **Data** is base64. The decoder accepts missing padding in lenient mode.
* **Reals that are whole numbers.** `5.0` is written `5`, so it loads back as a `Huge`. `-0.0` is written `-0` and loads as integer `0`.
  `NaN` and infinities cannot be written to JSON.
* **Integers wider than 64 bits** (a two-word `Huge` made in code, never produced by a loader) are written in hexadecimal.
* `\u0000` in a string is mapped to code point U+10FFFF, because C strings cannot hold NUL.

## Binary

* The loader validates offsets, object counts and nesting, and detects reference cycles.
* The writer shares equal strings and integers by default (see `BINARY_NoComp`, `BINARY_MaxComp`).
* The file or output may not exceed 16 MiB (see [Limits](LIMITS.md)).
* Strings are written as ASCII when possible and UTF-16 otherwise.

## Known limitations

* `Float` (single precision) objects cannot be written to XML or JSON. Convert them to `Real` first.
* A two-word `HugeUID` loses its upper word when loaded.
* `<true></true>` (an element with separate end tag) is not accepted; write `<true/>`.
* A single `Data` object larger than about 12 MB cannot be written to XML or JSON, because its base64 text must fit in one 16 MiB object.
* The JSON loader does not convert `{ "CF$Null" : true }` to null, but the Apple XML loader does.

## Text encoding

All text in an object is UTF-8, and a loader refuses text that is not well-formed (RFC 3629):

* Overlong forms (`C0 80`, `C0 AF`, `E0 80 AF`, `F0 80 80 AF`), surrogates (`ED A0 80` to `ED BF BF`), values above U+10FFFF (`F4 90 80 80` and up), the bytes `C0`, `C1` and `F5` to `FF`, and stray or truncated sequences are all errors, in every format.
* Noncharacters such as U+FFFE are accepted.
* In JSON, an unpaired `\uD800` to `\uDFFF` escape becomes U+FFFD, or is an error under `PLIST_Strict`.
* In a binary plist, a UTF-16 string with an unpaired surrogate is a load error.
* An embedded NUL is carried as U+10FFFF inside the library. So that a real U+10FFFF cannot be mistaken for it, the JSON loader refuses U+10FFFF in a string or key, as raw bytes or as `\udbff\udfff`. `\u0000` is fine. XML and binary plists do not check yet: they load and save a real U+10FFFF as U+10FFFF. Only a save as JSON writes it as `\u0000`, and a `\u0000` loaded from JSON is saved to XML and binary as U+10FFFF.

The `CODA_C_RAW` converters (`uc_ToU2`, `u2_ToUc`, `u4_ToUc` and the others) never produce ill-formed text. Each bad input sequence, unit or value is counted once in `faults` and written as U+FFFD.
