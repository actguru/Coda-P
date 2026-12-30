/* NeXTSTEP / OpenStep plist loader and writer.  Each row: input text, flags, expected compact JSON ("ERR" = must not load).
   Every row that loads is also written as NeXTSTEP text and loaded again, and must give the same text. */
#define CODA_C_RAW 1
#include "test.h"
#include <math.h>
#include <locale.h>

static Obj Y(const char *text, uhuge flags) { return NextStep_FromBlock((int)strlen(text), (pointer)text, flags); }
static Data YW(Obj obj, uhuge flags) {
	cleanO FileMem fm = FileMem_Open(NULL);
	if (!NextStep_toStream(fm, obj, PLIST_ObjectStream | flags)) return NULL;
	return FileMem_ToData(fm);
	}
/* the NeXTSTEP text of obj */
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
	{"{ a = 1; b = two; }", 0, "{\"a\":\"1\",\"b\":\"two\"}"}, {"( a, \"b c\", 'd', )", 0, "[\"a\",\"b c\",\"d\"]"}, {"{}", 0, "{}"}, {"()", 0, "[]"}, {"{a={b=(x,{c=d;});};}", 0, "{\"a\":{\"b\":[\"x\",{\"c\":\"d\"}]}}"},
	{"// c\n/* d\n * e */ { /**/ a /*x*/ = // y\n 1 ; }", 0, "{\"a\":\"1\"}"}, {"\xEF\xBB\xBF" "abc", 0, "\"abc\""}, {"{a = 1}", 0, "{\"a\":\"1\"}"}, {"{a = 1; b}", 0, "ERR"}, {"{a = 1}", PLIST_Strict, "ERR"},
	{"{ path = /usr/lib; url = http://x.y/z; v = $(X; }", 0, "ERR"}, {"{ path = /usr/lib; url = http://x.y/z; k = $x_1.b-c; }", 0, "{\"path\":\"\\/usr\\/lib\",\"url\":\"http:\\/\\/x.y\\/z\",\"k\":\"$x_1.b-c\"}"},
	/* .strings files */
	{"/* title */\n\"T\" = \"Titre\";\nOK;\n", 0, "{\"T\":\"Titre\",\"OK\":\"OK\"}"}, {"a = b", 0, "{\"a\":\"b\"}"}, {"\"a\" = ", 0, "ERR"},
	/* data */
	{"<0fbd77 1C\n2735AE>", 0, "{\"CF$Data\":\"D713HCc1rg==\"}"}, {"<>", 0, "{\"CF$Data\":\"\"}"}, {"<0f0>", 0, "ERR"}, {"<0 f>", 0, "ERR"}, {"<0g>", 0, "ERR"}, {"<00", 0, "ERR"},
	/* the format has only strings, so nothing is taken for a number, a Bool or a date */
	{"(5, -5, 1.10, 0610, 1.0e5, 12E34, YES, NO, nan, 2001-01-01T00:00:00Z, 123456789012345678901234)", 0, "[\"5\",\"-5\",\"1.10\",\"0610\",\"1.0e5\",\"12E34\",\"YES\",\"NO\",\"nan\",\"2001-01-01T00:00:00Z\",\"123456789012345678901234\"]"},
	{"(5, 1.10, YES)", PLIST_Strict, "[\"5\",\"1.10\",\"YES\"]"}, {"{ 5 = a; YES = \"5\"; }", 0, "{\"5\":\"a\",\"YES\":\"5\"}"},
	/* escapes; \341 is AE in the NEXTSTEP character set */
	{"\"a\\n\\t\\\"\\\\\\101\\341\\U00e9\\Ud83d\\Ude00\\q\"", 0, "\"a\\n\\t\\\"\\\\A\xC3\x86\xC3\xA9\xF0\x9F\x98\x80q\""}, {"\"a\nb\\\nc\"", 0, "\"a\\nb\\nc\""}, {"\"\\0\"", 0, "ERR"}, {"\"\\000\"", 0, "ERR"}, {"\"\\U0000\"", 0, "ERR"}, {"\"\\Ud83d\"", 0, "\"\xEF\xBF\xBD\""},
	{"\"\\Ud83d\"", PLIST_Strict, "ERR"}, {"\"\\Ux\"", 0, "ERR"}, {"\"\xC3\xA9\"", 0, "\"\xC3\xA9\""}, {"'it\\'s \"'", 0, "\"it's \\\"\""},
	/* GNUstep's typed values */
	{"(<*I5>, <*R2.5>, <*BY>, <*BN>, <*D2002-03-22 11:30:00 +0100>, <*D2000-12-31 23:30:00 -0100>, <[AQID]>, <*I\"7\">)", 0,
		"[5,2.5,true,false,{\"CF$Date\":\"2002-03-22T10:30:00Z\"},{\"CF$Date\":\"2001-01-01T00:30:00Z\"},{\"CF$Data\":\"AQID\"},7]"},
	{"(<*I-0x10>, <*I0x10>)", 0, "[-16,16]"},
	{"<*I5>", PLIST_Strict, "ERR"}, {"<*Ix>", 0, "ERR"}, {"<*X5>", 0, "ERR"}, {"<*>", 0, "ERR"}, {"<*Rnan>", 0, "ERR"}, {"<*D2002-13-22 11:30:00 +0100>", 0, "ERR"}, {"<*D2002>", 0, "ERR"}, {"<[AQID>", 0, "ERR"}, {"<[>", 0, "ERR"},
	/* the CF$ dictionaries of the other formats */
	{"({ CF$UID = 5; }, { CF$Null = YES; }, { CF$Data = AQID; })", 0, "[{\"CF$UID\":5},null,{\"CF$Data\":\"AQID\"}]"}, {"({ CF$UID = 9223372036854775807; }, { CF$UID = 92233720368547758080; }, { CF$UID = x; }, { CF$Null = NO; })", 0, "[{\"CF$UID\":9223372036854775807},{\"CF$UID\":\"92233720368547758080\"},{\"CF$UID\":\"x\"},{\"CF$Null\":\"NO\"}]"}, {"{ CF$UID = 5; }", PLIST_Strict, "{\"CF$UID\":\"5\"}"},
	{"{a=1;a=2;}", 0, "{\"a\":\"2\"}"}, {"{a=1;a=2;}", PLIST_Strict, "ERR"}, {"(a) b", 0, "[\"a\"]"}, {"(a) b", PLIST_NoTrailing, "ERR"}, {"(a) // b", PLIST_NoTrailing, "[\"a\"]"},
	/* errors */
	{"", 0, "ERR"}, {" // c", 0, "ERR"}, {"/* c", 0, "ERR"}, {"(a", 0, "ERR"}, {"(a b)", 0, "ERR"}, {"(,)", 0, "ERR"}, {"{a = 1;", 0, "ERR"}, {"{= 1;}", 0, "ERR"}, {"{a = ;}", 0, "ERR"}, {"{a 1;}", 0, "ERR"}, {"{(a) = 1;}", 0, "ERR"},
	{"\"abc", 0, "ERR"}, {"\"abc\\", 0, "ERR"}, {"@x", 0, "ERR"}, {"\xC3\xA9", 0, "ERR"}, {"\"\xFF\"", 0, "ERR"}, {"a", PLIST_Json, "ERR"},
	/* U+10FFFF is an ordinary character here; J() shows it as \u0000, because only JSON uses it for NUL */
	{"\"\xF4\x8F\xBF\xBF\"", 0, "\"\\u0000\""}, {"\"\\Udbff\\Udfff\"", 0, "\"\\u0000\""},
	};

