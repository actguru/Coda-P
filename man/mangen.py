#!/usr/bin/env python3
"""mangen: generate Coda-P reference pages (adapted from the Coda-C generator) from coda-c.h plus a file of short entries.

  python3 mangen.py --header ../coda-p.h --entries entries.txt --out build [--check-examples ../coda-c.c ../coda-p.c --coda-c-dir DIR]
  [--coverage]   list header names that no entry documents (fails if any); the #if CODA_C_RAW block is left out
  [--raw]        document only that block (entries-raw.txt); [--known entries.txt] lets see: lines point at the main pages

Outputs
  <out>/man3/<Name>.3coda-p    one mdoc page per entry, plus a ".so" redirect for each alias
                               (not for an alias that differs from a page only in case: on macOS and Windows it would overwrite the page)
  <out>/REFERENCE.md           the same entries as one Markdown page

The signatures come from the header, so they cannot drift.  The version comes from the header's
first comment.  The date is today's, or SOURCE_DATE_EPOCH when set.  Every name an entry lists
must exist in the header, every "see:" target must be an entry (or a listed outside page), and with
--check-examples each example is compiled with AddressSanitizer/UBSan and run, and its output is
compared with the "expect:" block when there is one.

Entry format (entries.txt):
  @Name                         starts an entry; Name is the page name (a function in the header)
  names: Name alias1 alias2     optional, other names documented on the same page (macros)
  group: Array                  section of REFERENCE.md
  summary: one line             the .Nd line
  usage:                        optional, for macros that have no function declaration: one call per line,
                                like  name(arg, arg, ...)  (replaces the signatures taken from the header)
  see: other Names (outside:strlen(3))
  description:                  indented block; a blank line starts a new paragraph
  returns: / errors: / notes:   indented blocks, same rules
  example:                      indented code; wrapped in main() unless it defines one
  expect:                       optional exact stdout of the example
Markup inside blocks:  {param}  [Type]  func()  NULL  `literal`
"""
import argparse, datetime, os, re, subprocess, sys, tempfile, textwrap

OUTSIDE = {"strlen(3)", "calloc(3)", "free(3)", "memcpy(3)", "memset(3)", "memcmp(3)", "bzero(3)", "strcpy(3)", "strcmp(3)", "printf(3)", "sizeof(3)",
           "gmtime(3)", "fopen(3)", "fread(3)", "fwrite(3)", "fputc(3)", "qsort(3)", "strncmp(3)", "snprintf(3)"}   # outside pages that "see:" may name; Coda-C pages are written outside:Name(3coda-c)
LIB, SEC, TITLE, INCLUDE, COPYRIGHT = "coda-p", "3coda-p", "Coda-P Library", "coda-p.h", "Copyright (c) 2026, Stephen M. Jones, All rights reserved."
def outside_ok(s):
    return s in OUTSIDE or re.fullmatch(r"\w+\(3coda-c\)", s) is not None

def die(msg):
    sys.exit("mangen: " + msg)

# ------------------------------------------------------------------ header
def read_header(path):
    text = open(path).read()
    m = re.search(r"Version\s+(\d+(?:\.\d+)*)", text.split("\n", 3)[1])
    if not m:
        die("no 'Version x.y' on line 2 of " + path)
    return text, m.group(1)

def strip_attrs(s):
    return re.sub(r"\$[A-Z0-9_]+\s*", "", s)           # $CONSUMED, $RETNONZERO ... annotations

