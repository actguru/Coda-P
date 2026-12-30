#!/bin/sh
# Tests for the default display of coda-list.  Run by:  make    Usage: t_list.sh <coda-list program>
LIST=$1; DIR=$(mktemp -d) || exit 1
trap 'rm -rf "$DIR"' EXIT
# Windows: a path that coda-list understands, and no changes to arguments that look like paths
if command -v cygpath > /dev/null 2>&1; then DIR=$(cygpath -m "$DIR"); export MSYS2_ARG_CONV_EXCL='*'; fi
count=0; bad=0
fail() { bad=$((bad+1)); printf 't_list: %.1500s\n' "$1"; }
[ -x "$LIST" ] || { echo "t_list: no program ($LIST)"; exit 1; }

# Windows gives a program its arguments in the code page of the system, mostly not UTF-8: then the checks with an é are left out
ascii=; skipped=0; [ "$("$LIST" +/=string:é 2>&1)" = '"é"' ] || case "$(uname -s)" in MINGW*|MSYS*|CYGWIN*) ascii=1 ;; esac
left_out() { [ -n "$ascii" ] || return 1; case "$*" in *é*) skipped=$((skipped+1)); return 0 ;; esac; return 1; }

# show <expected text> <coda-list arguments...>: the exact output
show() { left_out "$@" && return; want=$1; shift; count=$((count+1))
	got=$("$LIST" "$@" 2>&1) || fail "exit status, $*"
	[ "$got" = "$want" ] || fail "$*
--- expected
$want
--- got
$got"; }

# refused <arguments...>: the output does not load, in any format
refused() { left_out "$@" && return; count=$((count+1))
	"$LIST" "$@" > "$DIR/cut" 2>&1 || fail "exit status, $*"
	if "$LIST" "$DIR/cut" -d > /dev/null 2>&1; then fail "cut output loads: $*
$(head -c 300 "$DIR/cut")"; fi; }

# same <arguments...>: the output loads, and is the same plist that -dj shows
same() { left_out "$@" && return; count=$((count+1))
	"$LIST" "$@" > "$DIR/a.json" && "$LIST" "$@" -dj > "$DIR/b.json" || fail "exit status, $*"
	"$LIST" "$DIR/a.json" -dc > "$DIR/a.clist" 2>&1 || fail "does not load: $*"
	"$LIST" "$DIR/b.json" -dc > "$DIR/b.clist" 2>&1
	# cksum and not cmp, which MSYS2 does not have by itself
	[ "$(cksum < "$DIR/a.clist")" = "$(cksum < "$DIR/b.clist")" ] || fail "loads as something else: $*"; }

numbers() { awk -v n="$1" 'BEGIN { printf "["; for(j=1;j<=n;++j) printf "%s%d",(j>1?",":""),j; print "]" }'; }
keys()    { awk -v n="$1" 'BEGIN { printf "{"; for(j=1;j<=n;++j) printf "%sk%04d:%d",(j>1?",":""),j,j; print "}" }'; }
repeat()  { awk -v n="$1" -v s="$2" 'BEGIN { for(j=0;j<n;++j) printf "%s",s }'; }
nested()  { printf '%s%s' "$(repeat "$1" '[')" "$(repeat "$1" ']')"; }

# Nothing cut
show '{}' +/=dict
show '[]' +/=array
show 'null' +/=null
show '"abc"' +/=string:abc
show '-5' +/=int:-5
show '[1, 2.3, true, null, 1e+300]' '+/=[1,2.3,true,null,1e300]'
show '{
  "a" : [
    [1, 2],
    {},
    "x"
  ],
  "b" : {"CF$Data":"aGVsbG8="},
  "c" : {"CF$Date":"1971-12-31T23:23:59Z"},
  "d" : {"CF$UID":3},
  "e" : null
}' '+/={a:[[1,2],{},"x"]}' +/b=data:aGVsbG8= +/c=date:1971-12-31T23:23:59Z +/d=uid:3 +/e=jsonnull
show '"q\" b\\ / \t \n \u0001 \u0000 é"' '+/="q\" b\\ / \t \n \u0001 \u0000 é"'
same '+/={a:[[1,2.5],{},"x",0.1,1e-7,-3],"":"q\"\\/\t\n\r\f\b\u0001\u0000é😀",n:null,t:true}' +/i=int128:1:2 +/u=uid:3 +/d=data:aGVsbG8=
same "+/=$(numbers 10)"
same "+/=$(keys 50)"

# Strings and keys: 60 characters, whole UTF-8 characters only
S60=$(repeat 60 é)
show "\"$S60\"" "+/=string:$S60"
show "[
  \"$S60\"... 1 more
]" "+/=[\"${S60}z\"]"
show "<\"$S60\"... 2 more>" "+/=string:${S60}zz"
show "{
  \"$S60\"... 2 more : 1
}" "+/$S60"zz=int:1

