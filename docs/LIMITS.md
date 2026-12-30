# Limits and untrusted input

Coda-P is built to load files you did not write. Malformed input fails with an error; it should never crash, hang or leak.
This page lists the limits that make that true, and the one known way a hostile file can still cost you time.

## Limits

The names of these limits (`PLIST_MAX_NODES`, `PLIST_MAX_SHARE`, `MAX_PLEVEL`) are private to the library since 4.1.

| Limit | Value | What happens |
|---|---|---|
| Size of a file or of written output | 16 MiB (`CodaMaxSize`, `0xFFFFFF`) | Loading or saving fails with an error. A block you pass to a `*_FromBlock` loader is not capped here, so check its size yourself. A writer stops when its output reaches the limit |
| Nesting depth of containers | 100, and a value inside the innermost container counts as a level | Loading or saving fails with "too many levels" (also catches cycles when saving) |
| Nodes visited by a text writer (XML, JSON, YAML, TOML, NeXTSTEP, C source) | 1,048,576 | Fails with "more than ... nodes; shared containers expanding?" |
| Nodes in a binary plist | 1,048,576 | Loading or saving fails. Every value counts once each time it is referred to; dictionary keys do not count |
| Nodes in an XML, JSON, YAML, TOML, NeXTSTEP or INI file | 1,048,576 | Loading fails with "more than ... nodes". A YAML alias counts as one node; the keys and values that a `<<` merge copies count each time |
| Keys in one YAML file, copies made by aliases and merges included | 256 MiB | Loading fails |
| Strings and data loaded from one binary plist | 256 MiB | Loading fails with "more than ... bytes of strings and data". A string that is referred to many times counts each time |
| References to one shared object while loading binary | 60,000 | Further references are copies instead of shares |
| Integer value | -(2^64-1) to 2^64-1 in decimal, 128 bits in binary and hexadecimal | A decimal integer outside the range fails to load (it is never rounded). See [Formats](FORMATS.md) |
| One string or dictionary key written as XML or JSON | 16 MiB after escaping | The write fails. A control character takes 6 bytes in JSON, so a string of 2.8 million of them is too long |
| A single `Data` written as XML or JSON | about 12 MB | The base64 text would pass 16 MiB, so the write fails |

Why the node limit exists: a binary plist can refer to the same container many times. An array whose two items are both the next array,
repeated 40 levels deep, is 244 bytes on disk and 2^40 nodes as text. The binary loader keeps it small by sharing, and the text writers stop at the node limit.
YAML aliases can do the same (the "billion laughs" file). The YAML loader shares too, so such a file loads in no time, and saving it as text stops at the node limit.

Why the share limit exists: Coda-C reference counts are 16 bits and saturate at 65,535, and an object at the limit is never freed.
Capping sharing below that means a loaded plist can always be freed completely.
The YAML loader has no such cap: an anchor that one file refers to more than 65,535 times leaves that one object in memory.

Why the binary loader has limits of its own: past the share limit it copies, and nested arrays multiply the copies, so a file of 1.7 MB could ask for billions of objects.
Strings and data are copied on every reference, so a large one that is referred to many times could do the same.
The binary writer has the same node limit, so it does not write a file with too many nodes to load.

## Rules for untrusted files

1. Load with `PLIST_Stricter` if you only need standards-conforming files; sloppy input is then an error instead of being tolerated.
2. Restrict the format set to what you expect: `CodaP_Load(path, PLIST_Json | PLIST_Stricter)`.
3. Check every return value. Loaders return `NULL` on any error.
4. A small binary or YAML file can expand a lot when it is saved as text. The `*_save` functions and a `FileMem` stop at 16 MiB. A `FILE *` stream has no size limit, so save with `*_save` if disk space matters.
5. Run the loader on a copy you can discard. Loading does not modify the file.
6. Strings loaded from Coda-C XML can hold any byte but NUL. If your program needs UTF-8, leave `PLIST_Coda_C` out of the allowed formats, or check the strings.

## Known: dictionary hash flooding

Keys can be chosen so that they all land in one bucket of a dictionary, which makes inserting n keys cost about n squared. The hash is in Coda-C, so it depends on the version you build with.

* **Coda-C 4.5** picks a new hash seed in each run, so a file of keys prepared to collide loads as fast as any other. The seed is not cryptographic protection. Some specially made keys of 512 or more characters still collide, but within the 16 MiB limit there is only room for few enough of them that a load takes well under a second.
* **Coda-C 4.4 and older** have no seed. A JSON file of 4.8 MB with 65,536 such keys took 17 seconds to load (measured with 4.3), and a file near the 16 MiB limit could occupy a core for minutes. Use 4.5 if you load files from strangers.

If you load plists from the network, apply a timeout or a smaller size cap of your own (the library has no per-load time limit). Report any hang that is not this one.

## Reporting a vulnerability

See [SECURITY.md](../SECURITY.md). Do not open a public issue.
