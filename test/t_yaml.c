/* YAML loader and writer.  Each row: input text, flags, expected compact JSON ("ERR" = must not load).
   Every row that loads is also written as YAML and loaded again, and must come back the same. */
#include "test.h"
#include <math.h>
#include <locale.h>

static Obj Y(const char *text, uhuge flags) { return Yaml_FromBlock((int)strlen(text), (pointer)text, flags); }
static Data YW(Obj obj, uhuge flags) {
	cleanO FileMem fm = FileMem_Open(NULL);
	if (!Yaml_toStream(fm, obj, PLIST_ObjectStream | flags)) return NULL;
	return FileMem_ToData(fm);
	}
/* the YAML text of obj, without its "---" line */
static const char *YT(Obj obj, uhuge flags) {
	static char buf[4096];
	cleanO Data d = YW(obj, flags); if (!d) return "(fail)";
	int n = (int)sizeO(d); if (n >= (int)sizeof buf) n = (int)sizeof buf - 1;
	memcpy(buf, d, n); buf[n] = 0;
	return strncmp(buf, "---\n", 4) ? "(no ---)" : buf + 4;
	}
static int refused(const char *text, uhuge flags, const char *why) {
	cleanO Obj o = Y(text, flags);
	return !o && OError() && strstr(OError(), why);
	}

