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
	{"<integer>0x10</integer>", "16"}, {"<integer> - 5 </integer>", "-5"}, {"<integer>+ 5</integer>", "5"},   /* Apple's loader takes these too */
	{"<integer>-0x10</integer>", "-16"}, {"<integer> - 0X1f</integer>", "-31"}, {"<integer>+0x10</integer>", "16"}, {"<integer>-0x0</integer>", "0"}, {"<integer>-0x000000000000000000000000000000000000000001</integer>", "-1"},   /* a hexadecimal number may have a sign */
	{"<integer>-0x7FFFFFFFFFFFFFFF</integer>", "-9223372036854775807"}, {"<integer>-0x8000000000000000</integer>", "-9223372036854775808"}, {"<integer>-0xFFFFFFFFFFFFFFFF</integer>", "-18446744073709551615"},
	{"<integer>-0x10000000000000000</integer>", "0xFFFFFFFFFFFFFFFF0000000000000000"}, {"<integer>-0x80000000000000000000000000000000</integer>", "ERR"},
	{"<integer>-0x</integer>", "ERR"}, {"<integer>-0xg</integer>", "ERR"}, {"<integer>--0x1</integer>", "ERR"}, {"<integer>-+0x1</integer>", "ERR"}, {"<integer>0x-1</integer>", "ERR"}, {"<integer>-0x 1</integer>", "ERR"},
	{"<integer>+ -5</integer>", "ERR"}, {"<integer>- </integer>", "ERR"}, {"<integer>+ </integer>", "ERR"}, {"<integer>- +5</integer>", "ERR"}, {"<integer>-x</integer>", "ERR"},
	{"<dict><key>CF$Null</key><true/></dict>", "null"}, {"<dict><key>CF$Null</key><false/></dict>", "{\"CF$Null\":false}"},
	{"<string>a\r\nb</string>", "\"a\\r\\nb\""},           /* line ends stay as they are, as in Apple's loader */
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
	{"<dict><key/><string>x</string></dict>", "{\"\":\"x\"}"}, {"<dict><key></key><string>x</string></dict>", "{\"\":\"x\"}"},   /* an empty key, both ways */
	{"<dict><key>a</key><true/><key />\n<dict><key/><null/></dict><key>b</key><false/></dict>", "{\"a\":true,\"\":{\"\":null},\"b\":false}"},
	{"<array>// x\r<true/>\n<false/></array>", "[true,false]"},                       /* a CR alone ends a comment */
	/* malformed */
	{"<dict><key/></dict>", "ERR"}, {"<dict><key/><key>a</key><true/></dict>", "ERR"}, {"<dict><key/></key><true/></dict>", "ERR"}, {"<key/>", "ERR"}, {"<array><key/></array>", "ERR"},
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
	/* very old Mac files have a SYSTEM doctype */
	CHECK(loads("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!DOCTYPE plist SYSTEM \"file://localhost/System/Library/DTDs/PropertyList.dtd\">\n<plist version=\"0.9\">\n<dict/>\n</plist>\n", PLIST_Stricter));
	CHECK(loads("<!DOCTYPE codalist SYSTEM \"x\"><codalist><dict/></codalist>", 0));
	CHECK(!loads("<!DOCTYPE plist OTHER \"x\"><plist><dict/></plist>", 0)); CHECK(!loads("<!DOCTYPE html SYSTEM \"x\"><plist><dict/></plist>", 0));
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
	/* keys keep their order unless PLIST_SortKeys; t_flags.c checks this for every format */
	CHECK(d && strstr((char *)d, "<key>b</key>") < strstr((char *)d, "<key>a</key>"));
	cleanO Data s = W(o, PLIST_Apple | PLIST_SortKeys);
	CHECK(s && strstr((char *)s, "<key>a</key>") < strstr((char *)s, "<key>b</key>"));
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

