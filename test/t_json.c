/* JSON / JSON5 loader and writer.  Each row: input text, flags, expected compact JSON written back ("ERR" = must not load). */
#include "test.h"
#include <math.h>

typedef struct { const char *in; huge fl; const char *want; } Row;

static const Row rows[] = {
	/* plain JSON */
	{"{\"a\":1}", 0, "{\"a\":1}"}, {"[1,2,3]", 0, "[1,2,3]"}, {"[]", 0, "[]"}, {"{}", 0, "{}"},
	{"  [ 1 , 2 ]  ", 0, "[1,2]"},
	{"[0,-0,5,-5,9223372036854775807,-9223372036854775808]", 0, "[0,0,5,-5,9223372036854775807,-9223372036854775808]"},
	{"[18446744073709551615]", 0, "[18446744073709551615]"},
	{"[1.5,2.5e3,0.1,100.0,1E5]", 0, "[1.5,2500,0.10000000000000001,100,100000]"},
	{"\"hi\"", 0, "\"hi\""}, {"42", 0, "42"}, {"true", 0, "true"}, {"null", 0, "null"},
	{"[null,true,false]", 0, "[null,true,false]"}, {"{\"n\":null}", 0, "{\"n\":null}"},
	{"{\"k\":{\"k\":{\"k\":1}}}", 0, "{\"k\":{\"k\":{\"k\":1}}}"},
	{"{\"a\":1,\"a\":2}", 0, "{\"a\":2}"},                                  /* the last duplicate key wins */
	/* strings */
	{"[\"\\u00e9\\ud83d\\ude00\\n\\t\\\\\\/\"]", 0, "[\"\xC3\xA9\xF0\x9F\x98\x80\\n\\t\\\\\\/\"]"},
	{"[\"\\ud83d\"]", 0, "[\"\xEF\xBF\xBD\"]"},                           /* lone surrogates become U+FFFD */
	{"[\"\\ude00\"]", 0, "[\"\xEF\xBF\xBD\"]"},
	{"[\"\\u0041\"]", 0, "[\"A\"]"}, {"[\"\\u0000\"]", 0, "[\"\\u0000\"]"},
	{"[\"\xC3\xA9\"]", 0, "[\"\xC3\xA9\"]"},
	{"[\"\xFF\"]", 0, "ERR"},                                                /* invalid UTF-8 */
	{"\xEF\xBB\xBF[1]", 0, "[1]"},                                           /* a BOM is skipped */
	/* JSON5 leniency, allowed when PLIST_Strict is not set */
	{"{a:1,'b':2,\"c\":3}", 0, "{\"a\":1,\"b\":2,\"c\":3}"}, {"['x',\"y\"]", 0, "[\"x\",\"y\"]"},
	{"[1,2,]", 0, "[1,2]"}, {"{\"a\":1,}", 0, "{\"a\":1}"},
	{"// c\n[1]", 0, "[1]"}, {"/* c */[1]", 0, "[1]"}, {"[1]//end", 0, "[1]"},
	/* a CR alone ends a comment too: the text up to the next line feed used to be lost */
	{"[1, // x\r 2, // y\n 3]", 0, "[1,2,3]"}, {"{a:1, // x\rb:2 // y\r}", 0, "{\"a\":1,\"b\":2}"}, {"// c\r[1]", 0, "[1]"}, {"[1, // x\r\n 2]", 0, "[1,2]"}, {"[1, // x\r// y\r\r2]", 0, "[1,2]"},
	{"[1, /* x\r y */ 2]", 0, "[1,2]"}, {"[1]// x\r", PLIST_NoTrailing, "[1]"}, {"[1]// x\r2", PLIST_NoTrailing, "ERR"}, {"[1, // x\r 2]", PLIST_Strict, "ERR"},
	{"[0x7FFFFFFFFFFFFFFF]", 0, "[9223372036854775807]"}, {"[0x8000000000000000]", 0, "[9223372036854775808]"},   /* 64-bit hex used to load as negative */
	{"[0xFFFFFFFFFFFFFFFF]", 0, "[18446744073709551615]"}, {"[0x000ffffffffffffffff]", 0, "[18446744073709551615]"},
	{"[0x10]", 0, "[16]"}, {"[+1]", 0, "[1]"}, {"[.5]", 0, "[0.5]"}, {"[5.]", 0, "[5]"},
	{"[NaN]", 0, "[\"NaN\"]"}, {"[Infinity]", 0, "[\"Infinity\"]"},
	{"[-Infinity,+Infinity,-NaN,+NaN]", 0, "[\"-Infinity\",\"+Infinity\",\"-NaN\",\"+NaN\"]"},   /* never numbers: strings, as if quoted */
	{"[inf,-inf,+INF,-nan]", 0, "[\"inf\",\"-inf\",\"+INF\",\"-nan\"]"}, {"{a:-Infinity,b:-NaN}", 0, "{\"a\":\"-Infinity\",\"b\":\"-NaN\"}"},
	{"[-Infinity/*c*/,-5]", 0, "[\"-Infinity\",-5]"}, {"[-Infinit]", 0, "ERR"}, {"[-Infinityx]", 0, "ERR"}, {"[-foo]", 0, "ERR"}, {"[-]", 0, "ERR"}, {"[--Infinity]", 0, "ERR"},
	{"NaN", 0, "ERR"}, {"-Infinity", 0, "ERR"}, {"[-inf", 0, "ERR"}, {"[-Infinity]", PLIST_Strict, "ERR"}, {"[-NaN]", PLIST_Strict, "ERR"},
	{"[\"a\nb\"]", 0, "[\"a\\nb\"]"},
	/* JSON5 escapes: these used to lose the backslash and keep the rest */
	{"[\"\\x41\\x7a!\"]", 0, "[\"Az!\"]"}, {"['\\xe9\\xE9']", 0, "[\"\xC3\xA9\xC3\xA9\"]"}, {"[\"\\x4\"]", 0, "ERR"}, {"[\"\\xg1\"]", 0, "ERR"}, {"[\"\\x\"]", 0, "ERR"},
	{"[\"a\\vb\"]", 0, "[\"a\\u000Bb\"]"}, {"[\"\\a\\'\\q\"]", 0, "[\"a'q\"]"}, {"[\"\\\\v\\\\x41\\\\0\"]", 0, "[\"\\\\v\\\\x41\\\\0\"]"},
	{"[\"\\0\"]", 0, "[\"\\u0000\"]"}, {"[\"\\x00\"]", 0, "[\"\\u0000\"]"}, {"[\"a\\0b\\0\"]", 0, "[\"a\\u0000b\\u0000\"]"}, {"{\"\\0\":1}", 0, "{\"\\u0000\":1}"}, {"[\"\\01\"]", 0, "ERR"}, {"[\"\\0", 0, "ERR"},
	{"[\"a\\\nb\"]", 0, "[\"ab\"]"}, {"[\"a\\\r\nb\"]", 0, "[\"ab\"]"}, {"[\"a\\\rb\"]", 0, "[\"ab\"]"}, {"[\"a\\\xE2\x80\xA8" "b\\\xE2\x80\xA9\"]", 0, "[\"ab\"]"}, {"[\"\\\n\"]", 0, "[\"\"]"}, {"[\"\\\n\\\n\\x41\\\n\"]", 0, "[\"A\"]"}, {"[\"\\\xE2\x82\xAC\"]", 0, "[\"\xE2\x82\xAC\"]"},
	{"[\"\xF4\x8F\\\n\xBF\xBF\"]", 0, "ERR"},                                /* U+10FFFF, split over two lines */
	{"[\"\\x41\"]", PLIST_Strict, "ERR"}, {"[\"\\v\"]", PLIST_Strict, "ERR"}, {"[\"\\0\"]", PLIST_Strict, "ERR"}, {"[\"\\\n\"]", PLIST_Strict, "ERR"}, {"[\"\\\xE2\x80\xA8\"]", PLIST_Strict, "ERR"},
	/* JSON5 Unicode white space: it used to become part of a string */
	{"\xC2\xA0[\xC2\xA0""1\xC2\xA0,\xE3\x80\x80true\xE3\x80\x80,\xEF\xBB\xBFnull\xE2\x80\xA8]", 0, "[1,true,null]"}, {"{\xE2\x80\x83""a\xE2\x80\x83:\xE2\x81\x9F'b'\xE1\x9A\x80}", 0, "{\"a\":\"b\"}"},
	{"[\xE2\x80\x80x\xE2\x80\x8A,\xE2\x80\xA9y\xE2\x80\xAF,-Infinity\xC2\xA0]", 0, "[\"x\",\"y\",\"-Infinity\"]"}, {"[\"\xC2\xA0x\"]", 0, "[\"\xC2\xA0x\"]"}, {"\xC2\xA0// c\n\xC2\xA0true", 0, "true"},
	{"[\xE2\x80\x8B]", 0, "[\"\xE2\x80\x8B\"]"}, {"[\xC3\xA0]", 0, "[\"\xC3\xA0\"]"}, {"[1]\xC2\xA0/*c*/\xC2\xA0", PLIST_NoTrailing, "[1]"}, {"[1]\xC2\xA0x", PLIST_NoTrailing, "ERR"}, {"[1]\xC2", PLIST_NoTrailing, "ERR"}, {"\xC2\xA0", 0, "ERR"}, {"[\xC2", 0, "ERR"},
	{"[\xC2\xA0""1]", PLIST_Strict, "ERR"}, {"[1\xC2\xA0]", PLIST_Strict, "ERR"}, {"[1]\xC2\xA0", PLIST_Stricter, "ERR"},
	/* JSON5 negative hex */
	{"[-0x10,-0XfF,-0x0,+0x10]", 0, "[-16,-255,0,16]"}, {"-0x10", 0, "-16"}, {"[-0x7FFFFFFFFFFFFFFF,-0x8000000000000000]", 0, "[-9223372036854775807,-9223372036854775808]"},
	{"[-0xFFFFFFFFFFFFFFFF]", 0, "[-18446744073709551615]"}, {"[-0x10000000000000000]", 0, "[0xFFFFFFFFFFFFFFFF0000000000000000]"}, {"[-0x80000000000000000000000000000000]", 0, "ERR"},
	{"[-0x]", 0, "ERR"}, {"[-0xg]", 0, "ERR"}, {"[--0x1]", 0, "ERR"}, {"[-0x10]", PLIST_Strict, "ERR"},
	/* JSON5 \u escapes in a name without quotes: only letters and digits that could be there without the escape */
	{"{\\u0061:1}", 0, "{\"a\":1}"}, {"{a\\u0062c\\u0031\\u005f\\u0024:1}", 0, "{\"abc1_$\":1}"}, {"{\\u00e9\\u20AC:1}", 0, "{\"\xC3\xA9\xE2\x82\xAC\":1}"}, {"[\\u0061b]", 0, "[\"ab\"]"}, {"{\\u0074rue:1}", 0, "{\"true\":1}"},
	{"{\\u0031:1}", 0, "ERR"}, {"{a\\u0020b:1}", 0, "ERR"}, {"{a\\u003a1}", 0, "ERR"}, {"{a\\u0000:1}", 0, "ERR"}, {"{a\\u00a0:1}", 0, "ERR"}, {"{\\ud83d\\ude00:1}", 0, "ERR"},
	{"{\\x61:1}", 0, "ERR"}, {"{a\\:1}", 0, "ERR"}, {"{\\u006:1}", 0, "ERR"}, {"[\\", 0, "ERR"}, {"[\\u00", 0, "ERR"}, {"[a\\u0062", 0, "ERR"}, {"\\u0061", 0, "ERR"}, {"{\\u0061:1}", PLIST_Strict, "ERR"}, {"{a\\u0062:1}", PLIST_Strict, "ERR"},
	/* JSON5 vertical tab and form feed as white space */
	{"\v{\fa\v:\f1\v}\f", 0, "{\"a\":1}"}, {"[\ftrue\v,\v-0x1\f,\v// c\n]", 0, "[true,-1]"}, {"[1]\v\f", PLIST_NoTrailing, "[1]"}, {"[\f1]", PLIST_Strict, "ERR"}, {"[1]\f", PLIST_Stricter, "ERR"},
	/* true, false and null as keys without quotes are names; as values they keep their meaning */
	{"{true:1}", 0, "{\"true\":1}"}, {"{null:1}", 0, "{\"null\":1}"}, {"{false:false,true:true,null:null}", 0, "{\"false\":false,\"true\":true,\"null\":null}"}, {"{a:{true:[true]},}", 0, "{\"a\":{\"true\":[true]}}"}, {"{true:1,'true':2}", 0, "{\"true\":2}"},
	{"{true}", 0, "ERR"}, {"{true,1}", 0, "ERR"}, {"{1:1}", 0, "ERR"}, {"{[]:1}", 0, "ERR"}, {"{,:1}", 0, "ERR"}, {"{true:1}", PLIST_Strict, "ERR"}, {"{null:1}", PLIST_Strict, "ERR"},
	/* errors that no flag excuses */
	{"", 0, "ERR"}, {"   ", 0, "ERR"}, {"[1e400]", 0, "ERR"}, {"{\"a\":1 \"b\":2}", 0, "ERR"}, {"{\"CF$Date\":\"nope\"}", 0, "{\"CF$Date\":\"nope\"}"},
	/* PLIST_Strict: standard JSON only */
	{"{\"a\":,}", 0, "ERR"}, {"{\"a\"::}", 0, "ERR"}, {"{\"a\"::}", PLIST_Strict, "ERR"}, {"[ok\xE2\x82ok]", 0, "ERR"},   /* no value; bad UTF-8 without quotes */
	{"[1,2,]", PLIST_Strict, "ERR"}, {"{a:1}", PLIST_Strict, "ERR"}, {"['x']", PLIST_Strict, "ERR"},
	{"// c\n[1]", PLIST_Strict, "ERR"}, {"[\"a\tb\"]", PLIST_Strict, "ERR"}, {"[\"\\ud83d\"]", PLIST_Strict, "ERR"},
	{"[NaN]", PLIST_Strict, "ERR"}, {"[+1]", PLIST_Strict, "ERR"}, {"[01]", PLIST_Strict, "ERR"}, {"[0x10]", PLIST_Strict, "ERR"},
	{"[1,2]", PLIST_Strict, "[1,2]"}, {"{\"a\":[true,null]}", PLIST_Strict, "{\"a\":[true,null]}"},
	/* trailing text: ignored unless PLIST_NoTrailing */
	{"[1] x", 0, "[1]"}, {"[1][2]", 0, "[1]"}, {"[1] x", PLIST_Strict, "[1]"},
	{"[1] x", PLIST_NoTrailing, "ERR"}, {"[1] \n", PLIST_NoTrailing, "[1]"}, {"[1] //e\n", PLIST_NoTrailing, "[1]"},
	{"[1]//e", PLIST_NoTrailing, "[1]"}, {"[1] /* e */", PLIST_NoTrailing, "[1]"},
	{"[1] x", PLIST_Stricter, "ERR"}, {"[1]//e", PLIST_Stricter, "ERR"},
	/* CF$ one-key dictionaries: converted to real types unless PLIST_Strict.  The writer turns them back. */
	{"{\"CF$UID\":5}", 0, "{\"CF$UID\":5}"}, {"{\"CF$Data\":\"AQID\"}", 0, "{\"CF$Data\":\"AQID\"}"},
	{"{\"CF$Date\":\"2001-01-01T00:00:00Z\"}", 0, "{\"CF$Date\":\"2001-01-01T00:00:00Z\"}"},
	{"{\"CF$Data\":\"AQIDQID\"}", 0, "{\"CF$Data\":\"AQIDQIA=\"}"},        /* base64 without padding is accepted */
	{"{\"CF$Data\":\"AQ\\n ID\"}", 0, "{\"CF$Data\":\"AQID\"}"}, {"{\"CF$Data\":\"\"}", 0, "{\"CF$Data\":\"\"}"},
	{"{\"CF$Data\":\"!!A!!\"}", 0, "{\"CF$Data\":\"!!A!!\"}"}, {"{\"CF$Data\":\"AQ-_\"}", 0, "{\"CF$Data\":\"AQ-_\"}"},   /* not base64: an ordinary dictionary */
	{"{\"CF$Data\":\"AQIDA\"}", 0, "{\"CF$Data\":\"AQIDA\"}"}, {"{\"CF$Data\":\"AQ==AQ==\"}", 0, "{\"CF$Data\":\"AQ==AQ==\"}"},
	{"{\"CF$UID\":5}", PLIST_Strict, "{\"CF$UID\":5}"},
	};