TEST(table) {
	for (unsigned i = 0; i < sizeof rows / sizeof *rows; ++i) {
		cleanO Obj o = Y(rows[i].in, rows[i].fl);
		const char *got = o ? J(o) : "ERR";
		++t_checks;
		if (strcmp(got, rows[i].want)) { ++t_failed; t_cur_failed = 1; printf("  FAIL row %u: in \"%s\": got \"%s\" want \"%s\"\n", i, rows[i].in, got, rows[i].want); }
		if (!o) continue;
		cleanO Data d = YW(o, 0);
		cleanO Obj back = d ? NextStep_FromBlock((int)sizeO(d), d, rows[i].fl | PLIST_NoTrailing) : NULL;
		cleanO Data again = back ? YW(back, 0) : NULL; CHECK(again && sizeO(again) == sizeO(d) && !memcmp(again, d, sizeO(d)));
		if (!strstr(rows[i].in, "<*")) CHECK_STR(back ? J(back) : "(does not load back)", rows[i].want);    /* numbers come back as strings */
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
	cleanO Obj b = NextStep_FromBlock((int)sizeO(y), y, PLIST_NoTrailing); CHECK(b); if (!b) return;
	Dictionary bd = Array_sub(b, Array_count((Array)b) - 1);
	for (unsigned i = 0; i < sizeof s / sizeof *s; ++i) {
		Obj c = Array_sub(b, (int)i), v = Dict_sub(bd, (char *)s[i]);
		CHECK(c && isa_(c, Char) && !isa_(c, DateString)); CHECK_STR(c, s[i]); CHECK(v); CHECK_STR(v, s[i]);
		}
	}

#define UTF "// !$*UTF8*$!\n"

/* text laid out as Xcode does, with quotes only where Xcode has them, does not change when it is loaded and saved */
TEST(text_is_kept) {
	static const char *t = UTF "{\n\tLastUpgradeCheck = 0610;\n\tVERSION = 1.10;\n\tarchiveVersion = 1;\n\tclasses = {\n\t};\n\tfiles = (\n\t);\n\tflags = \"-O\";\n\tlist = (\n\t\t0123456789ABCDEF01234567,\n\t\t\"a b\",\n\t\t\"\",\n\t\t\"<group>\",\n\t);\n"
		"\tname = \"Caf\xC3\xA9 \\\"x\\\"\\n\";\n\ton = YES;\n\tpath = /usr/lib;\n\ttemplate = \"___NAME___\";\n\turl = \"https://x.y/z\";\n}\n";
	cleanO Obj o = Y(t, 0); CHECK(o); CHECK_STR(o ? YT(o, 0) : "", t);
	cleanO Obj s = Y(t, PLIST_Strict); CHECK(s); CHECK_STR(s ? YT(s, PLIST_Strict) : "", t);
	Obj v = o ? Dict_sub(o, "VERSION") : NULL; CHECK(v && isa_(v, Char)); CHECK_STR(v ? (char *)v : "", "1.10");
	}

/* NextStep_Strings: a .strings file, which loads without the flag and as any format */
TEST(saves_strings_files) {
	cleanO Obj o = L("{\"OK\":\"OK\",\"b c\":\"x\\n\\\"y\\\"\\\\ \\u00e9\",\"\":\"\",\"n\":5,\"r\":2.5,\"t\":true,\"d\":{\"CF$Data\":\"AQIDBAU=\"},\"w\":{\"CF$Date\":\"2001-01-01T00:00:00Z\"}}", 0); CHECK(o); if (!o) return;
	static const char *want = "\"OK\" = \"OK\";\n\"b c\" = \"x\\n\\\"y\\\"\\\\ \xC3\xA9\";\n\"\" = \"\";\n\"n\" = \"5\";\n\"r\" = \"2.5\";\n\"t\" = \"YES\";\n\"d\" = <01020304 05>;\n\"w\" = \"2001-01-01T00:00:00Z\";\n";
	CHECK_STR(YT(o, NextStep_Strings), want); CHECK_STR(YT(o, NextStep_Strings | PLIST_NextStep | PLIST_Stricter), want);
	const char *json = "{\"OK\":\"OK\",\"b c\":\"x\\n\\\"y\\\"\\\\ \xC3\xA9\",\"\":\"\",\"n\":\"5\",\"r\":\"2.5\",\"t\":\"YES\",\"d\":{\"CF$Data\":\"AQIDBAU=\"},\"w\":\"2001-01-01T00:00:00Z\"}";
	cleanO Obj b = Y(want, PLIST_Stricter); CHECK_STR(b ? J(b) : "ERR", json); CHECK_STR(b ? YT(b, NextStep_Strings) : "", want);
	cleanO Obj any = CodaAny_FromBlock((int)strlen(want), (pointer)want, 0); CHECK_STR(any ? J(any) : "ERR", json); CHECK(PList_lastLoadType() == PLIST_NextStep);
	cleanO FileMem fm = FileMem_Open(NULL); CHECK(CodaAny_toStream(fm, o, PLIST_ObjectStream | PLIST_NextStep | NextStep_Strings));
	cleanO Data d = FileMem_ToData(fm); CHECK(d && sizeO(d) == (huge)strlen(want) && !memcmp(d, want, strlen(want)));
	cleanO Obj z = L("{\"b\":\"1\",\"a\":\"2\"}", 0); CHECK_STR(YT(z, NextStep_Strings | PLIST_SortKeys), "\"a\" = \"2\";\n\"b\" = \"1\";\n");
	CHECK(!strncmp(YT(z, 0), "// !$*UTF8*$!\n{", 15));
	static const char *bad[] = {"{\"ok\":\"1\",\"kk\":[]}", "{\"kk\":{}}", "{\"kk\":null}", "{\"kk\":{\"CF$UID\":5}}"};
	for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) { cleanO Obj x = L(bad[i], 0); CHECK(x && !YW(x, NextStep_Strings)); CHECK(OError() && strstr(OError(), "'kk'")); }
	static const char *top[] = {"[\"a\"]", "\"a\"", "5"};
	for (unsigned i = 0; i < sizeof top / sizeof *top; ++i) { cleanO Obj x = L(top[i], PLIST_Json); CHECK(x && !YW(x, NextStep_Strings)); CHECK(OError() && strstr(OError(), "saves a Dictionary")); }
	}

