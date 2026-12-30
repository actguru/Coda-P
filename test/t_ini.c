/* INI loader.  Each row: input text, flags, expected compact JSON ("ERR" = must not load).  There is no INI writer. */
#include "test.h"
#include <locale.h>

#define TY INI_Typed

static Obj Y(const char *text, uhuge flags) { return INI_FromBlock((int)strlen(text), (pointer)text, flags); }
static int refused(const char *text, uhuge flags, const char *why) {
	cleanO Obj o = Y(text, flags);
	return !o && OError() && strstr(OError(), why);
	}

typedef struct { const char *in; uhuge fl; const char *want; } Row;
static const Row rows[] = {
	{"", 0, "{}"}, {"\n \n; c\n# d\n\t; e = 1\n", 0, "{}"}, {"\xEF\xBB\xBF" "a=1", 0, "{\"a\":\"1\"}"}, {"a=1\r\nb=2\r\n", 0, "{\"a\":\"1\",\"b\":\"2\"}"},
	/* sections: one level, merged, also when empty; names keep their case, dots, blanks and backslashes */
	{"t = 0\n[server]\nport = 8080\n[b]\n[server]\nhost=h", 0, "{\"t\":\"0\",\"server\":{\"port\":\"8080\",\"host\":\"h\"},\"b\":{}}"},
	{"[a.b]\nx=1\n[ A.b ]\nx=2\n[remote \"o\"]\nu.v=3\n[a\\b]", 0, "{\"a.b\":{\"x\":\"1\"},\"A.b\":{\"x\":\"2\"},\"remote \\\"o\\\"\":{\"u.v\":\"3\"},\"a\\\\b\":{}}"},
	{"  [s]  ; note ]\n  k k = v v  \n[t]# x", 0, "{\"s\":{\"k k\":\"v v\"},\"t\":{}}"}, {"[a]\nb=1\n[b]\na=2", 0, "{\"a\":{\"b\":\"1\"},\"b\":{\"a\":\"2\"}}"},
	/* values: kept as they are, but for blanks and one pair of quotes around all of it */
	{"a=\nb = \nc=\"\"", 0, "{\"a\":\"\",\"b\":\"\",\"c\":\"\"}"}, {"a=C:\\dir\\new\\", 0, "{\"a\":\"C:\\\\dir\\\\new\\\\\"}"}, {"a=x=y==", 0, "{\"a\":\"x=y==\"}"},
	{"a=1 ; no comment\nb=#fff\nc=;", 0, "{\"a\":\"1 ; no comment\",\"b\":\"#fff\",\"c\":\";\"}"}, {"a = \" x \"\nb = ' y '", 0, "{\"a\":\" x \",\"b\":\" y \"}"},
	{"a=\"p\" \"q\"\nb=\"\nc='\"'\nd=\"x'\ne=\"x\" y\nf='it's'", 0, "{\"a\":\"\\\"p\\\" \\\"q\\\"\",\"b\":\"\\\"\",\"c\":\"\\\"\",\"d\":\"\\\"x'\",\"e\":\"\\\"x\\\" y\",\"f\":\"'it's'\"}"},
	{"a=\xC3\xA9\n\xC3\xA9=1", 0, "{\"a\":\"\xC3\xA9\",\"\xC3\xA9\":\"1\"}"}, {"a:b=1", 0, "{\"a:b\":\"1\"}"},
	/* values of several lines: indented more than the key.  The results are those of Python's configparser */
	{"[s]\na = 1\n  b=2\n\tc\nd=3", 0, "{\"s\":{\"a\":\"1\\nb=2\\nc\",\"d\":\"3\"}}"}, {"a =\r\n  x  \r\n\r\n  y\r\n\r\nb=1\r\n", 0, "{\"a\":\"\\nx\\n\\ny\",\"b\":\"1\"}"},
	{"a=1\n  ; c\n# d\n  b\n\n\n", 0, "{\"a\":\"1\\nb\"}"}, {"a=1\n  [b]\n  c=2\n[d]\ne=3", 0, "{\"a\":\"1\\n[b]\\nc=2\",\"d\":{\"e\":\"3\"}}"}, {"a=1\n   b\n c\n  d", 0, "{\"a\":\"1\\nb\\nc\\nd\"}"},
	{"[s]\n\ta=1\n\tb=2\n\t c\n d=3\n  e=4\nf=5", 0, "{\"s\":{\"a\":\"1\",\"b\":\"2\\nc\",\"d\":\"3\\ne=4\",\"f\":\"5\"}}"}, {"[s]\n  a=1\n b=2\nc=3", 0, "{\"s\":{\"a\":\"1\",\"b\":\"2\",\"c\":\"3\"}}"},
	{"a = \"x\n  y\"\nb='\n  z'", 0, "{\"a\":\"x\\ny\",\"b\":\"\\nz\"}"}, {"a=1\n 2\nb=\n 5\nc= 5\n\n; c\nd=true\n ", TY, "{\"a\":\"1\\n2\",\"b\":\"\\n5\",\"c\":5,\"d\":true}"},
	{"a=1\n b\na=2\n c", 0, "{\"a\":\"2\\nc\"}"}, {"a=1\n b\na=2", PLIST_Strict, "ERR"}, {"a=1\n a=2", PLIST_Strict, "{\"a\":\"1\\na=2\"}"}, {"[s]\n  x", 0, "ERR"}, {"a=1\nb", 0, "ERR"}, {"  a", 0, "ERR"}, {"a=1\n b\n[a]", 0, "ERR"}, {"a=1\n \xFF", 0, "ERR"},
	/* always strings, unless INI_Typed is set */
	{"a=1\nb=01234\nc=2.50\nd=true\ne=null", 0, "{\"a\":\"1\",\"b\":\"01234\",\"c\":\"2.50\",\"d\":\"true\",\"e\":\"null\"}"},
	{"a=1\nb=-5\nc=0\nd=2.5\ne=1e3\nf=-1.25E-1\ng=1.50", TY, "{\"a\":1,\"b\":-5,\"c\":0,\"d\":2.5,\"e\":1000,\"f\":-0.125,\"g\":1.5}"},
	{"a=true\nb=False\nc=TRUE\nd=yes\ne=off\nf=null\ng=", TY, "{\"a\":true,\"b\":false,\"c\":true,\"d\":\"yes\",\"e\":\"off\",\"f\":\"null\",\"g\":\"\"}"},
	{"a=01234\nb=+5\nc=0x1F\nd=1.2.3\ne=.5\nf=5.\ng=1,5\nh=1_0\ni=-\nj=00\nk=1e\nl=1e+\nm=1 2\nn=inf\no=nan\np=-01", TY,
		"{\"a\":\"01234\",\"b\":\"+5\",\"c\":\"0x1F\",\"d\":\"1.2.3\",\"e\":\".5\",\"f\":\"5.\",\"g\":\"1,5\",\"h\":\"1_0\",\"i\":\"-\",\"j\":\"00\",\"k\":\"1e\",\"l\":\"1e+\",\"m\":\"1 2\",\"n\":\"inf\",\"o\":\"nan\",\"p\":\"-01\"}"},
	{"a=\"1\"\nb='true'\nc=2001-01-01T00:00:00Z", TY, "{\"a\":\"1\",\"b\":\"true\",\"c\":\"2001-01-01T00:00:00Z\"}"},
	{"a=18446744073709551615\nb=-18446744073709551615\nc=18446744073709551616\nd=-99999999999999999999\ne=123456789012345678901234\nf=1e400\ng=-1e400\nh=1e-400", TY,
		"{\"a\":18446744073709551615,\"b\":-18446744073709551615,\"c\":\"18446744073709551616\",\"d\":\"-99999999999999999999\",\"e\":\"123456789012345678901234\",\"f\":\"1e400\",\"g\":\"-1e400\",\"h\":0}"},
	/* the same key twice */
	{"a=1\na=2", 0, "{\"a\":\"2\"}"}, {"a=1\na=2", PLIST_Strict, "ERR"}, {"[s]\na=1\n[s]\na=2", PLIST_Strict, "ERR"}, {"[s]\na=1\n[s]\nb=2\n[t]\na=1", PLIST_Strict, "{\"s\":{\"a\":\"1\",\"b\":\"2\"},\"t\":{\"a\":\"1\"}}"},
	/* errors */
	{"a", 0, "ERR"}, {"a: 1", 0, "ERR"}, {"=1", 0, "ERR"}, {"[a", 0, "ERR"}, {"[]", 0, "ERR"}, {"[ ]", 0, "ERR"}, {"[a] x", 0, "ERR"}, {"[a] x=1", 0, "ERR"}, {"[[a]]", 0, "ERR"}, {"a=1\n[a]", 0, "ERR"},
	{"a=\xFF", 0, "ERR"}, {"; caf\xE9", 0, "ERR"}, {"a=1\rb=2", 0, "ERR"}, {"a=\x01", 0, "ERR"}, {"a=\x7F", 0, "ERR"},
	{"a=1", PLIST_INI, "{\"a\":\"1\"}"}, {"a=1", PLIST_INI | PLIST_Json, "{\"a\":\"1\"}"}, {"a=1", PLIST_Toml, "ERR"}, {"a=1", 1ULL << 9, "ERR"},
	};

