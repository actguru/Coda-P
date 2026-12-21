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
	{"[0x10]", 0, "[16]"}, {"[+1]", 0, "[1]"}, {"[.5]", 0, "[0.5]"}, {"[5.]", 0, "[5]"},
	{"[NaN]", 0, "[\"NaN\"]"}, {"[Infinity]", 0, "[\"Infinity\"]"},
	{"[\"a\nb\"]", 0, "[\"a\\nb\"]"}, {"[\"\\x41\"]", 0, "[\"x41\"]"},
	/* errors that no flag excuses */
	{"", 0, "ERR"}, {"   ", 0, "ERR"}, {"[1e400]", 0, "ERR"}, {"{\"a\":1 \"b\":2}", 0, "ERR"}, {"{\"CF$Date\":\"nope\"}", 0, "ERR"},
	/* PLIST_Strict: standard JSON only */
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
	enum { N = MAX_PLEVEL - 1 };                       /* nesting of 99 loads, 100 does not */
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

int main(void) {
	RUN(table);
	RUN(strict_keeps_cf_dicts_as_dictionaries);
	RUN(strict_writer_refuses_cf_types);
	RUN(writer_options);
	RUN(depth_limit);
	RUN(unwritable_values);
	SUMMARY();
	}