TEST(layout) {
	cleanO Obj o = L("{\"b\":[1,{\"x\":[],\"y\":{}},null,-5],\"c\":2.5,\"d\":{\"CF$Data\":\"AQIDBAU=\"},\"e\":{\"CF$UID\":7},\"f\":{\"CF$Date\":\"2001-01-01T00:00:00Z\"},\"g\":true}", 0);
	CHECK_STR(YT(o, 0), UTF "{\n\tb = (\n\t\t1,\n\t\t{\n\t\t\tx = (\n\t\t\t);\n\t\t\ty = {\n\t\t\t};\n\t\t},\n\t\t{ CF$Null = YES; },\n\t\t\"-5\",\n\t);\n\tc = 2.5;\n\td = <01020304 05>;\n\te = { CF$UID = 7; };\n\tf = \"2001-01-01T00:00:00Z\";\n\tg = YES;\n}\n");
	}

/* a number is saved as text that says exactly the same number, and loads as that text */
TEST(reals) {
	static const double v[] = {0.1, 1.0, -0.0, 1e20, 1e-320, 5e-324, 1.7976931348623157e308, 123456789012345.67, 1.0 / 3};
	for (unsigned i = 0; i < sizeof v / sizeof *v; ++i) {
		cleanO Real r = Real_Value(v[i]); cleanO Data d = YW(r, PLIST_Strict); cleanO Obj b = NextStep_FromBlock((int)sizeO(d), d, 0);
		double back = b && isa_(b, Char) ? coda_strtod((char *)b, 0) : 7; CHECK(!memcmp(&back, &v[i], sizeof(double)));
		}
	cleanO Real n = Real_Value(NAN); CHECK(!YW(n, 0));
	}

