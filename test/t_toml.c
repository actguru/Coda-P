/* TOML loader and writer.  Each row: input text, flags, expected compact JSON ("ERR" = must not load).
   Every row that loads is also written as TOML and loaded again, and must come back the same. */
#include "test.h"
#include <math.h>
#include <locale.h>

static Obj Y(const char *text, uhuge flags) { return Toml_FromBlock((int)strlen(text), (pointer)text, flags); }
static Data YW(Obj obj, uhuge flags) {
	cleanO FileMem fm = FileMem_Open(NULL);
	if (!Toml_toStream(fm, obj, PLIST_ObjectStream | flags)) return NULL;
	return FileMem_ToData(fm);
	}
/* the TOML text of obj */
static const char *YT(Obj obj, uhuge flags) {
	static char buf[4096];
	cleanO Data d = YW(obj, flags); if (!d) return "(fail)";
	int n = (int)sizeO(d); if (n >= (int)sizeof buf) n = (int)sizeof buf - 1;
	memcpy(buf, d, n); buf[n] = 0;
	return buf;
	}
static int refused(const char *text, uhuge flags, const char *why) {
	cleanO Obj o = Y(text, flags);
	return !o && OError() && strstr(OError(), why);
	}

typedef struct { const char *in; uhuge fl; const char *want; } Row;
static const Row rows[] = {
	{"", 0, "{}"}, {"# c\na = 1 # d\r\nb=\"x\"", 0, "{\"a\":1,\"b\":\"x\"}"}, {"\xEF\xBB\xBF" "a=1", 0, "{\"a\":1}"},
	/* tables */
	{"[a]\nx=1\n[a.b]\ny=2\n[c.d]\n[c]\nz=3", 0, "{\"a\":{\"x\":1,\"b\":{\"y\":2}},\"c\":{\"d\":{},\"z\":3}}"}, {"[[p]]\nn=1\n[[p.q]]\n[p.r]\n[[p]]\n", 0, "{\"p\":[{\"n\":1,\"q\":[{}],\"r\":{}},{}]}"},
	{"a.b.c = 1\na.b.d = 2\n[ x . \"y z\" . 'w' ]\n", 0, "{\"a\":{\"b\":{\"c\":1,\"d\":2}},\"x\":{\"y z\":{\"w\":{}}}}"}, {"[f]\na.c=1\n[f.a.t]\ns=1", 0, "{\"f\":{\"a\":{\"c\":1,\"t\":{\"s\":1}}}}"},
	{"a = {b.c = 1, d = [1, {e = 2}]}", 0, "{\"a\":{\"b\":{\"c\":1},\"d\":[1,{\"e\":2}]}}"}, {"a = [\n 1, # c\n 2,\n]", 0, "{\"a\":[1,2]}"}, {"\"\" = 1\n1.2 = 3", 0, "{\"\":1,\"1\":{\"2\":3}}"},
	/* defined twice */
	{"a=1\na=2", 0, "ERR"}, {"[a]\n[a]", 0, "ERR"}, {"a.b=1\n[a]", 0, "ERR"}, {"[a.b]\n[a]\nb.c=1", 0, "ERR"}, {"a={}\n[a.b]", 0, "ERR"}, {"a={}\na.b=1", 0, "ERR"}, {"a=[]\n[[a]]", 0, "ERR"},
	{"[a]\n[[a]]", 0, "ERR"}, {"[[a]]\n[a]", 0, "ERR"}, {"a=1\n[a.b]", 0, "ERR"}, {"a={b=1,b=2}", 0, "ERR"}, {"a=[{b=1}]\n[a.c]", 0, "ERR"},
	/* strings */
	{"a=\"q\\\"\\\\\\t\\u00e9\\U0001F600\"\nb='c:\\x'", 0, "{\"a\":\"q\\\"\\\\\\t\xC3\xA9\xF0\x9F\x98\x80\",\"b\":\"c:\\\\x\"}"}, {"a=\"\"\"\nx\\\n   y\n\"\"z\"\"\"\"\"", 0, "{\"a\":\"xy\\n\\\"\\\"z\\\"\\\"\"}"},
	{"a='''\n'x'\n'''", 0, "{\"a\":\"'x'\\n\"}"}, {"a=\"\\u0000\"", 0, "ERR"}, {"a=\"\\x00\"", 0, "ERR"}, {"a=\"\\U00000000\"", 0, "ERR"}, {"a=\"\\e\\x41\"", 0, "{\"a\":\"\\u001BA\"}"}, {"a=\"\\e\"", PLIST_Strict, "ERR"},
	/* numbers */
	{"a=[0,-0,+5,1_000,0xFF,0o17,0b101,9223372036854775807,-9223372036854775808]", PLIST_Strict, "{\"a\":[0,0,5,1000,255,15,5,9223372036854775807,-9223372036854775808]}"},
	{"a=[1.5,-0.5,5e2,1_0.2_5E+1]", 0, "{\"a\":[1.5,-0.5,500,102.5]}"}, {"a=18446744073709551615\nb=0xFFFFFFFFFFFFFFFF", 0, "{\"a\":18446744073709551615,\"b\":18446744073709551615}"},
	{"a=9223372036854775808", PLIST_Strict, "ERR"}, {"a=0xFFFFFFFFFFFFFFFF", PLIST_Strict, "ERR"}, {"a=01", 0, "ERR"}, {"a=1__0", 0, "ERR"}, {"a=_1", 0, "ERR"}, {"a=1_", 0, "ERR"}, {"a=.5", 0, "ERR"}, {"a=5.", 0, "ERR"},
	{"a=0x", 0, "ERR"}, {"a=+0x1", 0, "ERR"}, {"a=1e400", 0, "ERR"}, {"a=99999999999999999999", 0, "ERR"}, {"a=True", 0, "ERR"}, {"a=NaN", 0, "ERR"},
	/* dates: with a time zone they are stored in UTC, without one they are strings */
	{"a=1979-05-27T07:32:00Z\nb=1979-05-27 00:32:00.99-07:00", 0, "{\"a\":{\"CF$Date\":\"1979-05-27T07:32:00Z\"},\"b\":{\"CF$Date\":\"1979-05-27T07:32:00Z\"}}"},
	{"a=2000-03-01T00:30:00+01:00\nb=1999-12-31T23:30:00-01:00\nc=2001-01-01T00:00:00+00:01", 0, "{\"a\":{\"CF$Date\":\"2000-02-29T23:30:00Z\"},\"b\":{\"CF$Date\":\"2000-01-01T00:30:00Z\"},\"c\":{\"CF$Date\":\"2000-12-31T23:59:00Z\"}}"},
	{"a=[1979-05-27,07:32:00,1979-05-27T07:32:00.5]", 0, "{\"a\":[\"1979-05-27\",\"07:32:00\",\"1979-05-27T07:32:00.5\"]}"}, {"a=2001-02-29", 0, "ERR"}, {"a=2001-01-01x00:00:00Z", 0, "ERR"}, {"a=25:00:00", 0, "ERR"},
	{"a=0000-01-01T00:00:00+01:00", 0, "ERR"}, {"a=9999-12-31T23:59:00-01:00", 0, "ERR"},
	/* the CF$ tables of the other formats */
	{"a={'CF$UID'=5}\nb={'CF$Data'='AQID'}\nc={'CF$Null'=true}\nd=[{'CF$Null'=true}]", 0, "{\"a\":{\"CF$UID\":5},\"b\":{\"CF$Data\":\"AQID\"},\"c\":null,\"d\":[null]}"},
	/* TOML 1.1 */
	{"a={\n b=1, # c\n}", 0, "{\"a\":{\"b\":1}}"}, {"a={b=1,}", PLIST_Strict, "ERR"}, {"a={\nb=1}", PLIST_Strict, "ERR"},
	/* errors */
	{"a", 0, "ERR"}, {"a=", 0, "ERR"}, {"=1", 0, "ERR"}, {"a=1 b=2", 0, "ERR"}, {"a b=1", 0, "ERR"}, {"[a", 0, "ERR"}, {"[a] x=1", 0, "ERR"}, {"[]", 0, "ERR"}, {"[a.]", 0, "ERR"}, {"[[a]", 0, "ERR"}, {"[ [a]]", 0, "ERR"},
	{"a=[1 2]", 0, "ERR"}, {"a=[,]", 0, "ERR"}, {"a=[1", 0, "ERR"}, {"a={b=1", 0, "ERR"}, {"a=\"x", 0, "ERR"}, {"a=\"x\ny\"", 0, "ERR"}, {"a=\"\"\"x", 0, "ERR"}, {"\"\"\"a\"\"\"=1", 0, "ERR"}, {"a=\"\\q\"", 0, "ERR"}, {"a=\"\\ud800\"", 0, "ERR"},
	{"a=\"\\U00110000\"", 0, "ERR"}, {"a=1\rb=2", 0, "ERR"}, {"a=\"\xFF\"", 0, "ERR"}, 
	/* U+10FFFF is an ordinary character here; J() shows it as \u0000, because only JSON uses it for NUL */
	{"a=\"\\U0010FFFF\"", 0, "{\"a\":\"\\u0000\"}"}, {"a=\"\xF4\x8F\xBF\xBF\"", 0, "{\"a\":\"\\u0000\"}"}, {"a='\x01'", 0, "ERR"}, {"a=1", PLIST_Json, "ERR"},
	};

