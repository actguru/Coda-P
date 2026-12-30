# coda-list

`coda-list` is the command-line utility built with the library. It loads a plist, changes it, and writes it in any format.
The manual page (`man coda-list`) is the full reference; this page gives the model and a few recipes.

## The model

`coda-list` works on one plist at a time and remembers three things: the plist, its filename and its output format.
Each argument is a command, run in order until all finish or one fails. At the start the plist is an empty dictionary,
the filename is `new.clist` and the format is Coda-C XML.

* A file name loads that file (or `-` for stdin). The format is found from the contents (Coda-C XML, Apple XML, Apple binary, JSON, YAML, TOML or NeXTSTEP text) and becomes the output format.
* INI is not found from the contents, because it looks like TOML. A file whose name ends in `.ini` loads as INI, and `-ini` loads all files after it, and stdin, as INI. `+ini` turns both off.
  Every value is a string; `-typed` before the file name converts numbers, `true` and `false`. INI can't be saved, so give an output format before `-w`.
* `-ec`, `-ea`, `-eb`, `-ej` set the output format: Coda-C XML, Apple XML, Apple binary, JSON.
  Coda-C XML also keeps strings that are not UTF-8; the others refuse them.
  `-ey`, `-et`, `-ex`: YAML, TOML, NeXTSTEP text as Xcode writes it. `-ex -strings` writes a `.strings` file.
* `-es` sets C source, which cannot be loaded again: `-w:my-set.c` writes a function `my_set_plist()` that returns a new copy of the plist. `-es:NAME` names the function.
* `-w` writes the file; `-w:FILE` writes elsewhere; `-w:-` writes to stdout.
* `+/key/path=VALUE` adds or replaces a value; `-/key/path` removes one. Paths use dictionary keys and array indexes, with `+` to append.
  In a key, `\/` is a slash and `\\` is a backslash: `'+/a\/b=int:1'` sets the key `a/b`. Use single quotes, because the shell also removes backslashes.
  C programs can use the same [keypaths](API.md#keypaths).
* If nothing was written, the plist is displayed at the end, as JSON with long items cut. `-d` turns that off.
* `-info` prints information about the program as JSON, such as its version and build date, and quits. Arguments after it are not used.

Options that change output details use `-` to set and `+` to clear: `-pretty`, `-xhead`, `-xml1`, `-sorted`, `-noes`, `-html`, `-strict`, `-typed`, `-alldocs`, `-strings`, `-nocomp`, `-maxcomp`.

Dictionary keys keep the order they have in the file, and new keys go last. `-sorted` sorts them, in the files written and in the display.
`-unsorted` was removed in 4.4, because it is now the default.

## The display

The default display is JSON. Long items are cut, and the cut place says how much is missing:

    {
      "icon" : {"CF$Data":"iVBORw0KGgoAAAANSUhE"... 48213 bytes},
      "list" : [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, ... 9990 more],
      "long" : "Lorem ipsum dolor sit amet, consectetur adipiscing elit, sed"... 126 more,
      "name" : "Demo"
    }

| Item | Limit |
|---|---|
| Strings and keys | 60 characters |
| Data | 20 base64 characters, then the total number of bytes |
| Arrays | 10 items; `-l:N` sets another number |
| Dictionaries | 50 keys |
| Nesting | 10 levels; `-p:N` sets another number, up to 100. Deeper ones show as `{... 3 keys}` or `[... 3 items]` |

* `-l:0` cuts nothing, down to 100 levels.
* The `...` is outside the quotes, so output with something cut is not JSON and does not load. Output with nothing cut is JSON and loads.
* What JSON can't hold is shown in `<>`, and does not load either: `<Float 1.5>`, `<Real inf>`, `<Keyword "name" : 3>`, `<not UTF-8 "a\xFF">`. A cut string that is the whole plist is also in `<>`.
* `-dj` displays all of the plist as JSON, never cut. Use it, or `-ej -w:FILE`, in scripts.
* `-dl` displays a list with the type of each number, such as `<huge>[88]`, which was the default before 4.4.
* `-dn` displays also after a file was written. `-da`, `-dc`, `-dy`, `-dt`, `-dx` and `-ds` display Apple XML, Coda-C XML, YAML, TOML, NeXTSTEP text and C source.

## Recipes

    coda-list in.plist -ej -pretty -w:out.json        # Apple XML to pretty JSON
    coda-list in.json -eb -w:out.bplist               # JSON to binary
    coda-list in.plist +/version=int:2 -w             # edit in place, keys stay in order
    coda-list in.plist -sorted -w:out.plist           # sort the keys
    coda-list in.plist -/secret -w:clean.plist        # remove a key
    coda-list a.plist +/extra=./b.plist:/section -w:merged.plist   # copy part of another file in
    coda-list in.plist -strict -t                     # test which output formats can hold this plist
    coda-list in.toml -ey -w:out.yaml                 # TOML to YAML
    coda-list -alldocs k8s.yaml -ej -w:all.json       # every document of a YAML file, as one JSON list
    coda-list de.json -ex -strings -w:de.strings      # a .strings file; notes in one that is loaded are not kept
    coda-list old.ini -ej -pretty -w:new.json         # INI to JSON, every value a string
    coda-list -ini -typed app.conf -et -w:app.toml    # INI under another name, with numbers and booleans
    coda-list in.json -es -w:settings.c               # C source with settings_plist()
    cat in.json | coda-list - -ea -w:-                # stdin to stdout

Value types for `+`: `dict`, `array`, `true`, `false`, `null`, `jsonnull`, `string:`, `int:`, `uid:`, `date:`, `real:`, `float:`, `int128:` (low:high), `data:` (base64),
`datafile:`, `textfile:`, a path into a file (`./FILE[:KEYPATH]`), a path into the current plist (`:KEYPATH`), or a JSON5 string. `null` is for arrays: in a dictionary it adds nothing, so use `jsonnull` there.

If a command fails, including a write to a full disk, `coda-list` prints a message and exits with a non-zero status.

Run `coda-list -h` for usage, `-he` for the encoding flags and `-ho` for object types.