TEST(amp38_in_keys_and_values) {
	cleanO Obj o = L("{\"a&b\":\"c&d\"}", PLIST_Json);
	uhuge fmts[] = { PLIST_Apple, PLIST_Coda_C };
	for (int i = 0; i < 2; ++i) {
		cleanO Data d = W(o, fmts[i] | PLIST_Amp38);  CHECK(has(d, "<key>a&#38;b</key>"));  CHECK(has(d, "<string>c&#38;d</string>"));  CHECK(!has(d, "&amp;"));
		cleanO Data e = W(o, fmts[i]);                CHECK(has(e, "<key>a&amp;b</key>"));  CHECK(has(e, "<string>c&amp;d</string>"));
		cleanO Obj r = CodaP_FromBlock((int)sizeO(d), d, 0);  CHECK_STR(J(r), "{\"a&b\":\"c&d\"}");
		}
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

/* <keyword> before an array or a dictionary is its name, but a word with a ! is a YAML tag and stays a Keyword */
TEST(keyword_tags) {
	static const char *yaml = "a: !GetAtt\n  - A\n  - !Ref B\nb: !M\n  k: !L []\n  l: !D {}\nc: !S s\n";
	cleanO Obj o = Yaml_FromBlock((int)strlen(yaml), (pointer)yaml, 0); CHECK(o); if (!o) return;
	cleanO Data x = W(o, PLIST_Coda_C); CHECK(x); if (!x) return;
	cleanO Obj back = CodaP_FromBlock((int)sizeO(x), x, PLIST_Stricter); CHECK(back); if (!back) return;
	cleanO FileMem fm = FileMem_Open(NULL); CHECK(Yaml_toStream(fm, back, PLIST_ObjectStream)); cleanO Data y = FileMem_ToData(fm);
	CHECK(y && (size_t)sizeO(y) == strlen(yaml) + 4 && !memcmp((char *)y + 4, yaml, strlen(yaml)));
	cleanO Data x2 = W(back, PLIST_Coda_C); CHECK(x2 && sizeO(x2) == sizeO(x) && !memcmp(x2, x, sizeO(x)));

	cleanO Obj t = L("<codalist><keyword>!t</keyword><array><true/></array></codalist>", 0);
	CHECK(t && isa_(t, Keyword) && !strcmp(((Keyword)t)->word, "!t") && isa_(((Keyword)t)->item, Array));
	cleanO Obj n = L("<codalist><keyword>name</keyword><array><true/></array></codalist>", 0);
	CHECK(n && isa_(n, Array) && Array_get_name((Array)n) && !strcmp(Array_get_name((Array)n), "name"));
	cleanO Obj d = L("<codalist><keyword>name</keyword><dict/></codalist>", 0); CHECK(d && isa_(d, Dictionary));
	cleanO Obj s = L("<codalist><keyword>&lt;set&gt;</keyword><array/></codalist>", 0); CHECK(s && isa_(s, Array) && Array_isaSet((Array)s));
	/* the array in a Keyword keeps its own name */
	cleanO Keyword both = Keyword_Value("!t", n); cleanO Data bx = W(both, PLIST_Coda_C); cleanO Obj b = bx ? CodaP_FromBlock((int)sizeO(bx), bx, 0) : NULL;
	CHECK(b && isa_(b, Keyword) && isa_(((Keyword)b)->item, Array) && !strcmp(Array_get_name((Array)((Keyword)b)->item), "name"));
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
TEST(bad_escape_in_a_long_string) {                             /* text over 4,096 bytes has its own buffer: the message read past the small one */
	static const int len[] = { 10, 4000, 4090, 4096, 5000, 100000, 9000000 };
	static const char *item[] = { "<plist><string>%s</string></plist>", "<plist><dict><key>%s</key><true/></dict></plist>" };
	for (int j = 0; j < 7; ++j) for (int k = 0; k < 2; ++k) {
		int size = len[j] + 100;  char *t = malloc(len[j] + 6), *doc = malloc(size);
		memset(t, 'x', len[j]); strcpy(t + len[j], "&bad;");  snprintf(doc, size, item[k], t);
		OErrorSet(NULL);  CHECK(!loads(doc, 0));  CHECK_STR((char *)OError(), "line 1: StringDecode(&bad;   ) error.");
		free(t); free(doc);
		}
	}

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
	const char *empty = "<dict><key/><integer>1</integer><key></key><integer>2</integer></dict>";
	CHECK_STR(XJ(P(empty), 0), "{\"\":2}"); CHECK_STR(XJ(P(empty), PLIST_Strict), "ERR");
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
TEST(declaration) {
	CHECK(loads("<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<plist><dict/></plist>", PLIST_Apple | PLIST_Strict));   /* the case of the name does not matter */
	CHECK(loads("<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<codalist><dict/></codalist>", 0));
	CHECK(!loads("<?xml version=\"1.0\" encoding=\"utf-7\"?>\n<plist><dict/></plist>", PLIST_Apple));
	CHECK(!loads("<?xml version=\"1.0\" encoding=\"utf-8\"", PLIST_Apple));
	CHECK(!loads("<?xml?><plist><dict/></plist>", PLIST_Apple));
	static const struct { const char *head; int ok; } v[] = {
		{ "version=\"1.0\"", 1 }, { "version='1.0' encoding='UTF-8'", 1 }, { "version='1.0' encoding=\"Utf-8\"  ", 1 }, { " version = '1.0'\n\tencoding = 'UTF-8' ", 1 },
		{ "version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"", 1 }, { "version='1.0' standalone='no'", 1 },
		{ "", 0 }, { "encoding='UTF-8'", 0 }, { "version='1.1'", 0 }, { "version=1.0", 0 }, { "version='1.0\"", 0 }, { "version='1.0", 0 }, { "version='1.0'encoding='UTF-8'", 0 },
		{ "version='1.0' encoding='UTF-16'", 0 }, { "version='1.0' encoding='UTF-8-and-more'", 0 }, { "version='1.0' encoding=''", 0 }, { "version='1.0' standalone='maybe'", 0 },
		{ "version='1.0' encoding='UtF-8' standalone='yes'", 1 }, { "version='1.0' encoding='UtF'", 0 }, { "version='1.0' encoding='UTF8'", 0 },
		{ "version='1.0' standalone='YES'", 0 }, { "version='1.0' standalone='No'", 0 }, { "version='1.0' standalone='yesno'", 0 }, { "version='1.0' standalone=''", 0 },
		{ "version='1.0' standalone='no' encoding='UTF-8'", 0 }, { "version='1.0' version='1.0'", 0 }, { "version='1.0' x='1'", 0 }, { "version", 0 }, { "version=", 0 } };
	for (unsigned i = 0; i < sizeof v / sizeof *v; ++i) for (int k = 0; k < 2; ++k) {
		char t[200]; snprintf(t, sizeof t, "<?xml %s?>\n<%s><dict/></%s>", v[i].head, k ? "codalist" : "plist", k ? "codalist" : "plist");
		CHECK(loads(t, PLIST_Strict) == v[i].ok);
		}
	CHECK(!loads("<?xmlversion='1.0'?><plist><dict/></plist>", 0));
	CHECK(loads("<plist><dict/></plist>", PLIST_Apple));        /* no declaration at all is fine */
	}

int main(void) {
	RUN(table);
	RUN(top_level_null);
	RUN(dialect_follows_root_tag);
	RUN(strict_and_trailing);
	RUN(writer_apple_layout);
	RUN(writer_escapes);
	RUN(amp38_in_keys_and_values);
	RUN(encoding_line_only_in_apple_xml);
	RUN(keyword_null);
	RUN(keyword_tags);
	RUN(hex_integers);
	RUN(bad_base64);
	RUN(bad_escape_in_a_long_string);
	RUN(white_space_in_tags);
	RUN(root_tag);
	RUN(duplicate_keys);
	RUN(any_c_string);
	RUN(declaration);
	SUMMARY();
	}