typedef struct { const char *in; uhuge fl; const char *want; } Row;
static const Row rows[] = {
	/* block style */
	{"a: 1\nb: two\n", 0, "{\"a\":1,\"b\":\"two\"}"}, {"- 1\n- - 2\n  - 3\n- x: 1\n  y: 2\n", 0, "[1,[2,3],{\"x\":1,\"y\":2}]"},
	{"k:\n- 1\n- 2\nj: 3\n", 0, "{\"k\":[1,2],\"j\":3}"}, {"k:\n  - 1\nj:\n", 0, "{\"k\":[1],\"j\":null}"},
	{"# c\n---\na: b # c\n...\n", 0, "{\"a\":\"b\"}"}, {"%YAML 1.2\n---\nx\n", 0, "\"x\""}, {"a: 1\r\nb: 2\r\n", 0, "{\"a\":1,\"b\":2}"},
	{"\xEF\xBB\xBF- 1", 0, "[1]"}, {"? long key\n: value\n? b\n", 0, "{\"long key\":\"value\",\"b\":null}"}, {"---\n", 0, "null"},
	{"a: b c\n  d\n\n  e\n", 0, "{\"a\":\"b c d\\ne\"}"}, {"url: http://x.y/z#w\n", 0, "{\"url\":\"http:\\/\\/x.y\\/z#w\"}"},
	/* block scalars */
	{"a: |+\n   \n\nb: 1", 0, "{\"a\":\"\\n\\n\",\"b\":1}"}, {"--- |+\n  \n  \n...\n", 0, "\"\\n\\n\""}, {"- |+\n x\n ", 0, "[\"x\\n\"]"},
	{"a: |\n  x\n   y\n\n  z\n", 0, "{\"a\":\"x\\n y\\n\\nz\\n\"}"}, {"a: |-\n  x\nb: 1", 0, "{\"a\":\"x\",\"b\":1}"}, {"a: |+\n  x\n\nb: 1", 0, "{\"a\":\"x\\n\\n\",\"b\":1}"},
	{"a: >\n  x\n  y\n\n  z\n    w\n  v\n", 0, "{\"a\":\"x y\\nz\\n  w\\nv\\n\"}"}, {"a: |2\n   x\n", 0, "{\"a\":\" x\\n\"}"}, {"a: |\nb: 1\n", 0, "{\"a\":\"\",\"b\":1}"},
	/* flow style, and JSON */
	{"{a: 1, b: [x, 'y', \"z\"], c}", 0, "{\"a\":1,\"b\":[\"x\",\"y\",\"z\"],\"c\":null}"}, {"[a: 1, b]", 0, "[{\"a\":1},\"b\"]"}, {"[1,\n 2,\n]", 0, "[1,2]"},
	{"{\"a\":[1,2.5,null,true],\"b\":{\"c\":\"\\u00e9\\ud83d\\ude00\\/\"}}", 0, "{\"a\":[1,2.5,null,true],\"b\":{\"c\":\"\xC3\xA9\xF0\x9F\x98\x80\\/\"}}"},
	/* quotes */
	{"'it''s'", 0, "\"it's\""}, {"\"a\\x41\\n\"", 0, "\"aA\\n\""}, {"\"a\n  b\n\n  c\"", 0, "\"a b\\nc\""}, {"\"a\\\n   b\"", 0, "\"ab\""}, {"\"\\ud83d\"", 0, "\"\xEF\xBF\xBD\""},
	/* types */
	{"[~, null, Null, NULL, true, True, FALSE]", 0, "[null,null,null,null,true,true,false]"}, {"[yes, No, on, off, y, nULL, TRue]", 0, "[\"yes\",\"No\",\"on\",\"off\",\"y\",\"nULL\",\"TRue\"]"},
	{"[0, -5, +5, 010, 0x1F, 0o17, 18446744073709551615, -18446744073709551615]", 0, "[0,-5,5,10,31,15,18446744073709551615,-18446744073709551615]"},
	{"[0xFFFFFFFFFFFFFFFF, 0x10000000000000002]", 0, "[18446744073709551615,0x10000000000000002]"},
	{"[1.5, .5, 5.e2, -1e3]", 0, "[1.5,0.5,500,-1000]"}, {"[1_000, 0x, 1.2.3, 12:30, 1e, '1', 2001-01-01]", 0, "[\"1_000\",\"0x\",\"1.2.3\",\"12:30\",\"1e\",\"1\",\"2001-01-01\"]"},
	{"2001-01-01T00:00:00Z", 0, "{\"CF$Date\":\"2001-01-01T00:00:00Z\"}"}, {"2001-99-01T00:00:00Z", 0, "\"2001-99-01T00:00:00Z\""}, {"'2001-01-01T00:00:00Z'", 0, "\"2001-01-01T00:00:00Z\""},
	/* tags */
	{"[!!str 1, !!int '1', !!float 2, !!null '', ! 3, !!bool 'true', !!str ]", 0, "[\"1\",1,2,null,\"3\",true,\"\"]"}, {"!!binary |\n  AQ\n  ID\n", 0, "{\"CF$Data\":\"AQID\"}"},
	{"!!map {a: !!seq [1]}", 0, "{\"a\":[1]}"}, {"!!timestamp 2001-01-01T00:00:00Z", 0, "{\"CF$Date\":\"2001-01-01T00:00:00Z\"}"}, {"!<tag:yaml.org,2002:str> 1", 0, "\"1\""},
	/* anchors, aliases, merges */
	{"a: &x [1]\nb: *x\n", 0, "{\"a\":[1],\"b\":[1]}"}, {"a: &x\n  k: 1\nb:\n  <<: *x\n  j: 2\n", 0, "{\"a\":{\"k\":1},\"b\":{\"j\":2,\"k\":1}}"},
	{"- &x {k: 1, m: 1}\n- &y {k: 2, n: 2}\n- {<<: [*x, *y], m: 3}\n", 0, "[{\"k\":1,\"m\":1},{\"k\":2,\"n\":2},{\"m\":3,\"k\":1,\"n\":2}]"},
	{"&k key: *k\n", 0, "{\"key\":\"key\"}"}, {"{\"<<\": 1}", 0, "{\"<<\":1}"}, {"<<: 1\n", PLIST_Strict, "{\"<<\":1}"},
	{"{CF$UID: 5}", 0, "{\"CF$UID\":5}"}, {"{CF$Data: AQID}", 0, "{\"CF$Data\":\"AQID\"}"},
	/* only the first document is loaded */
	{"a: 1\n---\nb: 2\n", 0, "{\"a\":1}"}, {"a: 1\n...\n", PLIST_NoTrailing, "{\"a\":1}"}, {"a: 1\n---\nb: 2\n", PLIST_NoTrailing, "ERR"},
	{"a: 1\na: 2\n", 0, "{\"a\":2}"}, {"a: 1\na: 2\n", PLIST_Strict, "ERR"},
	/* errors */
	{"", 0, "ERR"}, {"# only a comment\n", 0, "ERR"}, {"a: b: c", 0, "ERR"}, {"a: 1\n  b: 2", 0, "ERR"}, {"a:\n\tb: 1", 0, "ERR"}, {"- 1\nb: 2", 0, "ERR"}, {"a: - 1", 0, "ERR"},
	{"[1, 2", 0, "ERR"}, {"{a: 1", 0, "ERR"}, {"[1]]", 0, "ERR"}, {"[,]", 0, "ERR"}, {"[1 2] 3", 0, "ERR"}, {"\"abc", 0, "ERR"}, {"'abc", 0, "ERR"}, {"\"\\q\"", 0, "ERR"},
	{"*x", 0, "ERR"}, {"&x [*x]", 0, "ERR"}, {"!e!foo 1", 0, "ERR"}, {"!a !b 1", 0, "ERR"}, {"!a !!int 1", 0, "ERR"}, {"!!int !a 1", 0, "ERR"}, {"!a k: 1", 0, "ERR"}, {"{!a k: 1}", 0, "ERR"}, {"? !a k\n: 1", 0, "ERR"}, {"- &x 1\n- !a *x", 0, "ERR"}, {"- &x !a k\n- *x : 1", 0, "ERR"},
	{"!%zz 1", 0, "ERR"}, {"!!int! 1", 0, "ERR"}, {"!<foo 1", 0, "ERR"}, {"!<> 1", 0, "ERR"}, {"!\xC3\xA9 1", 0, "ERR"}, {"<<: !a {k: 1}", 0, "ERR"}, {"!!int x", 0, "ERR"}, {"!!map [1]", 0, "ERR"}, {"? [1]\n: 2", 0, "ERR"}, {"[1]: 2", 0, "ERR"}, {": 1", 0, "ERR"},
	{"%TAG\n---\n1", 0, "ERR"}, {"%YAML 2.0\n---\n1", 0, "ERR"}, {"@x", 0, "ERR"}, {"`x", 0, "ERR"}, {"a: |x\n  b", 0, "ERR"}, {"<<: 1\n", 0, "ERR"},
	{"18446744073709551616", 0, "ERR"}, {"1e400", 0, "ERR"}, {"\xFF", 0, "ERR"}, {"a\x01", 0, "ERR"}, {"\"a\\0\"", 0, "ERR"}, {"\"\\x00\"", 0, "ERR"}, {"\"\\u0000\"", 0, "ERR"}, {"\"\\U00000000\"", 0, "ERR"}, {"\"\\U00110000\"", 0, "ERR"},
	/* not valid YAML, although the meaning may look clear: lines that are not indented inside [ ], { } and quotes ... */
	{"a: [b,\nc]", 0, "ERR"}, {"a: {b: 1,\nc: 2}", 0, "ERR"}, {"- [\na]", 0, "ERR"}, {"a:\n  b: [c,\n  d]", 0, "ERR"}, {"a: [b\nc]", 0, "ERR"}, {"a: [\n\tb]", 0, "ERR"},
	{"a: \"b\nc: d\"", 0, "ERR"}, {"a: 'b\nc'", 0, "ERR"}, {"a: 'b\n''c'", 0, "ERR"}, {"a: \"b\\\nc\"", 0, "ERR"}, {"a: \"b\n\tc\"", 0, "ERR"}, {"[a,\nb,\n\tc]", 0, "[\"a\",\"b\",\"c\"]"}, {"\"a\nb\"", 0, "\"a b\""},
	{"a: [b,\n\n# c\n c]", 0, "{\"a\":[\"b\",\"c\"]}"}, {"a: \"b\n\n c\"", 0, "{\"a\":\"b\\nc\"}"},
	/* ... except the closing sign, which many files have there */
	{"a: [\n  b\n]\nc: {\n  d: 1\n}\n", 0, "{\"a\":[\"b\"],\"c\":{\"d\":1}}"}, {"a: \"b\n\"\nc: 'd\n'\n", 0, "{\"a\":\"b \",\"c\":\"d \"}"},
	{"a: [\n  b\n]\n", PLIST_Strict, "ERR"}, {"a: {\n  b: 1\n}\n", PLIST_Strict, "ERR"}, {"a: \"b\n\"", PLIST_Strict, "ERR"}, {"[\n  b\n]\n", PLIST_Strict, "[\"b\"]"},
	/* a key and its colon on two lines, tabs, text after ..., and bad % lines */
	{"[a\n : b]", 0, "ERR"}, {"[\"a\"\n :b]", 0, "ERR"}, {"{a\n : b}", 0, "{\"a\":\"b\"}"}, {"-\t- a", 0, "ERR"}, {"- \t- a", 0, "ERR"}, {"-\ta: 1", 0, "ERR"}, {"?\ta: 1", 0, "ERR"}, {"-\ta", 0, "[\"a\"]"}, {"-\t[a]", 0, "[[\"a\"]]"}, {"a:\t1", 0, "{\"a\":1}"},
	{"a: |\n\t\nb: 1", 0, "ERR"}, {"a: |\n  x\n\ty", 0, "ERR"}, {"a: |\n \t\nb: 1", 0, "{\"a\":\"\\t\\n\",\"b\":1}"}, {"!!str\"a\": 1", 0, "ERR"},
	{"a: 1\n... b", 0, "ERR"}, {"a: 1\n... # b", 0, "{\"a\":1}"}, {"a: 1\n...\n... b", PLIST_NoTrailing, "ERR"}, {"%YAML 1.2 # c\n---\na", 0, "\"a\""}, {"%YAML 1.2 a\n---\na", 0, "ERR"}, {"%YAML 1.2#a\n---\na", 0, "ERR"}, {"%YAML 1.\n---\na", 0, "ERR"}, {"%YAML\n---\na", 0, "ERR"}, {"%YAML 1.2\n%YAML 1.2\n---\na", 0, "ERR"},
	/* U+10FFFF is an ordinary character here; J() shows it as \u0000, because only JSON uses it for NUL */
	{"\xF4\x8F\xBF\xBF", 0, "\"\\u0000\""}, {"\"\\U0010FFFF\"", 0, "\"\\u0000\""}, {"\"\\udbff\\udfff\"", 0, "\"\\u0000\""},
	{"\"\\ud83d\"", PLIST_Strict, "ERR"}, {"1", PLIST_Json, "ERR"}, {"1", 1ULL << 15, "ERR"},
	};

