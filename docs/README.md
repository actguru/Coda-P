# Coda-P documentation

Coda-P loads and saves property lists (plists) as Coda-C objects. It reads and writes seven formats:
Apple XML, Coda-C XML, Apple binary, JSON (JSON5 on input), YAML, TOML and NeXTSTEP text. It can also write C source, and read INI files.
This documentation describes version 4.4.

| Page | What it covers |
|---|---|
| [Quick start](QUICKSTART.md) | Build, link, load a file, save it in another format |
| [API](API.md) | Every loader and writer, ownership, and error handling |
| [Flags](FLAGS.md) | The unsigned 64-bit flag word: formats, options, presets, and the rules for combining them |
| [Formats](FORMATS.md) | XML dialects, JSON conventions, binary, YAML, TOML, NeXTSTEP, INI and C source notes, and how objects map between formats |
| [Limits and untrusted input](LIMITS.md) | Size and depth limits, and what to do with files you did not write |
| [coda-list](CODA-LIST.md) | The command-line utility |

Coda-P needs the [Coda-C](https://github.com/actguru/Coda-C) library, version 4.4 or later. Include `<coda-p.h>`, which includes `<coda-c.h>`.
The library is released under the GNU Affero General Public License v3 or later.