TEST(table) {
	for (unsigned i = 0; i < sizeof rows / sizeof *rows; ++i) {
		const char *got = JJ(rows[i].in, rows[i].fl);
		++t_checks;
		if (strcmp(got, rows[i].want)) { ++t_failed; t_cur_failed = 1;
			printf("  FAIL row %u: in \"%s\" flags 0x%llx: got \"%s\" want \"%s\"\n", i, rows[i].in, (unsigned long long)rows[i].fl, got, rows[i].want); }
		}
	}

TEST(strict_keeps_cf_dicts_as_dictionaries) {
	cleanO Obj a = L("{\"CF$UID\":5}", PLIST_Json);
	cleanO Obj b = L("{\"CF$UID\":5}", PLIST_Json | PLIST_Strict);
	CHECK(a && b);
	CHECK(a && strcmp(kindO(a), "Dictionary"));
	CHECK(b && !strcmp(kindO(b), "Dictionary"));
	}

TEST(strict_writer_refuses_cf_types) {
	cleanO Obj a = L("{\"CF$UID\":5}", PLIST_Json);
	cleanO Obj d = L("{\"CF$Data\":\"AQID\"}", PLIST_Json);
	CHECK(!W(a, PLIST_Json | PLIST_Strict));
	CHECK(!W(d, PLIST_Json | PLIST_Strict));
	cleanO Data ok = W(d, PLIST_Json); CHECK(ok);
	}