TEST(table) {
	for (unsigned i = 0; i < sizeof rows / sizeof *rows; ++i) {
		cleanO Obj o = Y(rows[i].in, rows[i].fl);
		const char *got = o ? J(o) : "ERR";
		++t_checks;
		if (strcmp(got, rows[i].want)) { ++t_failed; t_cur_failed = 1; printf("  FAIL row %u: in \"%s\": got \"%s\" want \"%s\"\n", i, rows[i].in, got, rows[i].want); }
		if (!o) continue;
		cleanO Data d = YW(o, 0);
		cleanO Obj back = d ? Yaml_FromBlock((int)sizeO(d), d, PLIST_NoTrailing) : NULL;
		CHECK_STR(back ? J(back) : "(does not load back)", rows[i].want);
		}
	}

/* strings that a careless writer would let through as something else */
TEST(strings_come_back_as_strings) {
	static const char *s[] = {"", "y", "NO", "true", "Null", "~", ".nan", "-.inf", "0", "-1", "1.5", "0x1F", "010", "1_0", "12:30:45", "2001-01-01T00:00:00Z", "a: b", "a #b", "a:", ":a", "# c", "- x", "-",
		"---", "...", "? x", "!x", "&a", "*a", "|", ">", "%x", "@x", "[a", "{a", "'q'", "\"q\"", "\\n", " lead", "trail ", "\ttab", "a\nb", "a\nb\n", "a\n\n\n", "\n", "\n\na", " a\nb", "a\n b\n", "a\nb ", "a\n#b", "a\n---\nb",
		"a\r\nb", "\x01\x1f\x7f", "\xC2\x85\xE2\x80\xA8", "\xEF\xBB\xBFx", "\xEF\xBF\xBE", "\xF4\x8F\xBF\xBF", "a\xF4\x8F\xBF\xBF" "b", "\xC3\xA9", "<<", "=", "key:\n  - x"};
	cleanO Array a = newO(Array); cleanO Dictionary d = newO(Dictionary);
	for (unsigned i = 0; i < sizeof s / sizeof *s; ++i) { cleanO Char c = Char_Value(s[i]); Array_add(a, c); Dict_set(d, c, c); }
	Array_add(a, d);
	cleanO Data y = YW(a, 0); CHECK(y); if (!y) return;
	cleanO Obj b = Yaml_FromBlock((int)sizeO(y), y, PLIST_Stricter); CHECK(b); if (!b) return;
	Dictionary bd = Array_sub(b, Array_count((Array)b) - 1);
	for (unsigned i = 0; i < sizeof s / sizeof *s; ++i) {
		Obj c = Array_sub(b, (int)i), v = Dict_sub(bd, (char *)s[i]);
		CHECK(c && isa_(c, Char) && !isa_(c, DateString)); CHECK_STR(c, s[i]); CHECK(v); CHECK_STR(v, s[i]);
		}
	}