def find_decl(header, name):
    """Return (return_type, [params]) for a function declared in the header."""
    for m in re.finditer(r"^[ \t]*([A-Za-z_\$][\w \t\*\$]*?)[ \t]*\b" + re.escape(name) + r"[ \t]*\(", header, re.M):
        i, depth = m.end(), 1
        while i < len(header) and depth:                      # balanced scan: params may hold (*fn)(...)
            depth += {"(": 1, ")": -1}.get(header[i], 0); i += 1
        if depth or not re.match(r"[ \t]*;", header[i:]):
            continue                                          # a call or a definition, not a declaration
        inner = header[m.end():i - 1]
        ret = strip_attrs(m.group(1)).strip()
        ret = re.sub(r"^(extern|static)\s+", "", ret)
        params, cur, d = [], "", 0
        for ch in inner:
            if ch == "," and d == 0: params.append(cur); cur = ""; continue
            d += {"(": 1, ")": -1}.get(ch, 0); cur += ch
        params.append(cur)
        params = [strip_attrs(p).strip() for p in params if p.strip()] or ["void"]
        return ret, params
    return None

def has_define(header, name):
    return re.search(r"^\s*#\s*define\s+" + re.escape(name) + r"\b", header, re.M) is not None

# ------------------------------------------------------------------ entries
class Entry:
    def __init__(self, name):
        self.name = name; self.names = [name]; self.group = "Other"; self.summary = ""
        self.see = []; self.blocks = {}; self.lineno = 0

def parse_entries(path):
    entries, cur, key = [], None, None
    for n, raw in enumerate(open(path).read().split("\n"), 1):
        if raw.startswith("#") and key is None:
            continue
        if raw.startswith("@"):
            cur = Entry(raw[1:].strip()); cur.lineno = n; entries.append(cur); key = None
            continue
        if cur is None:
            if raw.strip():
                die("%s:%d: text before the first @entry" % (path, n))
            continue
        if raw.startswith((" ", "\t")) or (raw == "" and key):
            if key is None:
                die("%s:%d: indented text with no block key" % (path, n))
            cur.blocks[key].append(raw[2:] if raw.startswith("  ") else raw.lstrip("\t"))
            continue
        if not raw.strip():
            continue
        m = re.match(r"(\w+):\s*(.*)$", raw)
        if not m:
            die("%s:%d: cannot read line: %r" % (path, n, raw))
        k, v = m.group(1), m.group(2)
        if k == "names": cur.names = v.split()
        elif k == "group": cur.group = v
        elif k == "summary": cur.summary = v
        elif k == "see": cur.see = v.split()
        elif k in ("usage", "description", "returns", "errors", "notes", "example", "expect"):
            cur.blocks[k] = []; key = k
            if v: cur.blocks[k].append(v)
            continue
        else:
            die("%s:%d: unknown key %r" % (path, n, k))
        key = None
    for e in entries:
        for k in e.blocks:
            while e.blocks[k] and e.blocks[k][-1] == "":
                e.blocks[k].pop()
    return entries

def paragraphs(lines):
    out, cur = [], []
    for l in lines:
        if l.strip() == "":
            if cur: out.append(" ".join(cur)); cur = []
        else:
            cur.append(l.strip())
    if cur: out.append(" ".join(cur))
    return out

# ------------------------------------------------------------------ markup
TOKEN = re.compile(r"^(?P<pre>)(?P<body>\{[^}]+\}|\[[^\]]+\]|\w+\(\)|NULL|`[^`]+`)(?P<post>[.,;:)]*)$")

def to_mdoc(par):
    """One paragraph of markup -> mdoc lines."""
    out, plain = [], []
    ABBREV = {"e.g.", "i.e.", "etc.", "vs."}
    def flush():
        if plain:
            # mdoc style: a new sentence starts on a new line, or mandoc -Tlint warns
            lines, cur = [], []
            for i, w in enumerate(plain):
                cur.append(w)
                nxt = plain[i + 1] if i + 1 < len(plain) else ""
                if w[-1:] in ".!?" and len(w) > 1 and w not in ABBREV and nxt[:1].isupper():
                    lines.append(" ".join(cur)); cur = []
            if cur: lines.append(" ".join(cur))
            plain.clear()
            for line in lines:
                out.append(("\\&" + line) if line[0] in ".'" else line)
    for tok in par.split():
        m = TOKEN.match(tok)
        if not m:
            plain.append(tok.replace("\\", "\\e")); continue
        flush()
        b, post = m.group("body"), m.group("post")
        if b[0] == "{": mac, arg = ".Fa", b[1:-1]
        elif b[0] == "[": mac, arg = ".Vt", b[1:-1]
        elif b == "NULL": mac, arg = ".Dv", "NULL"
        elif b[0] == "`": mac, arg = ".Ql", b[1:-1].replace("\\", "\\e")
        else: mac, arg = ".Fn", b[:-2]
        out.append("%s %s%s" % (mac, arg, (" " + post) if post else ""))
    flush()
    return out

