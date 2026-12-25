/* XML property lists: the Apple <plist> and Coda-C <codalist> dialects. */
#include "test.h"

#define HEAD "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<plist version=\"1.0\">\n"
#define TAIL "\n</plist>\n"
/* Load XML text and return it as compact JSON, or "ERR". */
static const char *XJ(const char *text, huge flags) {
	static char buf[4096];
	cleanO Obj o = L(text, PLIST_Apple | PLIST_Coda_C | flags);
	if (!o) return "ERR";
	snprintf(buf, sizeof buf, "%s", J(o));
	return buf;
}
static const char *P(const char *body) { static char b[8192]; snprintf(b, sizeof b, HEAD "%s" TAIL, body); return b; }

typedef struct { const char *body, *want; } Row;
static const Row rows[] = {
	{"<dict/>", "{}"}, {"<array/>", "[]"}, {"<array><integer>1</integer><integer>-2</integer></array>", "[1,-2]"},
	{"<dict><key>a</key><string>x</string><key>b</key><true/><key>c</key><false/></dict>", "{\"a\":\"x\",\"b\":true,\"c\":false}"},
	{"<integer>9223372036854775807</integer>", "9223372036854775807"},
	{"<integer>0x10</integer>", "16"},
	{"<real>1.5</real>", "1.5"}, {"<real>2</real>", "2"},
	{"<string>a&lt;b&amp;c&gt;&quot;&apos;</string>", "\"a<b&c>\\\"'\""},
	{"<string>&#65;&#x42;</string>", "\"AB\""},
	{"<string><![CDATA[<raw>]]></string>", "\"<raw>\""},
	{"<string/>", "\"\""}, {"<string></string>", "\"\""},
	{"<data>AQID</data>", "{\"CF$Data\":\"AQID\"}"},
	{"<data>\n\tAQ\n\tID\n</data>", "{\"CF$Data\":\"AQID\"}"},                      /* white space inside base64 is skipped */
	{"<date>2001-01-01T00:00:00Z</date>", "{\"CF$Date\":\"2001-01-01T00:00:00Z\"}"},
	{"<!-- note --><dict/>", "{}"},
	{"<dict><key>a</key><dict><key>b</key><array/></dict></dict>", "{\"a\":{\"b\":[]}}"},
	/* malformed */
	{"<dict>", "ERR"}, {"<array></dict>", "ERR"}, {"<dict><key>a</key></dict>", "ERR"}, {"<dict><string>x</string></dict>", "ERR"},
	{"<integer>abc</integer>", "ERR"}, {"<date>nope</date>", "ERR"}, {"<bogus/>", "ERR"}, {"<string>&nosuch;</string>", "ERR"},
	{"", "ERR"},
	};

TEST(table) {
	for (unsigned i = 0; i < sizeof rows / sizeof *rows; ++i) {
		const char *got = XJ(P(rows[i].body), 0);
		++t_checks;
		if (strcmp(got, rows[i].want)) { ++t_failed; t_cur_failed = 1;
			printf("  FAIL row %u: <plist>%s</plist>: got \"%s\" want \"%s\"\n", i, rows[i].body, got, rows[i].want); }
		}
	}

TEST(top_level_null) {                                  /* regression: the loader's internal null marker used to escape */
	cleanO Obj a = L(P("<null/>"), PLIST_Apple);
	CHECK(a);
	CHECK(a && !strcmp(J(a), "null"));
	cleanO Obj b = L(P("<dict><key>CF$Null</key><true/></dict>"), PLIST_Apple);
	CHECK(b && !strcmp(J(b), "null"));
	cleanO Obj c = L(P("<array><dict><key>CF$Null</key><true/></dict></array>"), PLIST_Apple);
	CHECK(c && !strcmp(J(c), "[null]"));
	}

TEST(dialect_follows_root_tag) {
	const char *cl = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<codalist>\n<dict/>\n</codalist>\n";
	CHECK(loads(cl, PLIST_Coda_C));
	CHECK(!loads(cl, PLIST_Apple));
	CHECK(loads(cl, PLIST_Apple | PLIST_Coda_C));
	CHECK(loads(P("<dict/>"), PLIST_Apple));
	CHECK(!loads(P("<dict/>"), PLIST_Coda_C));
	}