TEST(layout) {
	cleanO Obj o = L("{\"b\":[1,{\"x\":[],\"y\":{}},[2,3]],\"a\":\"two\\nlines\",\"c\":5.0,\"d\":{\"CF$Data\":\"AQID\"},\"e\":{\"CF$UID\":7}}", 0);
	cleanO Real r = Real_Value(5.0); Dict_set((Dictionary)o, "c", r);
	CHECK_STR(YT(o, PLIST_SortKeys), "a: |-\n  two\n  lines\nb:\n  - 1\n  - x: []\n    \"y\": {}\n  - - 2\n    - 3\nc: 5.0\nd: !!binary \"AQID\"\ne: {CF$UID: 7}\n");
	cleanO Data ch = YW(o, PList_chunk_set(4)); CHECK(has(ch, "d: !!binary |\n  AQID\n"));
	}

TEST(reals) {
	static const double v[] = {0.1, 1.0, -0.0, 1e20, 1e-320, 5e-324, 1.7976931348623157e308, 123456789012345.67, 1.0 / 3, INFINITY, -INFINITY};
	for (unsigned i = 0; i < sizeof v / sizeof *v; ++i) {
		cleanO Real r = Real_Value(v[i]); cleanO Data d = YW(r, 0); cleanO Obj b = Yaml_FromBlock((int)sizeO(d), d, 0);
		CHECK(b && isa_(b, Real) && !memcmp(b, &v[i], sizeof(double)));
		}
	cleanO Real n = Real_Value(NAN); CHECK_STR(YT(n, 0), ".nan\n"); cleanO Obj b = Y(".nan", 0); CHECK(b && isa_(b, Real) && isnan(*(Real)b));
	cleanO Real t = Real_Value(0.1); CHECK_STR(YT(t, 0), "0.1\n");
	}

TEST(strict_writer_refuses) {
	cleanO Obj u = Y("{CF$UID: 5}", 0); cleanO Array s = newO(Array); Array_add(s, u); Array_toaSet(s); cleanO Float f = Float_Value(1);
	CHECK(!YW(u, PLIST_Strict)); CHECK(!YW(s, PLIST_Strict)); CHECK(!YW(f, 0)); CHECK(!YW(u, PLIST_Json));
	cleanO Data d = YW(s, 0); CHECK(d);
	cleanO Char bad = Char_Value("\xFF"); CHECK(!YW(bad, 0));
	}

TEST(depth_limit) {
	char ok[256], y[20100]; int p = 0;
	for (int i = 0; i < 100; ++i) ok[p++] = '[';
	for (int i = 0; i < 100; ++i) ok[p++] = ']';
	ok[p] = 0; { cleanO Obj o = Y(ok, 0); CHECK(o); cleanO Data d = o ? YW(o, 0) : NULL; CHECK(d); }
	char deep[260]; snprintf(deep, sizeof deep, "[%s]", ok); CHECK(refused(deep, 0, "levels"));
	for (p = 0; p < 20000; p += 2) memcpy(y + p, "- ", 2);
	y[p] = 0; CHECK(refused(y, 0, "levels"));
	for (p = 0; p < 20000; p += 2) memcpy(y + p, "? ", 2);
	y[p] = 0; CHECK(refused(y, 0, "levels"));
	}

TEST(small_files_cannot_ask_for_much) {
	/* aliases share one object, so loading is cheap; writing it out in full stops at the node limit */
	char b[1024]; int p = snprintf(b, sizeof b, "- &a0 [x,x,x,x,x,x,x,x,x,x]\n");
	for (int i = 1; i < 9; ++i) { p += snprintf(b + p, sizeof b - p, "- &a%d [", i); for (int j = 0; j < 10; ++j) p += snprintf(b + p, sizeof b - p, "*a%d,", i - 1); p += snprintf(b + p, sizeof b - p, "]\n"); }
	cleanO Obj o = Y(b, 0); CHECK(o); CHECK(o && !YW(o, 0) && strstr(OError(), "nodes"));
	/* a long key used again and again through an alias, and merges that copy a mapping again and again */
	int klen = 1 << 20, n = 400, size = klen + n * 40 + 100; char *k = malloc(size); p = snprintf(k, size, "- &k "); memset(k + p, 'k', klen); p += klen; k[p++] = '\n';
	for (int i = 0; i < n; ++i) p += snprintf(k + p, size - p, "- {*k : 1}\n");
	CHECK(refused(k, 0, "bytes of keys")); p = snprintf(k, size, "- &m {");
	for (int i = 0; i < 20000; ++i) p += snprintf(k + p, size - p, "k%d: 1,", i);
	p += snprintf(k + p, size - p, "}\n"); for (int i = 0; i < 100; ++i) p += snprintf(k + p, size - p, "- {<<: *m}\n");
	CHECK(refused(k, 0, "nodes")); free(k);
	}

