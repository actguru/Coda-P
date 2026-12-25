# coda-list

`coda-list` is the command-line utility built with the library. It loads a plist, changes it, and writes it in any format.
The manual page (`man coda-list`) is the full reference; this page gives the model and a few recipes.

## The model

`coda-list` works on one plist at a time and remembers three things: the plist, its filename and its output format.
Each argument is a command, run in order until all finish or one fails. At the start the plist is an empty dictionary,
the filename is `new.clist` and the format is Coda-C XML.

* A file name loads that file (or `-` for stdin). The format is found from the contents (Coda-C XML, Apple XML, Apple binary, JSON, YAML, TOML or NeXTSTEP text) and becomes the output format.
* `-ec`, `-ea`, `-eb`, `-ej` set the output format: Coda-C XML, Apple XML, Apple binary, JSON.
  Coda-C XML also keeps strings that are not UTF-8; the others refuse them.
  `-ey`, `-et`, `-ex`: YAML, TOML, NeXTSTEP text as Xcode writes it.
* `-es` sets C source, which cannot be loaded again: `-w:my-set.c` writes a function `my_set_plist()` that returns a new copy of the plist. `-es:NAME` names the function.
* `-w` writes the file; `-w:FILE` writes elsewhere; `-w:-` writes to stdout.
* `+/key/path=VALUE` adds or replaces a value; `-/key/path` removes one. Paths use dictionary keys and array indexes, with `+` to append.
* If nothing was written, the plist is printed at the end (terse). `-d` turns that off.

Options that change output details use `-` to set and `+` to clear: `-pretty`, `-xhead`, `-xml1`, `-unsorted`, `-noes`, `-html`, `-strict`, `-nocomp`, `-maxcomp`.

## Recipes

    coda-list in.plist -ej -pretty -w:out.json        # Apple XML to pretty JSON
    coda-list in.json -eb -w:out.bplist               # JSON to binary
    coda-list in.plist +/version=int:2 -w             # edit in place
    coda-list in.plist -/secret -w:clean.plist        # remove a key
    coda-list a.plist +/extra=./b.plist:/section -w:merged.plist   # copy part of another file in
    coda-list in.plist -strict -t                     # test which output formats can hold this plist
    coda-list in.toml -ey -w:out.yaml                 # TOML to YAML
    coda-list in.json -es -w:settings.c               # C source with settings_plist()
    cat in.json | coda-list - -ea -w:-                # stdin to stdout

Value types for `+`: `dict`, `array`, `true`, `false`, `null`, `jsonnull`, `string:`, `int:`, `uid:`, `date:`, `real:`, `float:`, `int128:` (low:high), `data:` (base64),
`datafile:`, `textfile:`, a path into a file (`./FILE[:KEYPATH]`), a path into the current plist (`:KEYPATH`), or a JSON5 string.

If a command fails, including a write to a full disk, `coda-list` prints a message and exits with a non-zero status.

Run `coda-list -h` for usage, `-he` for the encoding flags and `-ho` for object types.
