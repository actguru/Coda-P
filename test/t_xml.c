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

/* Known limitation, pinned so a change is noticed: the loader wants the declaration exactly as
   <?xml version="1.0" encoding="UTF-8"?>.  A declaration without encoding, or with single quotes, is valid XML but is refused.
   If you fix that, flip these two checks. */
TEST(known_declaration_strictness) {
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
	RUN(known_declaration_strictness);
	SUMMARY();
	}