TEST(errors_are_reported) {
	CHECK(refused("a: 1\nb: [1,\n 2\nc: 3", 0, "line 4")); CHECK(refused("a: 1\nb: [1,\n2\nc: 3", 0, "line 3")); CHECK(refused("a: 1\nb: 99999999999999999999", 0, "line 2")); CHECK(refused("a: 1\nb: [c,\nd]", 0, "line 3: a line inside"));
	cleanO Obj o = Y("[1]", 0);
	FILE *full = fopen("/dev/full", "w"); if (full) { setvbuf(full, NULL, _IONBF, 0); CHECK(!Yaml_toStream((Obj)full, o, 0)); fclose(full); }
	CHECK(!Yaml_toStream(NULL, o, 0)); CHECK(!Yaml_toStream((Obj)stdout, NULL, 0)); CHECK(!Yaml_FromBlock(0, NULL, 0));
	}

TEST(files) {
	char path[300]; if (!t_temp(path, sizeof path)) return;
	cleanO Obj o = Y("a: [1, 2.5]\n", 0); CHECK(Yaml_save(path, o, 0));
	cleanO Obj b = Yaml_Load(path, 0); CHECK(b); CHECK_STR(b ? J(b) : "", "{\"a\":[1,2.5]}");
	unlink(path); CHECK(!Yaml_Load(path, 0));
	}

TEST(numbers_do_not_follow_the_locale) {
	static const char *names[] = {"de_DE.UTF-8", "de_DE.utf8", "fr_FR.UTF-8", "de_DE"}; int used = 0;
	for (unsigned i = 0; i < 4 && !used; ++i) if (setlocale(LC_ALL, names[i])) {
		used = 1; cleanO Obj o = Y("3.25", 0); CHECK(o && isa_(o, Real) && *(Real)o == 3.25); CHECK_STR(o ? YT(o, 0) : "", "3.25\n");
		cleanO Obj c = Y("3,25", 0); CHECK(c && isa_(c, Char)); }
	setlocale(LC_ALL, "C"); if (!used) printf("  note: no comma-decimal locale is installed, so the locale test was skipped\n");
	}

/* damage valid text, load it, and write whatever loads: nothing may crash, leak, or fail to load back */
TEST(damaged_text) {
	static const char *seeds[] = {
		"# c\na: &x [1, 2.5, \"q\\u00e9\\n\", 'it''s', ~]\nb:\n  - *x\n  - k: |\n      one\n       two\n\n    m: >-\n      f\n      g\n  - ? key\n    : v\nc: {<<: {a: 1}, b: !!binary AQID, c}\nd: 2001-01-01T00:00:00Z\n",
		"- - - 1\n    - 2\n  - x: 1\n    y:\n    - z\n- !!str 5\n- plain text\n  more\n\n  text # c\n- {CF$UID: 5}\n- \"a\\\n  b\n\n  c\"\n",
		"%YAML 1.2\n---\n&a key: *a\n<<: [{x: 1}, {y: 0x1F}]\n? |\n  block key\n: - 1\n...\n# c\n--- [&a b, *a]\n--- |+\n  c\n\n---\n",
		"%TAG !e! tag:x.org:\n%TAG !y! tag:yaml.org,2002:\n%TAG ! !my-\n--- # c\n- !e!a b\n- !y!int 5\n- !c {k: !!str 1}\n- !e!%41 |\n  t\n",
		"- !Ref B\n- &a !If\n  - !<tag:x.org:y> z\n  - !!set {k, j: !T}\n- !M\n  k: !S |\n    x\n  l: [!A 1, !B [2], *a]\n- !D {CF$Data: AQID}\n- !<!L> 1.10\n"};
	static const char pool[] = " \n\t:-#[]{},&*!|>'\"%?~\\0a.<";
	unsigned long long s = 88172645463325252ULL;
	#define RND() (s ^= s << 13, s ^= s >> 7, s ^= s << 17, (unsigned)(s >> 11))
	int turns = getenv("FUZZ_TURNS") ? atoi(getenv("FUZZ_TURNS")) : 20000, bad = 0;
	if (getenv("FUZZ_SEED")) s ^= strtoull(getenv("FUZZ_SEED"), 0, 10) * 0x9E3779B97F4A7C15ULL;
	for (int t = 0; t < turns; ++t) {
		const char *seed = seeds[RND() % 5]; int n = (int)strlen(seed); char *m = malloc(n + 8); memcpy(m, seed, n);
		for (int k = 1 + RND() % 5; k--;) { int p = RND() % n;
			switch (RND() % 5) {
				case 0: m[p] = (char)RND(); break;
				case 1: m[p] = pool[RND() % (sizeof pool - 1)]; break;
				case 2: if (n > 1) memmove(m + p, m + p + 1, n - p - 1), --n; break;
				case 3: if (n < (int)strlen(seed) + 7) { memmove(m + p + 1, m + p, n - p); m[p] = pool[RND() % (sizeof pool - 1)]; ++n; } break;
				case 4: if (RND() % 8 == 0) n = 1 + RND() % n; break; } }
		char *exact = malloc(n); memcpy(exact, m, n); free(m);                 /* no spare byte, so that a read past the end is seen */
		uhuge fl = RND() & 1 ? 0 : PLIST_Strict, all = RND() & 1 ? 0 : YAML_AllDocs; fl |= all;
		cleanO Obj o = Yaml_FromBlock(n, exact, fl);
		if (o) { cleanO Data d = YW(o, all); cleanO Obj b = d ? Yaml_FromBlock((int)sizeO(d), d, fl | PLIST_NoTrailing) : NULL; cleanO Data d2 = b ? YW(b, all) : NULL;
			if (!d2 || sizeO(d) != sizeO(d2) || memcmp(d, d2, sizeO(d))) { if (!bad++) printf("  not the same after a second load:\n%.*s\nwritten as:\n%.*s\nerror: %s\n", n, exact, d ? (int)sizeO(d) : 0, d ? (char *)d : "", OError() ? OError() : "none"); } }
		free(exact);
		}
	CHECK(!bad);
	}