TEST(strict_writer_refuses) {
	cleanO Obj u = L("{\"CF$UID\":5}", 0); cleanO Obj n = L("[null]", 0); cleanO Array s = newO(Array); Array_toaSet(s); cleanO Float f = Float_Value(1);
	CHECK(!YW(u, PLIST_Strict)); CHECK(!YW(n, PLIST_Strict)); CHECK(!YW(s, PLIST_Strict)); CHECK(!YW(f, 0)); CHECK(!YW(n, PLIST_Json));
	cleanO Data d = YW(n, 0); CHECK(d); cleanO Data d2 = YW(s, 0); CHECK(d2);
	cleanO Char bad = Char_Value("\xFF"); CHECK(!YW(bad, 0));
	}

TEST(depth_limit) {
	char t[256]; int p, k;
	for (int n = 100; n <= 101; ++n) {
		p = 0; for (k = 0; k < n; ++k) t[p++] = '('; for (k = 0; k < n; ++k) t[p++] = ')'; t[p] = 0;
		if (n == 100) { cleanO Obj o = Y(t, 0); CHECK(o); cleanO Data d = o ? YW(o, 0) : NULL; CHECK(d); } else CHECK(refused(t, 0, "levels"));
		}
	}

/* Windows and old Mac line ends: kept inside quotes, white space elsewhere, one line each in messages */
TEST(line_ends) {
	static const struct { const char *in, *want; } v[] = {
		{"{\r\n\ta = \"x\r\ny\";\r\n}\r\n", "{\"a\":\"x\\r\\ny\"}"}, {"{\ra = 'x\ry';\r}", "{\"a\":\"x\\ry\"}"}, {"\"a\\\r\nb\"", "\"a\\r\\nb\""}, {"\"\r\"", "\"\\r\""},
		{"// c\r( a, // d\r\n b /* e\r\n */ )", "[\"a\",\"b\"]"}, {"/* c */\r\n\"k\" = \"1\r\n2\";\r\n// d\r\nj;\r\n", "{\"k\":\"1\\r\\n2\",\"j\":\"j\"}"},
		{"<0f\r\nbd\r77>", "{\"CF$Data\":\"D713\"}"}, {"<[AQ\r\nID]>", "{\"CF$Data\":\"AQID\"}"} };
	for (unsigned i = 0; i < sizeof v / sizeof *v; ++i) {
		cleanO Obj o = Y(v[i].in, 0); CHECK_STR(o ? J(o) : "ERR", v[i].want); if (!o) continue;
		cleanO Obj b = Y(YT(o, 0), PLIST_NoTrailing); CHECK_STR(b ? J(b) : "ERR", v[i].want);
		}
	static const char *bad[] = {"{%s a = \"x%sy\";%s b = ];%s}", "// c%s/* d%s */ (%s ])", "(%s <0f%s00>,%s ])", "(\"%s\", \"\\%s\",%s ])", "(<[AQ%sID]>,%s%s ])"}, *ends[] = {"\n", "\r\n", "\r"};
	for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) for (int k = 0; k < 3; ++k) {
		char t[200]; snprintf(t, sizeof t, bad[i], ends[k], ends[k], ends[k], ends[k]); CHECK(refused(t, 0, "line 4"));
		}
	}