# Data: 20 base64 characters
show '{"CF$Data":"QUJDREVGR0hJSktMTU5P"}' +/=data:QUJDREVGR0hJSktMTU5P
show '{"CF$Data":"QUJDREVGR0hJSktMTU5P"... 16 bytes}' +/=data:QUJDREVGR0hJSktMTU5PUA==

# Arrays, dictionaries, levels, and the options
show '[1, 2, 3, 4, 5, 6, 7, 8, 9, 10, ... 1 more]' "+/=$(numbers 11)"
show '[1, 2, ... 9 more]' "+/=$(numbers 11)" -l:2
show '[
  "a",
  ... 2 more
]' '+/=["a","b","c"]' -l:1
show '{
  "a" : {... 1 key},
  "b" : [... 2 items],
  "c" : {},
  "d" : []
}' '+/={a:{x:1},b:[1,2],c:{},d:[]}' -p:1
"$LIST" "+/=$(keys 53)" > "$DIR/out"; count=$((count+1))
[ "$(tail -n 3 "$DIR/out")" = '  "k0050" : 50,
  ... 3 more
}' ] || fail "50 keys"

# Keys: the plist's own order, or sorted
P='+/={z:1,b:{y:2,a:3}}'
show '{
  "z" : 1,
  "b" : {
    "y" : 2,
    "a" : 3
  }
}' "$P"
show "$("$LIST" "$P")" "$P" -sorted +sorted
show '{
  "b" : {
    "a" : 3,
    "y" : 2
  },
  "z" : 1
}' "$P" -sorted
show 'z=<huge>[1]
b=<dict[2]>
	y=<huge>[2]
	a=<huge>[3]' "$P" -dl
show 'b=<dict[2]>
	a=<huge>[3]
	y=<huge>[2]
z=<huge>[1]' "$P" -dl -sorted
Q='+/={b:{a:3,y:2},z:1}'                       # the same, added in sorted order
for how in -da -dc -dj -dy -dt -dx -ds; do
	show "$("$LIST" "$Q" $how)" "$P" $how -sorted
	count=$((count+1)); [ "$("$LIST" "$P" $how)" != "$("$LIST" "$Q" $how)" ] || fail "sorted by default: $how"
done
printf '{"z":1,"b":2,"m":3}' > "$DIR/order.json"; count=$((count+2))
"$LIST" "$DIR/order.json" +/b=int:4 +/c=int:5 -w || fail "edit in place"
[ "$(cat "$DIR/order.json")" = '{"z":1,"b":4,"m":3,"c":5}' ] || fail "-w changed the order: $(cat "$DIR/order.json")"
"$LIST" "$DIR/order.json" -sorted -w || fail "edit in place, sorted"
[ "$(cat "$DIR/order.json")" = '{"b":4,"c":5,"m":3,"z":1}' ] || fail "-w -sorted: $(cat "$DIR/order.json")"

# Binary through <stdout> and <stdin>: no byte may change, such as a line feed, a carriage return or a control-Z
count=$((count+1))
"$LIST" '+/=[10,13,26,"\r\n\n"]' -eb -w:- > "$DIR/pipe.bin" || fail "binary to <stdout>"
"$LIST" - -dj < "$DIR/pipe.bin" > "$DIR/pipe.txt" || fail "binary from <stdin>"
[ "$("$LIST" '+/=[10,13,26,"\r\n\n"]' -dj | cksum)" = "$(cksum < "$DIR/pipe.txt")" ] || fail "binary through a pipe: $(cat "$DIR/pipe.txt")"