/* the string holds the character itself, and saving writes it as it is */
TEST(the_last_character) {
	cleanO Obj o = Y("\"\\U0010FFFF\"", 0); CHECK(o); if (!o) return;
	CHECK_STR((char *)o, "\xF4\x8F\xBF\xBF"); CHECK(strstr(YT(o, 0), "\xF4\x8F\xBF\xBF"));
	}

/* a value with a tag that is not a standard one is a Keyword: the word is the tag, the item is the value without it */
TEST(custom_tags) {
	static const struct { const char *in, *word, *json; } one[] = {
		{"!Ref B", "!Ref", "\"B\""}, {"!Ref 'a: b'", "!Ref", "\"a: b\""}, {"!GetAtt [A, B]", "!GetAtt", "[\"A\",\"B\"]"}, {"!M {a: 1}", "!M", "{\"a\":1}"},
		{"--- !M\na: 1\nb: 2\n", "!M", "{\"a\":1,\"b\":2}"}, {"!L\n- 1\n- 2\n", "!L", "[1,2]"}, {"!T |\n  x\n  y\n", "!T", "\"x\\ny\\n\""}, {"!E", "!E", "null"}, {"!E ''", "!E", "\"\""},
		{"!N 80", "!N", "80"}, {"!N '80'", "!N", "\"80\""}, {"!N 1.5", "!N", "1.5"}, {"!B true", "!B", "true"}, {"!D 2001-01-01T00:00:00Z", "!D", "{\"CF$Date\":\"2001-01-01T00:00:00Z\"}"},
		{"!U {CF$UID: 5}", "!U", "{\"CF$UID\":5}"}, {"!X {CF$Data: AQID}", "!X", "{\"CF$Data\":\"AQID\"}"}, {"!!set {a, b}", "!!set", "{\"a\":null,\"b\":null}"},
		{"!<tag:x.org,2026:y> 1", "!<tag:x.org,2026:y>", "1"}, {"!<!Ref> 1", "!Ref", "1"}, {"!<tag:yaml.org,2002:omap> []", "!!omap", "[]"}, {"!py/obj:a.B%20c {}", "!py/obj:a.B%20c", "{}"}, {"&a !Ref B", "!Ref", "\"B\""}};
	for (unsigned i = 0; i < sizeof one / sizeof *one; ++i) {
		cleanO Obj o = Y(one[i].in, 0); CHECK(o && isa_(o, Keyword)); if (!o || !isa_(o, Keyword)) { printf("  in \"%s\": %s\n", one[i].in, OError() ? OError() : kindO(o)); continue; }
		CHECK_STR(((Keyword)o)->word, one[i].word); CHECK_STR(J(((Keyword)o)->item), one[i].json);
		cleanO Data d = YW(o, 0); cleanO Obj b = d ? Yaml_FromBlock((int)sizeO(d), d, PLIST_NoTrailing) : NULL; CHECK(b && isa_(b, Keyword)); if (!b || !isa_(b, Keyword)) continue;
		CHECK_STR(((Keyword)b)->word, one[i].word); CHECK_STR(J(((Keyword)b)->item), one[i].json); CHECK(classO(((Keyword)b)->item) == classO(((Keyword)o)->item));
		}
	/* inside lists and maps, and through an alias */
	cleanO Obj o = Y("a: !If\n  - !Ref c\n  - !Sub 'x: y'\n  -\n   !M\n   k: |\n     t\n     u\nb: &x !L []\nc: [!E, *x, !S s]\n", 0); CHECK(o);
	CHECK_STR(o ? YT(o, 0) : "", "a: !If\n  - !Ref c\n  - !Sub \"x: y\"\n  - !M\n    k: |\n      t\n      u\nb: !L []\nc:\n  - !E null\n  - !L []\n  - !S s\n");
	/* the longest tag */
	char t[300]; memset(t, 'x', sizeof t); t[0] = '!'; strcpy(t + 255, " 1"); { cleanO Obj l = Y(t, 0); CHECK(l); cleanO Data d = l ? YW(l, 0) : NULL; CHECK(d); }
	OErrorSet(NULL); strcpy(t + 256, " 1"); t[255] = 'x'; CHECK(refused(t, 0, "tag is longer"));
	}

TEST(keywords_that_are_not_tags) {
	static const char *bad[] = {"", "name", "!", "!!", "!!int", "!!str", "!a b", "!a\n", "!a,b", "![", "!a!b", "!<x", "!<>", "!<!a>", "!<tag:yaml.org,2002:int>", "!%", "!%4", "!\"", "!\xC3\xA9", "!\xFF"};
	cleanO Char v = Char_Value("v");
	for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) { cleanO Keyword k = Keyword_Value((char *)bad[i], v); cleanO Data d = YW(k, 0); CHECK(!d); if (d) printf("  word \"%s\"\n", bad[i]); }
	cleanO Keyword in = Keyword_Value("!a", v); cleanO Keyword out = Keyword_Value("!b", in); CHECK(!YW(out, 0));
	cleanO Keyword none = Keyword_Value("!a", NULL); CHECK_STR(YT(none, 0), "!a null\n");
	cleanO Data data = Data_NewBlock(0, 3, "\1\2\3"); cleanO Keyword k = Keyword_Value("!a", data);
	CHECK_STR(YT(k, 0), "!a {CF$Data: \"AQID\"}\n"); CHECK(!YW(k, PLIST_Strict));
	cleanO Array loop = newO(Array); cleanO Keyword lk = Keyword_Value("!a", loop); Array_add(loop, lk); CHECK(!YW(loop, 0)); Keyword_set_item(lk, NULL);
	}