TEST(strict_and_trailing) {
	CHECK(loads(P("<dict/>") , PLIST_Apple | PLIST_NoTrailing));
	char b[256]; snprintf(b, sizeof b, "%s<junk/>", P("<dict/>"));
	CHECK(loads(b, PLIST_Apple));
	CHECK(!loads(b, PLIST_Apple | PLIST_NoTrailing));
	}

TEST(writer_apple_layout) {
	cleanO Obj o = L("{\"b\":[1,2],\"a\":\"x\"}", PLIST_Json);
	cleanO Data d = W(o, PLIST_Apple);
	CHECK(has(d, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"));
	CHECK(has(d, "<!DOCTYPE plist"));
	CHECK(has(d, "<plist version=\"1.0\">"));
	cleanO Data n = W(o, PLIST_Apple | PLIST_NoDoctype | PLIST_NoEncoding);
	CHECK(n && !has(n, "<!DOCTYPE") && !has(n, "encoding="));
	/* keys are sorted unless PLIST_UnsortedDict */
	CHECK(d && strstr((char *)d, "<key>a</key>") < strstr((char *)d, "<key>b</key>"));
	cleanO Data it = W(o, PLIST_Apple | PLIST_ITUNES);
	CHECK(it && has(it, "<plist"));
	}

TEST(writer_escapes) {
	cleanO Obj o = L("[\"<a&b>\\u0001\"]", PLIST_Json);
	cleanO Data d = W(o, PLIST_Apple);
	CHECK(has(d, "&lt;a&amp;b&gt;"));
	CHECK(!has(d, "<a&b>"));
	cleanO Obj back = CodaP_FromBlock((int)sizeO(d), d, 0);
	CHECK(back && !strcmp(J(back), "[\"<a&b>\\u0001\"]"));
	}

TEST(encoding_line_only_in_apple_xml) {
	cleanO Obj o = L("[1]", PLIST_Json);
	cleanO Data a = W(o, PLIST_Apple), c = W(o, PLIST_Coda_C), n = W(o, PLIST_Coda_C | PLIST_NoEncoding);
	CHECK(has(a, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"));
	CHECK(c && !has(c, "<?xml") && !has(c, "encoding") && has(c, "<!DOCTYPE codalist") && has(c, "<codalist>"));
	CHECK(n && sizeO(n) == sizeO(c) && !memcmp(n, c, sizeO(c)));
	}

/* regression: <null/> after <keyword> used to load as the string "<null>" */
TEST(keyword_null) {
	static const char *item[] = { "<null/>", "<dict><key>CF$Null</key><true/></dict>" };
	for (int j = 0; j < 2; ++j) {
		char xml[200]; snprintf(xml, sizeof(xml), "<codalist><keyword>k</keyword>%s</codalist>", item[j]);
		cleanO Obj o = L(xml, 0);
		CHECK(o && isa_(o, Keyword) && !strcmp(((Keyword)o)->word, "k") && isa_JsonNull(((Keyword)o)->item));
		cleanO Data t = o ? W(o, PLIST_Coda_C) : 0;
		CHECK(t && has(t, "<keyword>k</keyword>") && has(t, "<null/>") && !has(t, "&lt;null"));
		}
	cleanO Obj s = L("<codalist><keyword>k</keyword><string>&lt;null&gt;</string></codalist>", 0);
	CHECK(s && isa_(s, Keyword) && isa_(((Keyword)s)->item, Char) && !strcmp((char *)((Keyword)s)->item, "<null>"));
	}

/* { "v": s } or { s: "v" } saved in one format and loaded again: 1 = the same, 0 = refused by the writer, -1 = anything else */
static int keeps(char *s, bool key, uhuge fmt) {
	cleanO Dictionary d = newO(Dictionary);
	if (key) Dictionary_takeKey(d, s, Char_Value("v")); else Dictionary_takeKey(d, "v", Char_Value(s));
	cleanO FileMem fm = FileMem_Open(NULL);
	if (!CodaAny_toStream(fm, d, PLIST_ObjectStream | fmt)) return 0;
	cleanO Data t = FileMem_ToData(fm);
	cleanO Obj back = CodaAny_FromBlock((int)sizeO(t), t, fmt & (PLIST_FORMATS | PLIST_Strict));
	if (!back || !isa_(back, Dictionary) || Dictionary_count((Dictionary)back) != 1) return -1;
	Obj v = Dictionary_subKey(back, key ? s : "v");
	return v && isa_(v, Char) && !strcmp((char *)v, key ? "v" : s) ? 1 : -1;
	}

/* A C string can hold every byte but NUL.  Coda-C XML keeps them all; the other formats hold only UTF-8. */
TEST(hex_integers) {
	cleanO Obj o = L(P("<integer>0xFFFFFFFFFFFFFFFF</integer>"), PLIST_Apple); CHECK_STR(J(o), "18446744073709551615");
	cleanO Data d = W(o, PLIST_Apple); CHECK(has(d, "<integer>18446744073709551615</integer>"));
	cleanO Data b = W(o, PLIST_Binary); cleanO Obj q = b ? CodaP_FromBlock((int)sizeO(b), b, PLIST_Binary) : NULL; CHECK_STR(J(q), "18446744073709551615");
	}

TEST(bad_base64) {
	CHECK(loads(P("<data>AQ==</data>"), PLIST_Stricter)); CHECK(loads(P("<data>\n\tA Q\n</data>"), 0)); CHECK(loads(P("<data></data>"), 0));
	CHECK(!loads(P("<data>!!A!!</data>"), 0)); CHECK(!loads(P("<data>A</data>"), 0)); CHECK(!loads(P("<data>AQ==AQ==</data>"), 0));
	}

/* white space is allowed after the name in a tag, and nowhere else */
TEST(white_space_in_tags) {
	static const char *good[] = { "<true />", "<true\n\t/>", "<true\r\n/>", "<dict />", "<string >a</string >", "<dict >\n<key >a</key\n><false /></dict >",
		"<array ><null /></array\t>", "<string> fa lse</string>", "<string>a</string><!-- < x -->", 0 };
	static const char *bad[] = { "<tr ue/>", "<fa\nlse/>", "< true/>", "<true/ >", "<true / >", "<true x/>", "<tr\x01ue/>", "<true\x01/>", "< dict/>", "<di ct></dict>",
		"<dict></ dict>", "<dict>< /dict>", "<dict></di ct>", "<str ing>a</string>", "<string>a</ string>", "<string>a</str ing>",
		"<dict><k ey>a</key><true/></dict>", "<dict><key>a</ key><true/></dict>", "< !-- x --><true/>", 0 };
	static const uhuge modes[] = { 0, PLIST_Strict, PLIST_Stricter };
	for (int m = 0; m < 3; ++m) {
		for (int j = 0; good[j / 2]; ++j) {
			char b[400]; const char *root = j & 1 ? "codalist" : "plist";
			snprintf(b, sizeof b, "<%s>%s</%s>", root, good[j / 2], root); CHECK(loads(b, modes[m]));
			}
		for (int j = 0; bad[j]; ++j) {
			char b[400];
			snprintf(b, sizeof b, "<plist>%s</plist>", bad[j]); CHECK(!loads(b, modes[m]));
			snprintf(b, sizeof b, "<codalist>%s</codalist>", bad[j]); CHECK(!loads(b, modes[m]));
			}
		}
	}

TEST(root_tag) {
	static const char *good[] = { "<plist><true/></plist>", "<plist ><true/></plist >", "<plist version=\"1.0\"><true/></plist>", "<plist\n version='1.0' ><true/></plist>",
		"<codalist><true/></codalist>", "<codalist ><true/></codalist\n>", 0 };
	static const char *bad[] = { "<plistfoo><true/></plist>", "<plistfoo><true/></plistfoo>", "<plist/><true/></plist>", "<plist version=\"1.0\"/><true/></plist>",
		"< plist><true/></plist>", "<pl ist><true/></plist>", "<plist><true/></ plist>", "<plist><true/></pl ist>", "<plist><true/></plistfoo>",
		"<codalistfoo><true/></codalist>", "<codalist/><true/></codalist>", "<codalist /><true/></codalist>", "< codalist><true/></codalist>", 0 };
	for (int j = 0; good[j]; ++j) { CHECK(loads(good[j], 0)); CHECK(loads(good[j], PLIST_Stricter)); }
	for (int j = 0; bad[j]; ++j) { CHECK(!loads(bad[j], 0)); CHECK(!loads(bad[j], PLIST_Stricter)); }
	}

TEST(duplicate_keys) {
	const char *two = "<dict><key>a</key><integer>1</integer><key>a</key><integer>2</integer></dict>";
	CHECK_STR(XJ(P(two), 0), "{\"a\":2}"); CHECK_STR(XJ(P(two), PLIST_NoTrailing), "{\"a\":2}");
	CHECK_STR(XJ(P(two), PLIST_Strict), "ERR"); CHECK_STR(XJ(P(two), PLIST_Stricter), "ERR");
	CHECK(!loads("<codalist><dict><key>a</key><null/><key>&#97;</key><null/></dict></codalist>", PLIST_Strict));
	CHECK(loads(P("<array><dict><key>a</key><true/></dict><dict><key>a</key><dict><key>a</key><true/><key>A</key><true/></dict></dict></array>"), PLIST_Stricter));
	}

TEST(any_c_string) {
	static const uhuge others[] = { PLIST_Apple, PLIST_Binary, PLIST_Json, PLIST_Yaml, PLIST_Toml, PLIST_NextStep };
	char all[256]; for (int b = 1; b < 256; ++b) all[b - 1] = (char)b; all[255] = 0;
	for (int key = 0; key < 2; ++key) {
		CHECK(keeps(all, key, PLIST_Coda_C) == 1); CHECK(keeps(all, key, PLIST_Coda_C | PLIST_Strict) == 1);
		CHECK(keeps("caf\xE9 <&> ]]> \r\n", key, PLIST_Coda_C) == 1); CHECK(keeps("", key, PLIST_Coda_C) == 1);
		for (int k = 0; k < 6; ++k) CHECK(keeps(all, key, others[k]) == 0);
		for (int b = 1; b < 256; ++b) {
			char s[4] = { 'a', (char)b, 'z', 0 };
			CHECK(keeps(s, key, PLIST_Coda_C) == 1);
			for (int k = 0; k < 6; ++k) CHECK(keeps(s, key, others[k]) == (b < 128));
			}
		}
	/* a file from before 4.3, with the encoding line */
	const char *old = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<codalist>\n<string>caf\xE9</string>\n</codalist>\n";
	cleanO Obj o = L(old, 0); CHECK(o && !strcmp((char *)o, "caf\xE9"));
	CHECK(!loads(P("<string>caf\xE9</string>"), 0));
	}

/* Known limitation, pinned so a change is noticed: the loader wants the declaration exactly as
   <?xml version="1.0" encoding="UTF-8"?>, or with "utf-8".  A declaration without encoding, or with single quotes, is valid XML but is refused.
   If you fix that, flip these two checks. */
TEST(known_declaration_strictness) {
	CHECK(loads("<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<plist><dict/></plist>", PLIST_Apple | PLIST_Strict));   /* the case of the name does not matter */
	CHECK(loads("<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<codalist><dict/></codalist>", 0));
	CHECK(!loads("<?xml version=\"1.0\" encoding=\"utf-7\"?>\n<plist><dict/></plist>", PLIST_Apple));
	CHECK(!loads("<?xml version=\"1.0\" encoding=\"utf-8\"", PLIST_Apple));
	CHECK(!loads("<?xml?><plist><dict/></plist>", PLIST_Apple));
	CHECK(!loads("<?xml version=\"1.0\"?>\n<plist><dict/></plist>", PLIST_Apple));
	CHECK(!loads("<?xml version='1.0' encoding='UTF-8'?><plist><dict/></plist>", PLIST_Apple));
	CHECK(loads("<plist><dict/></plist>", PLIST_Apple));        /* no declaration at all is fine */
	}

int main(void) {
	RUN(table);
	RUN(top_level_null);
	RUN(dialect_follows_root_tag);
	RUN(strict_and_trailing);
	RUN(writer_apple_layout);
	RUN(writer_escapes);
	RUN(encoding_line_only_in_apple_xml);
	RUN(keyword_null);
	RUN(hex_integers);
	RUN(bad_base64);
	RUN(white_space_in_tags);
	RUN(root_tag);
	RUN(duplicate_keys);
	RUN(any_c_string);
	RUN(known_declaration_strictness);
	SUMMARY();
	}