TEST(writer_options) {
	cleanO Obj o = L("{\"a\":[1,\"x/y<\"]}", PLIST_Json);
	cleanO Data p = W(o, PLIST_Json | JSON_Pretty);   CHECK(p && lines(p) > 1);
	cleanO Data c = W(o, PLIST_Json);                 CHECK(c && lines(c) <= 1);
	cleanO Data n = W(o, PLIST_Json | JSON_NoEscapeSlash);
	CHECK(has(c, "x\\/y") && !has(n, "x\\/y") && has(n, "x/y"));
	cleanO Obj s = L("[\"a</script>x/y\"]", PLIST_Json);
	cleanO Data h = W(s, PLIST_Json | JSON_HTML);      /* JSON_HTML escapes only the slash after '<', so </script> cannot end a page's script */
	CHECK(has(h, "<\\/script>") && has(h, "x/y"));
	}

TEST(depth_limit) {
	enum { N = MAX_PLEVEL };                           /* nesting of 100 loads, 101 does not */
	char ok[2 * N + 4], deep[2 * N + 8]; int p = 0;
	for (int i = 0; i < N; ++i) ok[p++] = '[';
	for (int i = 0; i < N; ++i) ok[p++] = ']';
	ok[p] = 0;
	CHECK(loads(ok, PLIST_Json));
	snprintf(deep, sizeof deep, "[%s]", ok);
	CHECK(!loads(deep, PLIST_Json));
	}