def to_md(par):
    def rep(m):
        b = m.group("body")
        if b[0] == "{": r = "`%s`" % b[1:-1]
        elif b[0] == "[": r = "`%s`" % b[1:-1]
        elif b == "NULL": r = "`NULL`"
        elif b[0] == "`": r = b
        else: r = "`%s`" % b
        return m.group("pre") + r + m.group("post")
    return " ".join(
        TOKEN.sub(rep, t) if TOKEN.match(t) else t for t in par.split())

# ------------------------------------------------------------------ rendering
def synopsis(header, e):
    """[(ret, name, params)] for the entry's names, signatures from the header."""
    if "usage" in e.blocks:      # macros with no declaration to copy; declared names in "names:" are added after
        out, shown = [], set()
        for line in e.blocks["usage"]:
            u = re.match(r"(\w+)\((.*)\)$", line.strip())
            first = re.match(r"\w+", line.strip())
            if not first: die("%s: cannot read usage line %r" % (e.name, line))
            nm = first.group(0)
            if not has_define(header, nm) and not find_decl(header, nm):
                die("%s: %s is neither #defined nor declared in the header" % (e.name, nm))
            shown.add(nm)
            if u: out.append(("", nm, [p.strip() for p in u.group(2).split(",")]))
            else: out.append(("", None, line.strip()))          # a literal line, such as: cleanO Obj x = ...;
        d = find_decl(header, e.name)
        for nm in e.names:
            if nm in shown: continue
            dd = find_decl(header, nm)
            if dd: out.append((dd[0], nm, dd[1]))
            elif d and has_define(header, nm): out.append((d[0], nm, d[1]))
            elif not has_define(header, nm): die("%s: %s is neither declared nor #defined in the header" % (e.name, nm))
        return out
    d = find_decl(header, e.name)
    if not d:
        die("%s: no declaration of %s(...) found in the header" % (e.name, e.name))
    out = []
    for nm in e.names:
        if nm == e.name:
            out.append((d[0], nm, d[1])); continue
        dd = find_decl(header, nm)
        if dd: out.append((dd[0], nm, dd[1])); continue
        if not has_define(header, nm):
            die("%s: %s is neither declared nor #defined in the header" % (e.name, nm))
        out.append((d[0], nm, d[1]))                      # macro alias: same signature as the function
    return out

def mdesc(nm):
    """Escape a macro argument that mandoc would take for a macro name, such as Os."""
    return "\\&" + nm if re.fullmatch(r"[A-Z][a-z]", nm) else nm