TEST(table) {
	for (unsigned i = 0; i < sizeof rows / sizeof *rows; ++i) {
		cleanO Obj o = Y(rows[i].in, rows[i].fl);
		const char *got = o ? J(o) : "ERR";
		++t_checks;
		if (strcmp(got, rows[i].want)) { ++t_failed; t_cur_failed = 1; printf("  FAIL row %u: in \"%s\": got \"%s\" want \"%s\"\n", i, rows[i].in, got, rows[i].want); }
		}
	}

/* JSON shows 5.0 as 5, so look at the classes themselves */
TEST(classes) {
	static const struct { const char *text, *typed; } v[] = { {"v=5", "Huge"}, {"v=5.0", "Real"}, {"v=5e0", "Real"}, {"v=true", "Bool"}, {"v=05", "Char"}, {"v='5'", "Char"} };
	for (unsigned i = 0; i < sizeof v / sizeof *v; ++i) {
		cleanO Obj s = Y(v[i].text, 0), t = Y(v[i].text, TY); CHECK(s && t); if (!s || !t) continue;
		CHECK_STR(kindO(Dict_sub(s, "v")), "Char"); CHECK_STR(kindO(Dict_sub(t, "v")), v[i].typed);
		}
	}

TEST(errors_are_reported) {
	CHECK(refused("a = 1\r\n\r\n; c\r\nport", 0, "INI line 4: no '=' after 'port'")); CHECK(refused("a=1\n[b", 0, "line 2")); CHECK(refused("a=1\n[a]", 0, "'a' is already a key"));
	CHECK(refused("a=1\nb=\xE9", 0, "line 2: Non-UTF8")); CHECK(refused("a=1\nb=\x02", 0, "line 2: control character 0x02")); CHECK(refused("a=1\na=1", PLIST_Strict, "line 2: Strict")); CHECK(refused("a=1\n b\n\nc", 0, "INI line 4: no '=' after 'c'"));
	cleanO Obj nul = INI_FromBlock(9, "a=1\nb=\0\0" "2", 0); CHECK(!nul && strstr(OError(), "line 2: control character 0x00"));
	cleanO Obj end = INI_FromBlock(5, "a=1\0\0", 0);         CHECK_STR(end ? J(end) : "ERR", "{\"a\":\"1\"}");
	cleanO Obj le = INI_FromBlock(8, "\xFF\xFE" "a\0=\0" "1\0", 0); CHECK(!le && strstr(OError(), "UTF-16"));
	cleanO Obj be = INI_FromBlock(8, "\xFE\xFF" "\0a\0=\0" "1", 0); CHECK(!be && strstr(OError(), "UTF-16"));
	CHECK(!INI_FromBlock(0, NULL, 0)); CHECK(!INI_FromBlock(-1, "a", 0)); CHECK(refused("a=1", PLIST_Json, "bad flags"));
	}

