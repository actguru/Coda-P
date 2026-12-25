# Coda-P function reference: CODA_C_RAW names

These names are declared in `coda-p.h` 4.3 only when `CODA_C_RAW` is defined before it is included: they are opt-in. Generated from `entries-raw.txt` by `mangen.py`. Do not edit by hand. The other functions are in [REFERENCE.md](REFERENCE.md).

## Characters

### `cc_isCap`, `cc_isLow`, `cc_isAlpha`, `cc_is09`, `cc_isWhite`

Classify a character.

```c
bool cc_isCap(int c);
bool cc_isLow(int c);
bool cc_isAlpha(int c);
bool cc_is09(int c);
bool cc_isWhite(int c);
```

Tests the character `c` in the C locale, for ASCII only. `cc_isCap()` is true for `A` to `Z`, `cc_isLow()` for `a` to `z`, `cc_isAlpha()` for either, `cc_is09()` for `0` to `9`, and `cc_isWhite()` for space, tab, newline, return and form feed. A byte of 128 or more is never a letter or digit.

**Returns.** True or false.

```c
printf("%d %d %d %d\n", cc_isCap('Q'), cc_isAlpha('7'), cc_is09('7'), cc_isWhite('\t'));
```

See also: [`cc_toCap`](#cc_tocap-cc_tolow), [`cc_pos`](#cc_pos-cc_poscap-cc_revpos-cc_instring)

### `cc_toCap`, `cc_toLow`

Change the case of a character.

```c
int cc_toCap(int c);
int cc_toLow(int c);
```

`cc_toCap()` returns `c` as an upper-case letter if it is `a` to `z`, and `cc_toLow()` returns it as lower case if it is `A` to `Z`. Any other value is returned unchanged.

**Returns.** The converted character.

See also: [`cc_isCap`](#cc_iscap-cc_islow-cc_isalpha-cc_is09-cc_iswhite)

### `cc_pos`, `cc_posCap`, `cc_revPos`, `cc_inString`

Find a character in a string.

```c
cc_pos(c, str);
cc_posCap(c, str);
cc_revPos(c, str);
cc_inString(c, str);
```

`cc_pos()` returns the index of the first `c` in `str`. `cc_posCap()` does the same without regard to case. `cc_revPos()` returns the index of the last `c`. `cc_inString()` is true if `c` occurs in `str`.

**Returns.** The index, or -1 if `c` is not found. `cc_inString()` returns true or false.

```c
printf("%d %d %d %d\n", cc_pos('l', "hello"), cc_posCap('L', "hello"), cc_revPos('l', "hello"), cc_pos('z', "hello"));
```

See also: [`cs_pos`](#cs_pos-cs_poscap-cs_instring)

### `cc_count`

Count a character in a string.

```c
int cc_count(char c, char *str);
```

Counts how many times `c` occurs in `str`.

**Returns.** The count.

See also: [`cc_pos`](#cc_pos-cc_poscap-cc_revpos-cc_instring)

## Files

### `file_size`, `file_time`

Get the size or modified time of a file.

```c
huge file_size(char *path);
huge file_time(char *path);
```

`file_size()` returns the size in bytes of the file at `path`. `file_time()` returns its last modification time as seconds since 1970. Both follow symbolic links.

**Returns.** The value, or -1 if the file cannot be examined.

```c
printf("%lld\n", (long long)file_size("/nonexistent/x"));
```

See also: [`file_typeCode`](#file_typecode-file_type-file_lstype), [`Data_FromFile`](REFERENCE.md#data_fromfile)

### `file_typeCode`, `file_type`, `file_lsType`

Get the kind of a file.

```c
file_typeCode(path, reportlinks);
file_type(path);
file_lsType(path);
```

Returns a letter for the kind of file at `path`: `-` regular file, `d` directory, `l` symbolic link, `c` character device, `b` block device, `p` pipe, `s` socket, `u` anything else, and `?` if it does not exist or cannot be examined. A symbolic link is reported as `l` only if `reportlinks` is true. Otherwise the link is followed. `file_type()` is `file_typeCode()` with `reportlinks` false and `file_lsType()` with it true.

**Returns.** The letter, as an int.

```c
printf("%c %c\n", file_type("/"), file_type("/nonexistent/x"));
```

See also: [`file_size`](#file_size-file_time)

### `file_read`, `file_write`, `file_putc`

Read or write a FILE.

```c
file_read(is, buf, nel);
file_write(os, buf, nel);
file_putc(os, cc);
```

Macros for fread(3), fwrite(3) and fputc(3) with the element size 1. They are used the same way on a `FILE *`.

**Returns.** As for the C functions: `file_read()` and `file_write()` return the number of bytes transferred.

See also: [`FileMem_Open`](REFERENCE.md#filemem_open)

## Strings

### `cs_prefix`, `cs_prefixCap`, `cs_exactCap`

Test the start or whole of a string.

```c
bool cs_prefix(const char *key, const char *str);
bool cs_prefixCap(const char *key, const char *str);
bool cs_exactCap(const char *str1, const char *str2);
```

`cs_prefix()` is true if `str` starts with `key`. `cs_exactCap()` is true if the two strings are equal without regard to case. `cs_prefixCap()` ignores case too. Case is folded for ASCII letters only.

**Returns.** True or false.

```c
printf("%d %d %d\n", cs_prefix("he", "hello"), cs_prefixCap("HE", "hello"), cs_exactCap("HELLO", "hello"));
```

See also: [`cs_pos`](#cs_pos-cs_poscap-cs_instring), [`cc_toCap`](#cc_tocap-cc_tolow)

### `cs_pos`, `cs_posCap`, `cs_inString`

Find a string in a string.

```c
cs_pos(key, str);
cs_posCap(key, str);
cs_inString(key, str);
```

`cs_pos()` returns the index of the first place `key` occurs in `str`. `cs_posCap()` ignores case. `cs_inString()` is true if `key` occurs. An empty `key` is never found.

**Returns.** The index, or -1 if `key` is not found.

```c
printf("%d %d %d\n", cs_pos("lo", "hello"), cs_posCap("LO", "hello"), cs_pos("", "hello"));
```

See also: [`cc_pos`](#cc_pos-cc_poscap-cc_revpos-cc_instring), [`cs_prefix`](#cs_prefix-cs_prefixcap-cs_exactcap)

### `cs_copy`

Copy a string.

```c
void cs_copy(char *dest, const char *sour);
```

Copies `sour`, with its terminating zero, to `dest`. `dest` must have room for it. Unlike strcpy(3) it is safe when `dest` is before `sour` in the same buffer.

**Returns.** Nothing.

### `coda_strtod`, `coda_strtof`, `coda_strtoull`, `coda_snprintf`

Convert numbers in the C locale.

```c
double coda_strtod(const char *str, char **end);
float coda_strtof(const char *str, char **end);
uhuge coda_strtoull(const char *str, char **end, int base);
int coda_snprintf(char *buf, size_t size, const char *format, ...);
```

These work as strtod(3), strtof(3), strtoull(3) and snprintf(3) do in the C locale: the decimal point is always a period, whatever locale the program has set. A setlocale(3) call in another thread does not affect them.

**Returns.** As the C library functions do. On Windows, `coda_snprintf()` returns a negative number if the text did not fit in `buf`.

**Notes.** When CODA_C_RAW is 1, coda-p.h marks strtod(3) and strtof(3) as deprecated, because they follow the program's locale. Define it as 2 to get these names without that warning.

```c
char buf[32]; coda_snprintf(buf, sizeof(buf), "%.2f", coda_strtod("3.25", 0));
printf("%s\n", buf);
```

See also: [`cs_toInt4`](#cs_toint4-cs_toreal)

### `cs_toInt4`, `cs_toReal`

Convert text to a number.

```c
int4 cs_toInt4(const char *string);
double cs_toReal(const char *string);
```

`cs_toInt4()` reads a decimal integer from `string` as strtol(3) does, and `cs_toReal()` reads a floating point number as strtod(3) does in the C locale: the decimal point is always a period, whatever locale the program has set. Neither reports an error: text that is not a number gives 0.

**Returns.** The number.

See also: [`Huge2_FromString`](REFERENCE.md#huge2_fromstring)

### `cs_cap`, `cs_low`

Change the case of a string in place.

```c
char* cs_cap(char *str);
char* cs_low(char *str);
```

`cs_cap()` changes every `a` to `z` in `str` to upper case. `cs_low()` changes every `A` to `Z` to lower case. Other characters are left alone.

**Returns.** `str`.

```c
char s[] = "Hello";
cs_cap(s);
printf("%s ", s);
cs_low(s);
printf("%s\n", s);
```

See also: [`cc_toCap`](#cc_tocap-cc_tolow)

### `cs_ccChange`

Replace one character with another in a string.

```c
void cs_ccChange(char *str, char f, char t);
```

Changes every `f` in `str` to `t`.

**Returns.** Nothing.

See also: [`cs_rmc`](#cs_rmc)

### `cs_reverse`

Reverse a string in place.

```c
void cs_reverse(char *a);
```

Reverses the bytes of `a`. It does not know about UTF-8, so a multi-byte character is reversed too.

**Returns.** Nothing.

See also: [`cs_cap`](#cs_cap-cs_low)

### `cs_rmc`

Remove a character from a string.

```c
int cs_rmc(char *a, char c);
```

Removes every `c` from `a`, in place.

**Returns.** The number of characters removed.

```c
char s[] = "a-b-c";
int n = cs_rmc(s, '-');
printf("%s %d\n", s, n);
```

See also: [`cs_ccChange`](#cs_ccchange)

### `cs_sortCap`

Compare two strings without regard to case.

```c
int cs_sortCap(const char *s1, const char *s2);
```

Compares `s1` and `s2` byte by byte, folding ASCII letters to upper case, as strcmp(3) does otherwise. It can be used to sort strings, wrapped in a function with the type that `Array_sort2()` needs.

**Returns.** A number below 0, 0 or above 0 as `s1` sorts before, equal to or after `s2`.

See also: [`cs_exactCap`](#cs_prefix-cs_prefixcap-cs_exactcap), [`Array_sort2`](REFERENCE.md#array_sort2)

### `cs_leftTrim`, `cs_rightTrim`, `cs_trim`

Remove white space from the ends of a string.

```c
void cs_leftTrim(char *str);
void cs_rightTrim(char *str);
void cs_trim(char *str);
```

`cs_leftTrim()` removes white space from the start of `str`, `cs_rightTrim()` from the end and `cs_trim()` from both, all in place. White space is as for `cc_isWhite()`.

**Returns.** Nothing.

```c
char s[] = "  hi there \n";
cs_trim(s);
printf("[%s]\n", s);
```

See also: [`cc_isWhite`](#cc_iscap-cc_islow-cc_isalpha-cc_is09-cc_iswhite)

### `cs_suffix`, `cs_suffixCap`

Test the end of a string.

```c
bool cs_suffix(const char *key, const char *str);
bool cs_suffixCap(const char *key, const char *str);
```

`cs_suffix()` is true if `str` ends with `key`. It is false for an empty `key`. `cs_suffixCap()` ignores case. Case is folded for ASCII letters only.

**Returns.** True or false.

```c
printf("%d %d %d\n", cs_suffix("lo", "hello"), cs_suffixCap("LO", "hello"), cs_suffix("", "hello"));
```

See also: [`cs_prefix`](#cs_prefix-cs_prefixcap-cs_exactcap)

## Unicode

### `uc_codes`, `uc_count`, `uc_faults`, `uc_scan`

Count the characters in UTF-8 text.

```c
int uc_codes(char* ustr);
int uc_count(char *ustr, int codes);
int uc_faults(char *ustr);
int uc_scan(char *ustr, int lenOrNeg1, int codes, int *counter, int *faults);
```

These functions walk UTF-8 text. A character that is not valid UTF-8 counts as one code, and is called a fault.

`uc_codes()` returns the number of codes in the zero-terminated `ustr`. `uc_faults()` returns the number of faults. `uc_count()` returns the number of bytes taken by the first `codes` codes.

`uc_scan()` does all of this at once. It reads `lenOrNeg1` bytes, or up to the terminating zero if that is -1, and stops after `codes` codes if `codes` is not negative. It returns the number of codes, sets `counter` to the number of bytes read and `faults` to the number of faults. `counter` and `faults` can be `NULL`.

**Returns.** The count of codes, bytes or faults as described.

```c
char *s = "a\xC3\xA9\xE2\x82\xAC";
printf("%d %d %d\n", uc_codes(s), uc_count(s, 2), uc_faults("ab\xFF"));
```

See also: [`u2_codes`](#u2_codes-u2_count-u2_scan), [`uc_ToU2`](#uc_tou2-uc_tou4-u2_touc-u2_tou4-u4_touc-u4_tou2), [`u2_ToUc`](#uc_tou2-uc_tou4-u2_touc-u2_tou4-u4_touc-u4_tou2)

### `u2_codes`, `u2_count`, `u2_scan`

Count the characters in UTF-16 text.

```c
int u2_codes(pointer u2str);
int u2_count(pointer u2str, int codes);
int u2_scan(pointer u2str, int countOrNeg1, int codes, int *counter, int *faults);
```

These work like the UTF-8 functions `uc_codes()`, `uc_count()` and `uc_scan()`, on text made of 16-bit units. A surrogate pair counts as one code, and a lone surrogate is a fault. `u2_count()` returns a number of units, not bytes.

**Returns.** The count of codes or units as described.

See also: [`uc_codes`](#uc_codes-uc_count-uc_faults-uc_scan), [`u2_ToUc`](#uc_tou2-uc_tou4-u2_touc-u2_tou4-u4_touc-u4_tou2), [`Short_Value`](REFERENCE.md#short_value)

### `uc_encode`, `u2_encode`, `u4_encode`

Write one code in UTF-8, UTF-16 or UTF-32.

```c
pointer uc_encode(pointer ptr, int4 value, pointer context);
pointer u2_encode(pointer ptr, int4 value, pointer context);
pointer u4_encode(pointer ptr, int4 value, pointer context);
```

An encoder writes the code point `value` (up to 0x1FFFFF) at `ptr` and returns the pointer just after what it wrote. `uc_encode()` writes 1 to 4 bytes of UTF-8, `u2_encode()` writes 1 or 2 16-bit units of UTF-16 and `u4_encode()` writes one 32-bit unit.

If `ptr` is `NULL` the encoder writes nothing. It returns the class of the text it makes ([Char], `Short` or `Int4`) when `value` is 0, and `context` otherwise. `uN_Convert()` uses this to allocate its result.

**Returns.** The pointer after the code, as described.

```c
char buf[8];
char *end = uc_encode(buf, 0x20AC, NULL);
printf("%d %02x %02x %02x\n", (int)(end - buf), (unsigned char)buf[0], (unsigned char)buf[1], (unsigned char)buf[2]);
```

See also: [`uN_Convert`](#un_convert), [`uc_ToU2`](#uc_tou2-uc_tou4-u2_touc-u2_tou4-u4_touc-u4_tou2)

### `uN_Convert`

Convert text between UTF-8, UTF-16 and UTF-32.

```c
Obj uN_Convert(int isizeN, UcEncoder encoder, pointer context, pointer uNstr, int countOrNeg1, int *faults);
```

The general converter behind `uc_ToU2()` and its relatives. `isizeN` is the size in bytes of the input unit: 1, 2 or 4. `uNstr` holds `countOrNeg1` units, or ends at a zero unit if that is -1. Each code is written with `encoder`, one of `uc_encode()`, `u2_encode()` or `u4_encode()`, to a new object that is zero-terminated.

A byte that is not valid UTF-8, or a lone surrogate, is a fault. It is converted as the code with the same number, for example the byte 0xFF becomes U+00FF, and counted. If `faults` is not `NULL` it is set to the number of faults.

**Returns.** A new `Char`, `Short` or `Int4` as the encoder says, that the caller must release with `freeO()`, or `NULL` on error.

See also: [`uc_ToU2`](#uc_tou2-uc_tou4-u2_touc-u2_tou4-u4_touc-u4_tou2), [`u2_ToUc`](#uc_tou2-uc_tou4-u2_touc-u2_tou4-u4_touc-u4_tou2), [`uc_encode`](#uc_encode-u2_encode-u4_encode)

### `uc_ToU2`, `uc_ToU4`, `u2_ToUc`, `u2_ToU4`, `u4_ToUc`, `u4_ToU2`

Convert text between UTF-8, UTF-16 and UTF-32.

```c
Short uc_ToU2(char *u1str, int countOrNeg1, int *faults);
Int4 uc_ToU4(char *u1str, int countOrNeg1, int *faults);
Char u2_ToUc(pointer u2str, int countOrNeg1, int *faults);
Int4 u2_ToU4(pointer u2fstr, int countOrNeg1, int *faults);
Char u4_ToUc(pointer u4str, int countOrNeg1, int *faults);
Short u4_ToU2(pointer u4str, int countOrNeg1, int *faults);
```

The name says the conversion: `uc` is UTF-8 in a `Char`, `u2` is UTF-16 in a `Short` and `u4` is UTF-32 in an `Int4`. So `uc_ToU2()` converts UTF-8 to UTF-16, and `u4_ToUc()` converts UTF-32 to UTF-8. The input has `countOrNeg1` units, or ends at a zero unit if that is -1. The result is zero-terminated.

Invalid input is converted as described for `uN_Convert()` and counted in `faults`, which can be `NULL`.

**Returns.** A new `Short`, `Int4` or `Char` that the caller must release with `freeO()`.

```c
int faults;
cleanO Short u = uc_ToU2("a\xF0\x9F\x98\x80", -1, &faults);
printf("%d units, %d faults, first %04x\n", Short_length(u), faults, u[0]);
```

See also: [`uN_Convert`](#un_convert), [`uc_codes`](#uc_codes-uc_count-uc_faults-uc_scan)
