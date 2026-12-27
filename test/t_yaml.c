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
	{"*x", 0, "ERR"}, {"&x [*x]", 0, "ERR"}, {"!foo 1", 0, "ERR"}, {"!!int x", 0, "ERR"}, {"!!map [1]", 0, "ERR"}, {"? [1]\n: 2", 0, "ERR"}, {"[1]: 2", 0, "ERR"}, {": 1", 0, "ERR"},
	{"%TAG ! x\n---\n1", 0, "ERR"}, {"%YAML 2.0\n---\n1", 0, "ERR"}, {"@x", 0, "ERR"}, {"`x", 0, "ERR"}, {"a: |x\n  b", 0, "ERR"}, {"<<: 1\n", 0, "ERR"},
	{"18446744073709551616", 0, "ERR"}, {"1e400", 0, "ERR"}, {"\xFF", 0, "ERR"}, {"a\x01", 0, "ERR"}, {"\"a\\0\"", 0, "ERR"}, {"\"\\x00\"", 0, "ERR"}, {"\"\\u0000\"", 0, "ERR"}, {"\"\\U00000000\"", 0, "ERR"}, {"\"\\U00110000\"", 0, "ERR"},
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
	CHECK(refused("a: 1\nb: [1,\n2\nc: 3", 0, "line 4")); CHECK(refused("a: 1\nb: 99999999999999999999", 0, "line 2"));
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
		"%YAML 1.2\n---\n&a key: *a\n<<: [{x: 1}, {y: 0x1F}]\n? |\n  block key\n: - 1\n...\n"};
	static const char pool[] = " \n\t:-#[]{},&*!|>'\"%?~\\0a.<";
	unsigned long long s = 88172645463325252ULL;
	#define RND() (s ^= s << 13, s ^= s >> 7, s ^= s << 17, (unsigned)(s >> 11))
	int turns = getenv("FUZZ_TURNS") ? atoi(getenv("FUZZ_TURNS")) : 20000, bad = 0;
	if (getenv("FUZZ_SEED")) s ^= strtoull(getenv("FUZZ_SEED"), 0, 10) * 0x9E3779B97F4A7C15ULL;
	for (int t = 0; t < turns; ++t) {
		const char *seed = seeds[RND() % 3]; int n = (int)strlen(seed); char *m = malloc(n + 8); memcpy(m, seed, n);
		for (int k = 1 + RND() % 5; k--;) { int p = RND() % n;
			switch (RND() % 5) {
				case 0: m[p] = (char)RND(); break;
				case 1: m[p] = pool[RND() % (sizeof pool - 1)]; break;
				case 2: if (n > 1) memmove(m + p, m + p + 1, n - p - 1), --n; break;
				case 3: if (n < (int)strlen(seed) + 7) { memmove(m + p + 1, m + p, n - p); m[p] = pool[RND() % (sizeof pool - 1)]; ++n; } break;
				case 4: if (RND() % 8 == 0) n = 1 + RND() % n; break; } }
		char *exact = malloc(n); memcpy(exact, m, n); free(m);                 /* no spare byte, so that a read past the end is seen */
		uhuge fl = RND() & 1 ? 0 : PLIST_Strict;
		cleanO Obj o = Yaml_FromBlock(n, exact, fl);
		if (o) { cleanO Data d = YW(o, 0); cleanO Obj b = d ? Yaml_FromBlock((int)sizeO(d), d, fl | PLIST_NoTrailing) : NULL; cleanO Data d2 = b ? YW(b, 0) : NULL;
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

int main(void) {
	RUN(table); RUN(strings_come_back_as_strings); RUN(layout); RUN(reals); RUN(strict_writer_refuses); RUN(depth_limit);
	RUN(small_files_cannot_ask_for_much); RUN(errors_are_reported); RUN(files); RUN(numbers_do_not_follow_the_locale); RUN(damaged_text);
	RUN(the_last_character);
	SUMMARY();
	}