# INI: by the end of the file name or with -ini, never from the contents
printf 'zip = 01234\r\n[server]\r\nport = 8080\r\non = True\r\n' > "$DIR/a.ini"; cp "$DIR/a.ini" "$DIR/b.INI"; cp "$DIR/a.ini" "$DIR/a.conf"
TEXT='{
  "zip" : "01234",
  "server" : {
    "port" : "8080",
    "on" : "True"
  }
}'
TYPED='{
  "zip" : "01234",
  "server" : {
    "port" : 8080,
    "on" : true
  }
}'
show "$TEXT" "$DIR/a.ini"
show "$TEXT" "$DIR/b.INI"
show "$TEXT" -ini "$DIR/a.conf"
show "$TYPED" -typed "$DIR/a.ini"
show "$TEXT" -typed +typed "$DIR/a.ini"
show '8080' -typed "+/=$DIR/a.ini:/server/port"
count=$((count+6))
# every document of a YAML file
printf 'a: 1\n---\n- b\n---\n' > "$DIR/docs.yaml"
show '{
  "a" : 1
}' "$DIR/docs.yaml"
[ "$("$LIST" -alldocs "$DIR/docs.yaml" -ej -w:-)" = '[{"a":1},["b"],null]' ] || fail "-alldocs, saved as JSON"
[ "$("$LIST" -alldocs "$DIR/docs.yaml" -ey -w:-)" = "$(printf -- '---\na: 1\n---\n- b\n---\nnull')" ] || fail "-alldocs, saved as YAML"
[ "$("$LIST" -alldocs "$DIR/docs.yaml" +alldocs -ey -w:-)" = "$(printf -- '---\n- a: 1\n- - b\n- null')" ] || fail "+alldocs"
count=$((count+3))
# a .strings file
printf '"OK" = "OK";\n"n" = "5";\n' > "$DIR/want.strings"
"$LIST" '+/OK=string:OK' +/n=int:5 -ex -strings "-w:$DIR/a.strings" && [ "$(cksum < "$DIR/a.strings")" = "$(cksum < "$DIR/want.strings")" ] || fail "-strings"
[ "$("$LIST" "$DIR/a.strings" -strings -w:-)" = "$(cat "$DIR/want.strings")" ] || fail "-strings, from a .strings file"
[ "$("$LIST" "$DIR/a.strings" -strings -dx)" = "$(cat "$DIR/want.strings")" ] || fail "-strings -dx"
[ "$("$LIST" "$DIR/a.strings" -strings +strings -w:- | head -n 1)" = '// !$*UTF8*$!' ] || fail "+strings"
if "$LIST" '+/a=[1]' -ex -strings -w:- > /dev/null 2>&1; then fail "-strings with an array"; fi
count=$((count+5))
[ "$("$LIST" -ini - < "$DIR/a.conf")" = "$TEXT" ] || fail "INI from <stdin>"
if "$LIST" "$DIR/a.conf" > /dev/null 2>&1; then fail "INI without -ini"; fi
if "$LIST" +ini "$DIR/a.ini" > /dev/null 2>&1; then fail "INI with +ini"; fi
if "$LIST" "$DIR/a.ini" -w > "$DIR/out" 2>&1; then fail "INI was saved"; fi
grep -q 'can only be loaded' "$DIR/out" || fail "message for saving INI: $(cat "$DIR/out")"
[ "$(cksum < "$DIR/a.ini")" = "$(cksum < "$DIR/a.conf")" ] || fail "a refused save changed the file"
show '{"zip":"01234","server":{"port":"8080","on":"True"}}' "$DIR/a.ini" -ej -w:-