/* only when asked for: CodaAny_ never takes a text for INI by itself */
TEST(never_guessed) {
	#define ANY(text, flags) CodaAny_FromBlock((int)strlen(text), text, flags)
	CHECK(CodaAny_Detect(5, "a = 1") == PLIST_Toml);
	cleanO Obj a = ANY("p = 01", PLIST_INI);              CHECK_STR(a ? J(a) : "ERR", "{\"p\":\"01\"}"); CHECK(PList_lastLoadType() == PLIST_INI);
	cleanO Obj b = ANY("{\"p\"=1}", PLIST_INI | TY);      CHECK_STR(b ? J(b) : "ERR", "{\"{\\\"p\\\"\":\"1}\"}");       /* whatever it looks like */
	cleanO Obj c = ANY("p = 5", 0);                       CHECK_STR(c ? J(c) : "ERR", "{\"p\":5}"); CHECK(PList_lastLoadType() == PLIST_Toml);
	cleanO Obj d = ANY("p = x y", 0);                     CHECK(!d);
	cleanO Obj e = ANY("p = 5", PLIST_INI | PLIST_Toml);  CHECK_STR(e ? J(e) : "ERR", "{\"p\":5}");       /* one of several: INI does not count */
	cleanO Obj f = ANY("p = 5", PLIST_INI | PLIST_Json);  CHECK(!f && strstr(OError(), "TOML was not allowed"));
	cleanO Obj g = CodaP_FromBlock(5, "p = 5", PLIST_INI); CHECK(!g);
	}