TEST(errors_are_reported) {
	CHECK(refused("{\n a = \"x\ny\";\n b = ];\n}", 0, "line 4")); CHECK(refused("(\n<*Ix>\n)", 0, "line 2"));
	cleanO Obj o = Y("(1)", 0);
	FILE *full = fopen("/dev/full", "w"); if (full) { setvbuf(full, NULL, _IONBF, 0); CHECK(!NextStep_toStream((Obj)full, o, 0)); fclose(full); }
	CHECK(!NextStep_toStream(NULL, o, 0)); CHECK(!NextStep_toStream((Obj)stdout, NULL, 0)); CHECK(!NextStep_FromBlock(0, NULL, 0));
	}

TEST(files) {
	char path[300]; if (!t_temp(path, sizeof path)) return;
	cleanO Obj o = Y("{ a = (1, 2.5); }", 0); CHECK(NextStep_save(path, o, 0));
	cleanO Obj b = NextStep_Load(path, 0); CHECK(b); CHECK_STR(b ? J(b) : "", "{\"a\":[\"1\",\"2.5\"]}");
	unlink(path); CHECK(!NextStep_Load(path, 0));
	}

TEST(numbers_do_not_follow_the_locale) {
	static const char *names[] = {"de_DE.UTF-8", "de_DE.utf8", "fr_FR.UTF-8", "de_DE"}; int used = 0;
	for (unsigned i = 0; i < 4 && !used; ++i) if (setlocale(LC_ALL, names[i])) {
		used = 1; cleanO Real x = Real_Value(3.25); CHECK_STR(YT(x, 0), UTF "3.25\n"); cleanO Obj o = Y("<*R3.25>", 0); CHECK(o && isa_(o, Real) && *(Real)o == 3.25); }
	setlocale(LC_ALL, "C"); if (!used) printf("  note: no comma-decimal locale is installed, so the locale test was skipped\n");
	}