# Keypaths: in a key \/ is a slash and \\ is a backslash
show '{
  "a/b" : 1,
  "m\\n" : [5, 2, 3],
  "~1" : 6,
  "k" : <Keyword "w" : 7>
}' '+/={"a/b":0,"m\\n":[1,2],"c/d":4}' '+/a\/b=int:1' '+/m\\n/0=int:5' '+/m\\n/+=int:3' '-/c\/d' -/none '+/~1=int:6' +/k=keyword:w:1 +/k/0=int:7
show '3' '+/={"a/b":[3]}' '+/=:/a\/b/0'
count=$((count+1)); "$LIST" -v +/x=null -/y > "$DIR/out" 2>&1 || fail "exit status, -v +/x=null -/y"
# on Windows the messages, which go to <stderr>, end in \r\n
[ "$(tr -d '\r' < "$DIR/out")" = "--- null adds no key(/x) to a dictionary, use jsonnull ---
--- can't remove undefined key(/y)? ---
{}" ] || fail "messages of -v: $(cat "$DIR/out")"
for arg in +/a/3=true +/a/x=true +/a/1x=true +/a/-1=true +/x/y=true +/a/0/x=true +/b=:/x +/b=:/a/3 -/a/2 -/a/4294967296 '+/a\b=true' '-/a\' -/x/y -/a/0/x; do count=$((count+1))
	"$LIST" '+/={a:[1,2]}' "$arg" > "$DIR/out" 2>&1 && fail "accepted: $arg"
	grep -q '^\*\*\* path(/' "$DIR/out" || fail "message for $arg: $(cat "$DIR/out")"
done

# What JSON can't hold
show '{
  "f" : <Float 1.5>,
  "k" : <Keyword "w" : [1]>,
  "r" : <Real inf>
}' +/f=float:1.5 '+/k=keyword:w:[1]' +/r=real:inf
printf '<codalist><string>a\377b</string></codalist>' > "$DIR/bytes.clist"
show '<not UTF-8 "a\xFFb">' "$DIR/bytes.clist"

# No cut output loads, wherever the cut is
refused "+/=$(numbers 11)"
refused "+/=$(keys 51)"
refused '+/=["a","b","c"]' -l:1
refused "+/=string:${S60}z"
refused "+/=[\"${S60}z\"]"
refused "+/a=string:${S60}z"
refused "+/${S60}z=int:1"
refused +/=data:QUJDREVGR0hJSktMTU5PUA==
refused +/a=data:QUJDREVGR0hJSktMTU5PUA==
refused '+/={a:{x:1}}' -p:1
refused '+/={a:[1]}' -p:1
refused '+/=[[1]]' -p:1
refused "+/=$(nested 12)"
refused +/=float:1.5
refused +/=real:inf
refused +/a=float:1.5
refused +/a=real:nan
refused +/k=keyword:w:int:1
refused +/=keyword:w:int:1
refused "$DIR/bytes.clist"

# -info prints one JSON dictionary and quits, so what follows it is not used.  -i is not a prefix
count=$((count+3))
"$LIST" -info > "$DIR/info.json" || fail "-info: exit status"
version=$(sed -n 's/^.*#define QVersion[^"]*"\([^"]*\)".*$/\1/p' ../coda-list.c)
[ "$("$LIST" "+/=$DIR/info.json:/Version" -dj 2>&1)" = "\"$version\"" ] || fail "-info: not JSON with the version $version"
"$LIST" -info no-such-file > /dev/null 2>&1 || fail "-info: did not quit"
for arg in -infox -ix; do count=$((count+1)); "$LIST" "$arg" > /dev/null 2>&1 && fail "accepted: $arg"; done

# -l:0 cuts nothing
same "+/=$(numbers 3000)" -l:0
same "+/=$(keys 1000)" "+/s=string:$(repeat 500 aé)" "+/d=data:$(repeat 500 QUJD)QQ==" -l:0
same "+/=$(nested 99)" -l:0

# The list of types, and bad options
show 'a=<array[1]>
	<huge>[1]
b=<real>[2.500]' '+/={a:[1],b:2.5}' -dl
for arg in -unsorted +unsorted -l: -l:x -l:-1 -l:9999999999; do count=$((count+1))
	"$LIST" +/=dict "$arg" > /dev/null 2>&1 && fail "accepted: $arg"
done

[ $skipped = 0 ] || echo "  note: arguments are not UTF-8 here, so $skipped checks were skipped"
green=; red=; off=
if [ -t 1 ] && [ -z "$NO_COLOR" ]; then
	green=$(printf '\033[1;30;42m'); red=$(printf '\033[1;37;41m'); off=$(printf '\033[0m')
fi
if [ $bad = 0 ]; then echo "$green PASS $off t_list.sh  $count checks"; exit 0; fi
echo "$red FAIL $off t_list.sh  $bad of $count checks"; exit 1