TEST(unwritable_values) {
	cleanO Array a = newO(Array);
	cleanO Real nan = Real_Value(NAN);                  /* NAN, not 0.0/0.0: the compiler refuses to divide by a constant zero */
	Array_addObject(a, nan);
	cleanO Data d = W(a, PLIST_Json);
	CHECK(!d);                                          /* NaN has no JSON form */
	}

static char *put(char *p, const char *s) { size_t n = strlen(s); memcpy(p, s, n + 1); return p + n; }   /* stpcpy, which Windows does not have */

TEST(many_comments) {                                           /* each comment used to count as a level, so about 100 in a row failed */
	enum { N = 5000 };
	for (int kind = 0; kind < 3; ++kind) {
		const char *c = kind == 0 ? "// line\n" : kind == 1 ? "/* a **/" : "//\n \t/**/\r\n";
		char *s = malloc(4 * N * strlen(c) + 100), *p = s;
		const char *part[] = { "", "{", "a", ":1", "}" };
		for (int k = 0; k < 5; ++k) { p = put(p, part[k]); if (k < 4) for (int j = 0; j < N; ++j) p = put(p, c); }
		cleanO Obj o = L(s, 0); CHECK(o && !strcmp(J(o), "{\"a\":1}"));
		CHECK(!loads(s, PLIST_Strict));
		p[-1] = 0; CHECK(!loads(s, 0));                          /* no closing brace */
		free(s);
		}
	char deep[300]; memset(deep, '[', 120); memset(deep + 120, ']', 120); deep[240] = 0;
	CHECK(!loads(deep, 0));                                      /* real nesting still counts */
	}