/* YAML_AllDocs: an Array with one item per document, and back */
TEST(all_documents) {
	static const Row docs[] = {
		{"a: 1\n---\nb: 2\n", 0, "[{\"a\":1},{\"b\":2}]"}, {"a: 1\n", 0, "[{\"a\":1}]"}, {"[1, 2]", 0, "[[1,2]]"}, {"", 0, "[]"}, {"# c\n", 0, "[]"}, {"...\n", 0, "[]"},
		{"---\n", 0, "[null]"}, {"---\n---\n", 0, "[null,null]"}, {"a\n---\n", 0, "[\"a\",null]"}, {"a\n---\n# c\n---\nb\n", 0, "[\"a\",null,\"b\"]"}, {"# c\n---\na\n", 0, "[\"a\"]"},
		{"a\n...\nb\n...\n...\n# c\nd: 1", 0, "[\"a\",\"b\",{\"d\":1}]"}, {"--- a\n--- 'b'\n--- |\n  c\n--- [d]\n--- !!str 1", 0, "[\"a\",\"b\",\"c\\n\",[\"d\"],\"1\"]"}, {"--- |+\n  a\n\n---\nb", 0, "[\"a\\n\\n\",\"b\"]"},
		{"%YAML 1.2\n---\na\n...\n%YAML 1.2\n---\nb\n", 0, "[\"a\",\"b\"]"}, {"a: 1\r\n---\r\nb: 2\r\n", 0, "[{\"a\":1},{\"b\":2}]"}, {"&x a\n---\n&x b\n", 0, "[\"a\",\"b\"]"}, {"a: 1\n---\nb: 2\n", PLIST_Stricter, "[{\"a\":1},{\"b\":2}]"},
		/* an anchor is for its own document; an error anywhere fails the load */
		{"a: &x 1\n---\nb: *x\n", 0, "ERR"}, {"a: 1\n---\nb: [\n", 0, "ERR"}, {"a: 1\n---\nb: 1\nb: 2\n", PLIST_Strict, "ERR"}, {"'a'\n%YAML 1.2\n---\nb", 0, "ERR"}, {"a\n... b", 0, "ERR"}, {"a\n...\n%YAML 1.2\nb", 0, "ERR"}};
	for (unsigned i = 0; i < sizeof docs / sizeof *docs; ++i) {
		cleanO Obj o = Y(docs[i].in, docs[i].fl | YAML_AllDocs); CHECK_STR(o ? J(o) : "ERR", docs[i].want); if (!o) continue;
		CHECK(isa_(o, Array)); cleanO Data d = YW(o, YAML_AllDocs); CHECK(d); if (!d) continue;
		cleanO Obj b = Yaml_FromBlock((int)sizeO(d), d, YAML_AllDocs); CHECK_STR(b ? J(b) : "(does not load back)", docs[i].want);
		}
	CHECK(refused("a: 1\n---\nb: 2\nc", YAML_AllDocs, "line 4"));
	cleanO Obj o = Y("a: 1\n---\n- 2\n---\n", YAML_AllDocs); cleanO Data d = YW(o, YAML_AllDocs);
	CHECK(d && sizeO(d) == 26 && !memcmp(d, "---\na: 1\n---\n- 2\n---\nnull\n", 26));
	cleanO Obj one = Y("a: 1", 0); CHECK(!YW(one, YAML_AllDocs) && strstr(OError(), "Array")); cleanO Array s = newO(Array); Array_add(s, one); Array_toaSet(s); CHECK(!YW(s, YAML_AllDocs | PLIST_Strict));
	/* through the functions for any format; the first document shares nothing with the next */
	const char *t = "a: 1\n---\nb: 2\n"; cleanO Obj any = CodaAny_FromBlock((int)strlen(t), (pointer)t, YAML_AllDocs); CHECK_STR(any ? J(any) : "ERR", "[{\"a\":1},{\"b\":2}]");
	t = "{a: 1}\n--- {b: 2}\n"; cleanO Obj flow = CodaAny_FromBlock((int)strlen(t), (pointer)t, PLIST_Yaml | YAML_AllDocs); CHECK_STR(flow ? J(flow) : "ERR", "[{\"a\":1},{\"b\":2}]");
	char path[300]; if (!t_temp(path, sizeof path)) return;
	CHECK(CodaAny_save(path, any, PLIST_Yaml | YAML_AllDocs)); cleanO Obj b = Yaml_Load(path, YAML_AllDocs); CHECK_STR(b ? J(b) : "ERR", "[{\"a\":1},{\"b\":2}]"); unlink(path);
	/* the limits are for the whole file */
	int n = 1 << 20, p = 0; char *many = malloc(4 * n + 8); for (int i = 0; i <= n; ++i) { memcpy(many + p, "---\n", 4); p += 4; }
	cleanO Obj big = Yaml_FromBlock(p, many, YAML_AllDocs); CHECK(!big && strstr(OError(), "nodes")); free(many);
	}