def render_man(e, sig, version, date):
    L = [".Dd " + date, '.Dt %s %s "%s  Version %s"' % (e.name.upper(), SEC, TITLE, version),
         ".Os Multiplatform", ".Sh NAME"]
    for i, nm in enumerate(e.names):
        L.append(".Nm %s%s" % (mdesc(nm), " ," if i < len(e.names) - 1 else ""))
    L += [".Nd " + e.summary, ".Sh LIBRARY", LIB + " (-lcoda-p -lcoda-c)", ".Sh SYNOPSIS", ".In " + INCLUDE]
    for ret, nm, params in sig:
        if nm is None:
            L += [".Bd -literal -offset indent", params.replace("\\", "\\e"), ".Ed"]; continue
        if ret: L.append(".Ft " + ret)
        L.append(".Fn %s %s" % (nm, " ".join('"%s"' % p if " " in p else p for p in params)))
    def section(title, key):
        if key in e.blocks:
            L.append(".Sh " + title)
            for i, par in enumerate(paragraphs(e.blocks[key])):
                if i: L.append(".Pp")
                L.extend(to_mdoc(par))
    # conventional mdoc order (mandoc -Tlint): DESCRIPTION, NOTES, RETURN VALUES, EXAMPLES, ERRORS, SEE ALSO
    section("DESCRIPTION", "description"); section("NOTES", "notes"); section("RETURN VALUES", "returns")
    if "example" in e.blocks:
        L += [".Sh EXAMPLES", ".Bd -literal -offset indent"]
        L += [("\\&" + l if l[:1] in ".'" else l).replace("\\", "\\e") if l else "" for l in e.blocks["example"]]
        L.append(".Ed")
    section("ERRORS", "errors")
    if e.see:
        L.append(".Sh SEE ALSO")
        refs = [(s[len("outside:"):] if s.startswith("outside:") else s + "(" + SEC + ")") for s in e.see]
        pairs = sorted({(r.split("(")[1][:-1], r.split("(")[0]) for r in refs}, key=lambda p: (p[0], mdesc(p[1]).lower()))   # mdoc style: by section, then name, ignoring case (mandoc -Tlint)
        for i, (sec, nm) in enumerate(pairs):
            L.append(".Xr %s %s%s" % (mdesc(nm), sec, " ," if i < len(pairs) - 1 else ""))
    L += [".Sh COPYRIGHT", COPYRIGHT]
    return "\n".join(L) + "\n"

def slug(names):
    """GitHub's anchor for the heading '### `A`, `B`'."""
    return re.sub(r"[^\w\- ]", "", ", ".join(names).lower().replace("`", "")).replace(" ", "-")

def render_md_entry(e, sig, anchors):
    L = ["### %s" % ", ".join("`%s`" % n for n in e.names), "", e.summary[:1].upper() + e.summary[1:] + ".", "", "```c"]
    for ret, nm, params in sig:
        if nm is None: L.append(params); continue
        L.append("%s%s(%s);" % (ret + " " if ret else "", nm, ", ".join(params)))
    L += ["```", ""]
    for title, key in (("", "description"), ("**Returns.** ", "returns"), ("**Errors.** ", "errors"), ("**Notes.** ", "notes")):
        if key in e.blocks:
            for i, par in enumerate(paragraphs(e.blocks[key])):
                L += [(title if i == 0 else "") + to_md(par), ""]
    if "example" in e.blocks:
        L += ["```c"] + e.blocks["example"] + ["```", ""]
    if e.see:
        L += ["See also: " + ", ".join(
            "`%s`" % s[len("outside:"):] if s.startswith("outside:") else "[`%s`](%s)" % (s, anchors[s]) for s in e.see), ""]
    return "\n".join(L)