TEST(never_saved) {
	cleanO Obj o = Y("a=1", 0); char path[300]; if (!t_temp(path, sizeof path)) return;
	FILE *os = fopen(path, "w"); CHECK(os); if (!os) return; fputs("[s]\na=1\n", os); fclose(os);
	CHECK(!CodaAny_save(path, o, PLIST_INI)); CHECK(OError() && strstr(OError(), "can only be loaded"));
	CHECK(!CodaAny_save(path, o, PLIST_INI | PLIST_Json)); CHECK(!CodaAny_save(path, o, PLIST_INI | PLIST_CSource)); CHECK(!CodaP_save(path, o, PLIST_INI));
	cleanO FileMem fm = FileMem_Open(NULL);
	CHECK(!CodaAny_toStream(fm, o, PLIST_INI | PLIST_ObjectStream)); CHECK(OError() && strstr(OError(), "can only be loaded"));
	CHECK(!Toml_toStream(fm, o, PLIST_INI | PLIST_ObjectStream)); CHECK(!Json_toStream(fm, o, PLIST_INI | PLIST_ObjectStream));
	cleanO Data none = FileMem_ToData(fm); CHECK(!none || sizeO(none) == 0);
	/* the file is as it was */
	cleanO Obj b = INI_Load(path, 0);                 CHECK_STR(b ? J(b) : "ERR", "{\"s\":{\"a\":\"1\"}}");
	cleanO Obj c = CodaAny_Load(path, PLIST_INI | TY); CHECK_STR(c ? J(c) : "ERR", "{\"s\":{\"a\":1}}");
	/* the other formats let INI_Typed pass, as they do with each other's options */
	CHECK(CodaAny_save(path, o, PLIST_Json | TY)); cleanO Obj j = CodaAny_Load(path, TY); CHECK_STR(j ? J(j) : "ERR", "{\"a\":\"1\"}");
	unlink(path); CHECK(!INI_Load(path, 0));
	}