/* %TAG: a short name for the start of a tag; the Keyword has the whole tag */
TEST(tag_lines) {
	#define E "%TAG !e! tag:x.org,2026:\n--- "
	static const struct { const char *in, *word, *json; } one[] = {
		{E "!e!y 1", "!<tag:x.org,2026:y>", "1"}, {E "!e!y [a, !<tag:yaml.org,2002:str> 1]", "!<tag:x.org,2026:y>", "[\"a\",\"1\"]"}, {E "!e!a%20b {k: v}", "!<tag:x.org,2026:a%20b>", "{\"k\":\"v\"}"}, {E "!Ref B", "!Ref", "\"B\""}, {E "!!set {}", "!!set", "{}"},
		{"%TAG !e! tag:x.org:a/ # c\n%YAML 1.2\n---\n!e!y\na: 1\n", "!<tag:x.org:a/y>", "{\"a\":1}"}, {"%TAG\t!e-1!\tx:\n--- !e-1!y 1", "!<x:y>", "1"},
		{"%TAG ! tag:x.org:\n--- !y 1", "!<tag:x.org:y>", "1"}, {"%TAG !! tag:x.org:\n--- !!int 1", "!<tag:x.org:int>", "1"}, {"%TAG !e! !my-\n--- !e!y 1", "!my-y", "1"}, {"%TAG ! !my-\n--- !y 1", "!my-y", "1"},
		{"%TAG !y! tag:yaml.org,2002:\n--- !y!omap []", "!!omap", "[]"}, {"%TAG !! tag:x.org:\n--- !<tag:x.org:z> !!int", "", ""}, {"%TAG ! x\n%TAG !e! tag:x.org:\n--- !<!y> 1", "!y", "1"}};
	for (unsigned i = 0; i < sizeof one / sizeof *one; ++i) {
		cleanO Obj o = Y(one[i].in, 0); if (!*one[i].word) { CHECK(!o); continue; }
		CHECK(o && isa_(o, Keyword)); if (!o || !isa_(o, Keyword)) { printf("  in \"%s\": %s\n", one[i].in, OError() ? OError() : kindO(o)); continue; }
		CHECK_STR(((Keyword)o)->word, one[i].word); CHECK_STR(J(((Keyword)o)->item), one[i].json);
		cleanO Data d = YW(o, 0); cleanO Obj b = d ? Yaml_FromBlock((int)sizeO(d), d, PLIST_NoTrailing) : NULL; CHECK(b && isa_(b, Keyword)); if (b && isa_(b, Keyword)) CHECK_STR(((Keyword)b)->word, one[i].word);
		}
	/* a short name for the standard tags, also in part, and as the tag of a key */
	{ cleanO Obj o = Y("%TAG !y! tag:yaml.org,2002:\n%TAG !s! tag:yaml.org,2002:st\n---\n[!y!str 1, !s!r 2, !y!int '3', !y!binary AQID]", 0); CHECK_STR(o ? J(o) : "ERR", "[\"1\",\"2\",3,{\"CF$Data\":\"AQID\"}]"); }
	{ cleanO Obj o = Y("%TAG !y! tag:yaml.org,2002:\n---\n!y!str k: 1\n", 0); CHECK_STR(o ? J(o) : "ERR", "{\"k\":1}"); }
	/* other % lines are ignored, and ! alone is no short name */
	{ cleanO Obj o = Y("%TAGS a b\n%FOO\n%TAG ! x\n--- ! 1", 0); CHECK_STR(o ? J(o) : "ERR", "\"1\""); }
	CHECK(refused("!e!y 1", 0, "%TAG line for !e!")); CHECK(refused(E "!f!y 1", 0, "!f!")); CHECK(refused(E "!E!y 1", 0, "!E!")); CHECK(refused(E "!e! 1", 0, "nothing after")); CHECK(refused(E "\n!e!y k: 1", 0, "a key cannot"));
	CHECK(refused("%TAG !e! !a!\n--- !e!b 1", 0, "not supported")); CHECK(refused("%TAG !e! !\n--- !e!!int 1", 0, "not supported")); CHECK(refused("%TAG !y! tag:yaml.org,2002:\n--- !y!int x", 0, "not a !!int"));
	CHECK(refused("%TAG !e! a:\n%TAG !e! a:\n--- 1", 0, "two %TAG lines")); CHECK(refused(E "1\n--- !e!y 1", YAML_AllDocs, "line 3: tag !e!y needs"));
	static const char *bad[] = {"", " !e!", " e! x:", " !e x:", " !e_f! x:", " !!e! x:", " ! ,x", " ! [x", " !e! x<", " !e! \xC3\xA9", " !e! x: y"};
	for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) { char t[80]; snprintf(t, sizeof t, "%%TAG%s\n--- 1", bad[i]); CHECK(refused(t, 0, "line 1: bad %TAG line")); }
	/* the whole tag has at most 255 bytes */
	char p[300], t[700]; memset(p, 'x', sizeof p); p[240] = 0; snprintf(t, sizeof t, "%%TAG !e! %s\n--- !e!yyyyyyyyyyyy 1", p); { cleanO Obj o = Y(t, 0); CHECK(o); cleanO Data d = o ? YW(o, 0) : NULL; CHECK(d); }
	snprintf(t, sizeof t, "%%TAG !e! %s\n--- !e!yyyyyyyyyyyyy 1", p); CHECK(refused(t, 0, "tag is longer")); p[240] = 'x'; p[256] = 0; snprintf(t, sizeof t, "%%TAG !e! %s\n--- 1", p); CHECK(refused(t, 0, "too long"));
	#undef E
	}

int main(void) {
	RUN(table); RUN(strings_come_back_as_strings); RUN(layout); RUN(reals); RUN(strict_writer_refuses); RUN(depth_limit);
	RUN(small_files_cannot_ask_for_much); RUN(errors_are_reported); RUN(files); RUN(numbers_do_not_follow_the_locale); RUN(damaged_text);
	RUN(the_last_character); RUN(custom_tags); RUN(keywords_that_are_not_tags); RUN(all_documents); RUN(tag_lines);
	SUMMARY();
	}