# ------------------------------------------------------------------ example checking
def check_example(e, header_dir, lib_c, extra_inc=(), raw=False):
    code = "\n".join(e.blocks["example"]) + "\n"
    if "int main" not in code:
        code = "#include <coda-p.h>\n#include <time.h>\nint main(void) {\n" + code + "\treturn 0;\n\t}\n"
    elif "#include" not in code:
        code = "#include <coda-p.h>\n" + code
    with tempfile.TemporaryDirectory() as d:
        src, exe = os.path.join(d, "ex.c"), os.path.join(d, "ex")
        open(src, "w").write(code)
        cc = os.environ.get("CC", "gcc")
        # clang's UBSan "function" check rejects virtual calls (function pointers cast to
        # another type), so turn it off. gcc does not know the flag; "cc --version" tells them apart.
        v = subprocess.run([cc, "--version"], capture_output=True, text=True).stdout
        extra = ["-fno-sanitize=function"] if "clang" in v else []
        r = subprocess.run([cc, "-std=gnu17", "-g", "-O1", "-fsanitize=address,undefined", *extra, *(["-DCODA_C_RAW=1"] if raw else []), "-I", header_dir, *[x for d in extra_inc for x in ("-I", d)],
                            src, *lib_c, "-lm", "-o", exe], capture_output=True, text=True)
        if r.returncode:
            die("example for %s does not compile:\n%s" % (e.name, r.stderr))
        r = subprocess.run([exe], capture_output=True, text=True)
        if r.returncode or "runtime error" in r.stderr or "ERROR" in r.stderr:
            die("example for %s failed (rc=%d):\n%s" % (e.name, r.returncode, r.stderr))
        if "expect" in e.blocks:
            want = "\n".join(e.blocks["expect"]) + "\n"
            if r.stdout != want:
                die("example for %s printed %r, expected %r" % (e.name, r.stdout, want))

# ------------------------------------------------------------------ txtar
# A txtar archive is plain text: a comment, then each file as a "-- name --" line followed by its
# contents. It diffs and reviews like source. Unpack with awk (see man/Makefile), no python needed.
def write_txtar(folder, prefix, path, raw=False):
    out = ["Coda-P man pages for the CODA_C_RAW names, generated by man/mangen.py from coda-p.h and man/entries-raw.txt. Do not edit by hand.",
           "Unpack with: make -C man install-raw   (or split on the '-- name --' lines)."] if raw else [
           "Coda-P man pages, generated by man/mangen.py from coda-p.h and man/entries.txt. Do not edit by hand.",
           "Unpack with: make -C man install   (or split on the '-- name --' lines)."]
    for f in sorted(os.listdir(folder)):
        text = open(os.path.join(folder, f)).read()
        if not text.endswith("\n"): text += "\n"
        if re.search(r"^-- .* --$", text, re.M): die("%s contains a line that looks like a txtar marker" % f)
        out.append("-- %s/%s --" % (prefix, f)); out.append(text.rstrip("\n"))
    open(path, "w").write("\n".join(out) + "\n")

def coverage(header, entries_path, names):
    """Public names the header declares or defines as function-like macros, minus documented ones and '#nodoc:' names."""
    skip = set()
    for l in open(entries_path):
        if l.startswith("#nodoc:"): skip.update(l.split(":", 1)[1].split())
    found = set()
    for m in re.finditer(r"^[A-Za-z_][\w \t\*\$]*?\b(\w+)[ \t]*\([^;{]*\)[ \t]*;", header, re.M):
        if not m.group(0).lstrip().startswith(("typedef", "CodaClassDef", "extern", "static")): found.add(m.group(1))
    for m in re.finditer(r"^[ \t]*#[ \t]*define[ \t]+(\w+)\(", header, re.M): found.add(m.group(1))
    return sorted(found - set(names) - skip)