TEST(limits) {
	enum { MAX = PLIST_MAX_NODES }; char *t = malloc(4 * MAX + 16); int p = 0;
	for (int k = 0; k < MAX; ++k) { memcpy(t + p, "a=1\n", 4); p += 4; }
	cleanO Obj o = INI_FromBlock(p, t, 0); CHECK(o);
	memcpy(t + p, "[b]", 3); cleanO Obj n = INI_FromBlock(p + 3, t, 0); CHECK(!n && strstr(OError(), "nodes"));
	free(t);
	int big = (int)Memory_alocO_max() + 100; t = malloc(big); memset(t, 'x', big); t[1] = '=';
	cleanO Obj v = INI_FromBlock(big, t, 0); CHECK(!v && strstr(OError(), "too large"));                  /* a value, */
	t[big / 2] = '\n'; t[big / 2 + 1] = ' '; cleanO Obj j = INI_FromBlock(big, t, 0); CHECK(!j && strstr(OError(), "too large"));   /* two lines, */
	t[big / 2] = t[big / 2 + 1] = 'x'; t[1] = 'x'; t[big - 1] = '='; cleanO Obj k = INI_FromBlock(big, t, 0); CHECK(!k && strstr(OError(), "too large"));   /* a key */
	t[1] = '='; t[big - 1] = 'x'; cleanO Obj f = INI_FromBlock(big - 200, t, 0); CHECK(f && cs_length((char *)Dict_sub(f, "x")) == big - 202);
	free(t);
	}

TEST(numbers_do_not_follow_the_locale) {
	static const char *names[] = {"de_DE.UTF-8", "de_DE.utf8", "fr_FR.UTF-8", "de_DE"}; int used = 0;
	for (unsigned i = 0; i < 4 && !used; ++i) if (setlocale(LC_ALL, names[i])) {
		used = 1; cleanO Obj o = Y("v = 3.25\nw = 3,25", TY); Obj v = o ? Dict_sub(o, "v") : NULL; CHECK(v && isa_(v, Real) && *(Real)v == 3.25);
		CHECK_STR(o ? (char *)Dict_sub(o, "w") : "", "3,25"); }
	setlocale(LC_ALL, "C"); if (!used) printf("  note: no comma-decimal locale is installed, so the locale test was skipped\n");
	}

/* damage valid text and load it: nothing may crash or leak, and what loads can be saved as JSON and loaded as the same */
TEST(damaged_text) {
	static const char *seeds[] = {
		"; c\nname = \"Jane Doe\"\nzip=01234\n[server]\nport = 8080\non = true\npath = C:\\dir\n[server]\nport = -1.5e3\n",
		"\xEF\xBB\xBF# x\r\n[a.b] ; y\r\nk = 'v'\r\ne =\r\n[ c ]\r\nn = 18446744073709551615\r\n\xC3\xA9 = \xC3\xA9\r\n",
		"a =\n  b=1\n\n  c\r\n\n ; x\n\t[d]\ne = 'f\n\n g'\n[h]\n\ti = 1\n\t\tj\n\tk = 2\n\n"};
	static const char pool[] = " \n\t\r=[];#\"'\\-+0.eE1:";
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
		uhuge fl = RND() & 1 ? TY : 0; if (RND() & 1) fl |= PLIST_Strict;
		cleanO Obj o = INI_FromBlock(n, exact, fl);
		if (o) { cleanO Data d = W(o, PLIST_Json); cleanO Obj b = d ? Json_FromBlock((int)sizeO(d), d, PLIST_Stricter) : NULL; cleanO Data d2 = b ? W(b, PLIST_Json) : NULL;
			if (!d2 || sizeO(d) != sizeO(d2) || memcmp(d, d2, sizeO(d))) { if (!bad++) printf("  not the same through JSON:\n%.*s\nerror: %s\n", n, exact, OError() ? OError() : "none"); } }
		free(exact);
		}
	CHECK(!bad);
	}

int main(void) {
	RUN(table); RUN(classes); RUN(errors_are_reported); RUN(never_guessed); RUN(never_saved); RUN(limits);
	RUN(numbers_do_not_follow_the_locale); RUN(damaged_text);
	SUMMARY();
	}