TEST(table) {
	for (unsigned i = 0; i < sizeof rows / sizeof *rows; ++i) {
		cleanO Obj o = Y(rows[i].in, rows[i].fl);
		const char *got = o ? J(o) : "ERR";
		++t_checks;
		if (strcmp(got, rows[i].want)) { ++t_failed; t_cur_failed = 1; printf("  FAIL row %u: in \"%s\": got \"%s\" want \"%s\"\n", i, rows[i].in, got, rows[i].want); }
		if (!o) continue;
		cleanO Data d = YW(o, 0);
		cleanO Obj back = d ? Toml_FromBlock((int)sizeO(d), d, PLIST_NoTrailing) : NULL;
		/* a table's plain values are written before the tables in it, so only the sorted text must be the same */
		char want[4096]; snprintf(want, sizeof want, "%s", JS(o));
		CHECK_STR(back ? JS(back) : "(does not load back)", want);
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
	cleanO Dictionary top = newO(Dictionary); Dict_set(top, "a", a);
	cleanO Data y = YW(top, 0); CHECK(y); if (!y) return;
	cleanO Obj t = Toml_FromBlock((int)sizeO(y), y, PLIST_Stricter); CHECK(t); if (!t) return;
	Obj b = Dict_sub(t, "a");
	Dictionary bd = Array_sub(b, Array_count((Array)b) - 1);
	for (unsigned i = 0; i < sizeof s / sizeof *s; ++i) {
		Obj c = Array_sub(b, (int)i), v = Dict_sub(bd, (char *)s[i]);
		CHECK(c && isa_(c, Char) && !isa_(c, DateString)); CHECK_STR(c, s[i]); CHECK(v); CHECK_STR(v, s[i]);
		}
	}

TEST(layout) {
	cleanO Obj o = L("{\"b\":[1,{\"x\":[]},[2,3]],\"a\":\"two\\nlines\",\"d\":{\"CF$Data\":\"AQID\"},\"t\":{\"u\":{\"v\":1}},\"w\":[{\"k k\":1},{}],\"z\":{},\"n\":null}", 0);
	CHECK_STR(YT(o, PLIST_SortKeys), "a = \"\"\"\ntwo\nlines\"\"\"\nb = [\n  1,\n  {x = []},\n  [2, 3]\n]\nd = {\"CF$Data\" = \"AQID\"}\nn = {\"CF$Null\" = true}\n\n[t.u]\nv = 1\n\n[[w]]\n\"k k\" = 1\n\n[[w]]\n\n[z]\n");
	}

static Dictionary one(Obj $CONSUMED obj) { Dictionary d = newO(Dictionary); Dict_take(d, "v", obj); return d; }

TEST(reals) {
	static const double v[] = {0.1, 1.0, -0.0, 1e20, 1e-320, 5e-324, 1.7976931348623157e308, 123456789012345.67, 1.0 / 3, INFINITY, -INFINITY};
	for (unsigned i = 0; i < sizeof v / sizeof *v; ++i) {
		cleanO Dictionary r = one(Real_Value(v[i])); cleanO Data d = YW(r, PLIST_Strict); cleanO Obj b = Toml_FromBlock((int)sizeO(d), d, PLIST_Strict);
		Obj x = b ? Dict_sub(b, "v") : NULL; CHECK(x && isa_(x, Real) && !memcmp(x, &v[i], sizeof(double)));
		}
	cleanO Dictionary n = one(Real_Value(NAN)); CHECK_STR(YT(n, 0), "v = nan\n"); cleanO Obj b = Y("v = -nan", 0); CHECK(b && isnan(*(Real)Dict_sub(b, "v")));
	cleanO Dictionary t = one(Real_Value(1e20)); CHECK_STR(YT(t, 0), "v = 1.0e+20\n");
	}

TEST(strict_writer_refuses) {
	static const char *no[] = {"{\"v\":null}", "{\"v\":[null]}", "{\"v\":{\"CF$UID\":5}}", "{\"v\":{\"CF$Data\":\"AQID\"}}", "{\"v\":18446744073709551615}", "{\"v\":-9223372036854775809}"};
	for (unsigned i = 0; i < sizeof no / sizeof *no; ++i) { cleanO Obj o = L(no[i], 0); CHECK(o && !YW(o, PLIST_Strict)); cleanO Data d = YW(o, 0); CHECK(d); }
	cleanO Obj ok = L("{\"v\":[9223372036854775807,-9223372036854775808]}", 0); cleanO Data d = YW(ok, PLIST_Strict); CHECK(d);
	Array s = newO(Array); Array_take(s, newO(Dictionary)); Array_toaSet(s); cleanO Dictionary sd = one(s); CHECK(!YW(sd, PLIST_Strict)); cleanO Data d2 = YW(sd, 0); CHECK(d2);
	cleanO Dictionary f = one(Float_Value(1)); CHECK(!YW(f, 0)); cleanO Dictionary bad = one(Char_Value("\xFF")); CHECK(!YW(bad, 0));
	cleanO Array top = newO(Array); CHECK(!YW(top, 0) && strstr(OError(), "Dictionary"));                    /* a TOML file is always a table */
	cleanO Obj j = Y("a=1", 0); CHECK(!YW(j, PLIST_Json));
	}

TEST(depth_limit) {                                                     /* the file is level 1, so "a" is level 2 and 99 more fit */
	char t[1024]; int p, k;
	for (int n = 99; n <= 100; ++n) {
		p = snprintf(t, sizeof t, "a="); for (k = 0; k < n; ++k) t[p++] = '['; for (k = 0; k < n; ++k) t[p++] = ']'; t[p] = 0;
		if (n == 99) { cleanO Obj o = Y(t, 0); CHECK(o); cleanO Data d = o ? YW(o, 0) : NULL; CHECK(d); } else CHECK(refused(t, 0, "levels"));
		p = snprintf(t, sizeof t, "[a"); for (k = 1; k < n; ++k) p += snprintf(t + p, sizeof t - p, ".a"); snprintf(t + p, sizeof t - p, "]\n");
		if (n == 99) { cleanO Obj o = Y(t, 0); CHECK(o); cleanO Data d = o ? YW(o, 0) : NULL; CHECK(d); } else CHECK(refused(t, 0, "levels"));
		}
	p = snprintf(t, sizeof t, "[a.a.a.a.a.a.a.a.a.a]\nb"); for (k = 0; k < 80; ++k) p += snprintf(t + p, sizeof t - p, ".b"); p += snprintf(t + p, sizeof t - p, " = "); for (k = 0; k < 20; ++k) t[p++] = '['; t[p] = 0;
	CHECK(refused(t, 0, "levels"));
	}

TEST(errors_are_reported) {
	CHECK(refused("a = 1\nb = '''\n\n'''\nc = x", 0, "line 5")); CHECK(refused("a = 1\nb = 99999999999999999999", 0, "line 2")); CHECK(refused("[a]\n[a]", 0, "already defined"));
	cleanO Obj o = Y("a=1", 0);
	FILE *full = fopen("/dev/full", "w"); if (full) { setvbuf(full, NULL, _IONBF, 0); CHECK(!Toml_toStream((Obj)full, o, 0)); fclose(full); }
	CHECK(!Toml_toStream(NULL, o, 0)); CHECK(!Toml_toStream((Obj)stdout, NULL, 0)); CHECK(!Toml_FromBlock(0, NULL, 0));
	}

TEST(files) {
	char path[300]; if (!t_temp(path, sizeof path)) return;
	cleanO Obj o = Y("a = [1, 2.5]\n", 0); CHECK(Toml_save(path, o, 0));
	cleanO Obj b = Toml_Load(path, 0); CHECK(b); CHECK_STR(b ? J(b) : "", "{\"a\":[1,2.5]}");
	unlink(path); CHECK(!Toml_Load(path, 0));
	}

TEST(numbers_do_not_follow_the_locale) {
	static const char *names[] = {"de_DE.UTF-8", "de_DE.utf8", "fr_FR.UTF-8", "de_DE"}; int used = 0;
	for (unsigned i = 0; i < 4 && !used; ++i) if (setlocale(LC_ALL, names[i])) {
		used = 1; cleanO Obj o = Y("v = 3.25", 0); Obj v = o ? Dict_sub(o, "v") : NULL; CHECK(v && isa_(v, Real) && *(Real)v == 3.25); CHECK_STR(o ? YT(o, 0) : "", "v = 3.25\n");
		CHECK(refused("v = 3,25", 0, "end of the line")); }
	setlocale(LC_ALL, "C"); if (!used) printf("  note: no comma-decimal locale is installed, so the locale test was skipped\n");
	}

/* damage valid text, load it, and write whatever loads: nothing may crash, leak, or fail to load back */
TEST(damaged_text) {
	static const char *seeds[] = {
		"# c\ntitle = \"q\\u00e9\\n\"\nn = [1, 2.5, 0xFF, 1_0,\n  true]\n[a.b]\nd = 1979-05-27T07:32:00-07:00\nl = 07:32:00\n[a]\nx = 'lit'\nm = \"\"\"\none\\\n  two\n\"\"\"\n",
		"[[p]]\nn = 1\n[[p.q]]\nr.s = 1\nr.t = {u = {'CF$UID' = 5}, v = [{}, {w = inf}]}\n[p.z]\n[[p]]\nk = {'CF$Data' = 'AQID'}\n",
		"a.b.c = 1\na.b.d = '''x\n''y'''\n\"q k\".'l' = [[1], [{a.b = 2}]]\n[t]\n[t.u.v]\n[t.u]\ne = {'CF$Null' = true}\n"};
	static const char pool[] = " \n\t.=[]{},\"'#\\_-+0ab:TZe";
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
		cleanO Obj o = Toml_FromBlock(n, exact, fl);
		if (o) { cleanO Data d = YW(o, 0); cleanO Obj b = d ? Toml_FromBlock((int)sizeO(d), d, fl | PLIST_NoTrailing) : NULL; cleanO Data d2 = b ? YW(b, 0) : NULL;
			if (!d2 || sizeO(d) != sizeO(d2) || memcmp(d, d2, sizeO(d))) { if (!bad++) printf("  not the same after a second load:\n%.*s\nwritten as:\n%.*s\nerror: %s\n", n, exact, d ? (int)sizeO(d) : 0, d ? (char *)d : "", OError() ? OError() : "none"); } }
		free(exact);
		}
	CHECK(!bad);
	}

/* the string holds the character itself, and saving writes it as it is */
TEST(the_last_character) {
	cleanO Obj o = Y("a = \"\\U0010FFFF\"", 0); CHECK(o); if (!o) return;
	CHECK_STR((char *)Dict_sub(o, "a"), "\xF4\x8F\xBF\xBF"); CHECK(strstr(YT(o, 0), "\xF4\x8F\xBF\xBF"));
	}

int main(void) {
	RUN(table); RUN(strings_come_back_as_strings); RUN(layout); RUN(reals); RUN(strict_writer_refuses); RUN(depth_limit);
	RUN(errors_are_reported); RUN(files); RUN(numbers_do_not_follow_the_locale); RUN(damaged_text);
	RUN(the_last_character);
	SUMMARY();
	}