# ------------------------------------------------------------------ main
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--header", required=True); ap.add_argument("--entries", required=True)
    ap.add_argument("--out", required=True); ap.add_argument("--check-examples", nargs="+", metavar="SRC.c", help="sources to link with each example (coda-c.c coda-p.c)")
    ap.add_argument("--coda-c-dir", action="append", default=[], help="folder holding coda-c.h")
    ap.add_argument("--coverage", action="store_true", help="fail if a name declared in the header has no entry")
    ap.add_argument("--txtar", metavar="FILE", help="also write the man3 pages as a txtar archive")
    ap.add_argument("--raw", action="store_true", help="document the names coda-p.h declares only under #if CODA_C_RAW: examples are built with -DCODA_C_RAW=1 and coverage looks only at that block")
    ap.add_argument("--known", metavar="ENTRIES", help="entries file whose names may be used in see: lines (the links point at REFERENCE.md)")
    a = ap.parse_args()
    header, version = read_header(a.header)
    entries = parse_entries(a.entries)
    known = {}
    if a.known:
        for e in parse_entries(a.known):
            for n in e.names: known[n] = slug(e.names)
    if a.raw:
        m = re.search(r"^#if CODA_C_RAW\b(.*?)^#endif", header, re.M | re.S)
        if not m: die("--raw: no '#if CODA_C_RAW' block in the header")
        header_cov = m.group(1)
    else:
        header_cov = re.sub(r"^#if CODA_C_RAW\b.*?^#endif", "", header, flags=re.M | re.S)   # the raw names belong to the add-on
    names = {}
    for e in entries:
        for n in e.names:
            if n in names: die("%s listed twice (%s and %s)" % (n, names[n], e.name))
            names[n] = e.name
    for e in entries:
        if not e.summary: die("%s: no summary" % e.name)
        for s in e.see:
            if s.startswith("outside:"):
                if not outside_ok(s[len("outside:"):]): die("%s: unknown outside page %s" % (e.name, s))
            elif s not in names and s not in known: die("%s: see: %s has no entry" % (e.name, s))
    if a.coverage:
        missing = coverage(header_cov, a.entries, names)
        if missing: die("%d names declared in the header have no entry (add one, or list them on a '#nodoc:' line): %s" % (len(missing), " ".join(missing)))
    epoch = os.environ.get("SOURCE_DATE_EPOCH")
    when = datetime.datetime.fromtimestamp(int(epoch), datetime.timezone.utc) if epoch else datetime.datetime.now()
    date = when.strftime("%B %-d, %Y")
    os.makedirs(os.path.join(a.out, "man3"), exist_ok=True)
    groups = {}
    anchors = {n: "#" + slug(e.names) for e in entries for n in e.names}
    for n, s in known.items(): anchors.setdefault(n, "REFERENCE.md#" + s)
    written = {}                                          # lower-case page name -> name: macOS and Windows folders ignore case
    for e in entries:
        sig = synopsis(header, e)
        for nm in [e.name] + e.names[1:]:
            if nm.lower() in written:
                if nm == e.name: die("page names %s and %s differ only in case" % (written[nm.lower()], nm))
                continue                                  # an alias that differs from a page only in case (PList_chunk, PList_chunk_set) is that page already
            written[nm.lower()] = nm
        open(os.path.join(a.out, "man3", e.name + "." + SEC), "w").write(render_man(e, sig, version, date))
        for nm in e.names[1:]:
            if written.get(nm.lower()) != nm: continue
            open(os.path.join(a.out, "man3", nm + "." + SEC), "w").write(".so man3/%s.%s\n" % (e.name, SEC))
        groups.setdefault(e.group, []).append(render_md_entry(e, sig, anchors))
        if a.check_examples and "example" in e.blocks:
            check_example(e, os.path.dirname(os.path.abspath(a.header)), a.check_examples, a.coda_c_dir, a.raw)
    if a.raw:
        md = ["# Coda-P function reference: CODA_C_RAW names", "",
              "These names are declared in `coda-p.h` %s only when `CODA_C_RAW` is defined before it is included: they are opt-in. "
              "Generated from `entries-raw.txt` by `mangen.py`. Do not edit by hand. The other functions are in [REFERENCE.md](REFERENCE.md)." % version, ""]
    else:
        md = ["# Coda-P function reference", "",
              "Generated from `coda-p.h` %s and the entries in `entries.txt` by `mangen.py`. Do not edit by hand." % version, ""]
    for g in sorted(groups):
        md += ["## " + g, ""] + groups[g]
    open(os.path.join(a.out, "REFERENCE.md"), "w").write("\n".join(md))
    if a.txtar: write_txtar(os.path.join(a.out, "man3"), "man3", a.txtar, a.raw)
    print("mangen: %d entries, %d pages, version %s%s" % (
        len(entries), sum(len(e.names) for e in entries), version,
        ", examples checked" if a.check_examples else ""))

main()