TEST(longest_name) {                                            /* a name without quotes holds 512 bytes, written with escapes or not */
	for (int kind = 0; kind < 3; ++kind) for (int n = 509; n < 517; ++n) {
		const char *unit = kind == 0 ? "a" : kind == 1 ? "\\u0061" : "\\u20ac"; int bytes = kind == 2 ? 3 : 1, k = n / bytes;
		char *s = malloc(6 * k + 8), *p = s; *p++ = '{';
		for (int j = 0; j < k; ++j) p = put(p, unit);
		strcpy(p, ":1}"); CHECK(loads(s, 0) == (k * bytes <= 512)); free(s);
		}
	}

TEST(short_nul_escapes) {                                       /* \0 is 2 bytes in the file and 4 in memory, so a string can grow while it loads */
	static const int counts[] = { 1, 1023, 1024, 1025, 2047, 2048, 2049, 100000 };
	for (unsigned k = 0; k < sizeof counts / sizeof *counts; ++k) {
		int n = counts[k]; char *s = malloc(2 * n + 5), *p = s;
		*p++ = '['; *p++ = '"'; for (int j = 0; j < n; ++j) { *p++ = '\\'; *p++ = '0'; } *p++ = '"'; *p++ = ']'; *p = 0;
		cleanO Obj o = L(s, 0); free(s); CHECK(o); if (!o) continue;
		char *str = Array_subInt(o, 0); CHECK(str && (int)strlen(str) == 4 * n);
		CHECK(str && !memcmp(str + 4 * n - 4, "\xF4\x8F\xBF\xBF", 4));
		}
	}

int main(void) {
	RUN(table);
	RUN(strict_keeps_cf_dicts_as_dictionaries);
	RUN(strict_writer_refuses_cf_types);
	RUN(writer_options);
	RUN(depth_limit);
	RUN(unwritable_values);
	RUN(many_comments);
	RUN(longest_name);
	RUN(short_nul_escapes);
	SUMMARY();
	}