/* damage valid text, load it, and write whatever loads: nothing may crash, leak, or fail to load back */
TEST(damaged_text) {
	static const char *seeds[] = {
		"// !$*UTF8*$!\n{\n  a = 1; /* c */ b = (x, \"y\\n\\341\\U00e9\", 'z', 2.5, YES,);\n  \"k k\" = { d = <0fbd77 1c>; e = 2001-01-01T00:00:00Z; };\n  f = 007;\n}\n",
		"(<*I5>, <*R2.5>, <*BY>, <*D2002-03-22 11:30:00 +0100>, <[AQID]>, {CF$UID = 5;}, {CF$Null = YES;}, ((())), {})",
		"/* one */\n\"Key one\" = \"Value\\\"1\\\"\";\nplain;\n\"n\" = { a = -5; b = 1.0e20; };\n"};
	static const char pool[] = " \n\t;=(){},\"'<>\\/*-.0aUYN[]I";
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
		cleanO Obj o = NextStep_FromBlock(n, exact, fl);
		if (o) { cleanO Data d = YW(o, 0); cleanO Obj b = d ? NextStep_FromBlock((int)sizeO(d), d, fl | PLIST_NoTrailing) : NULL; cleanO Data d2 = b ? YW(b, 0) : NULL;
			if (!d2 || sizeO(d) != sizeO(d2) || memcmp(d, d2, sizeO(d))) { if (!bad++) printf("  not the same after a second load:\n%.*s\nwritten as:\n%.*s\nerror: %s\n", n, exact, d ? (int)sizeO(d) : 0, d ? (char *)d : "", OError() ? OError() : "none"); } }
		free(exact);
		}
	CHECK(!bad);
	}

/* the string holds the character itself, and saving writes it as it is */
TEST(the_last_character) {
	cleanO Obj o = Y("\"\\Udbff\\Udfff\"", 0); CHECK(o); if (!o) return;
	CHECK_STR((char *)o, "\xF4\x8F\xBF\xBF"); CHECK(strstr(YT(o, 0), "\xF4\x8F\xBF\xBF"));
	}

int main(void) {
	RUN(table); RUN(strings_come_back_as_strings); RUN(text_is_kept); RUN(saves_strings_files); RUN(layout); RUN(reals); RUN(strict_writer_refuses); RUN(depth_limit);
	RUN(line_ends); RUN(errors_are_reported); RUN(files); RUN(numbers_do_not_follow_the_locale); RUN(damaged_text);
	RUN(the_last_character);
	SUMMARY();
	}
