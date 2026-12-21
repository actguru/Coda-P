/* UTF-8 validation: overlong forms, surrogates, values above U+10FFFF, stray and truncated bytes.
   The scanner uc_scan() is compared with a short reference validator over every 1- and 2-byte string,
   and over 3- and 4-byte strings built from the bytes where the rules change.  The loaders must refuse
   what the scanner refuses. */
#define CODA_C_RAW 1
#include "test.h"

/* Reference: 1 if the n bytes are well-formed UTF-8 (RFC 3629, Unicode table 3-7). */
static int ref_ok(const unsigned char *s, int n) {
	for (int i = 0; i < n; ) {
		unsigned c = s[i++];
		if (c < 0x80) continue;
		int more; unsigned lo = 0x80, hi = 0xBF;
		if (c >= 0xC2 && c <= 0xDF) more = 1;
		else if (c >= 0xE0 && c <= 0xEF) { more = 2; if (c == 0xE0) lo = 0xA0; if (c == 0xED) hi = 0x9F; }
		else if (c >= 0xF0 && c <= 0xF4) { more = 3; if (c == 0xF0) lo = 0x90; if (c == 0xF4) hi = 0x8F; }
		else return 0;
		for (int k = 0; k < more; ++k, lo = 0x80, hi = 0xBF) { if (i >= n) return 0; unsigned d = s[i++]; if (d < lo || d > hi) return 0; }
		}
	return 1;
	}
static int scan_ok(const unsigned char *s, int n) { int f = 0; uc_scan((char *)s, n, 0x7FFFFFFF, NULL, &f); return f == 0; }

TEST(scanner_matches_reference) {
	unsigned char b[4]; long bad = 0;
	for (int x = 0; x < 256; ++x) { b[0] = x; if (scan_ok(b, 1) != ref_ok(b, 1)) ++bad; }
	for (int x = 0; x < 256; ++x) for (int y = 0; y < 256; ++y) { b[0] = x; b[1] = y; if (scan_ok(b, 2) != ref_ok(b, 2)) ++bad; }
	static const unsigned char S[] = { 0x00, 0x41, 0x7F, 0x80, 0x8F, 0x90, 0x9F, 0xA0, 0xBF, 0xC0, 0xC1, 0xC2, 0xDF, 0xE0, 0xE1, 0xEC, 0xED, 0xEE, 0xEF, 0xF0, 0xF1, 0xF3, 0xF4, 0xF5, 0xF7, 0xF8, 0xFF };
	int ns = sizeof S;
	for (int i = 0; i < ns; ++i) for (int j = 0; j < ns; ++j) for (int k = 0; k < ns; ++k) {
		b[0] = S[i]; b[1] = S[j]; b[2] = S[k]; if (scan_ok(b, 3) != ref_ok(b, 3)) ++bad;
		for (int m = 0; m < ns; ++m) { b[3] = S[m]; if (scan_ok(b, 4) != ref_ok(b, 4)) ++bad; }
		}
	CHECK(bad == 0);
	}

TEST(json_refuses_invalid_utf8) {
	static const char *bad[] = {
		"\xC0\x80", "\xC0\xAF", "\xC1\xBF", "\xE0\x80\xAF", "\xE0\x9F\xBF", "\xF0\x80\x80\xAF", "\xF0\x8F\xBF\xBF",   /* overlong */
		"\xED\xA0\x80", "\xED\xBF\xBF",                                                                              /* surrogates */
		"\xF4\x90\x80\x80", "\xF7\xBF\xBF\xBF", "\xF8\x88\x80\x80\x80",                                              /* too large */
		"\xFF", "\x80", "\xE2\x82", };
	for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) {
		char js[32]; snprintf(js, sizeof js, "[\"%s\"]", bad[i]);
		CHECK(!loads(js, PLIST_Json));
		CHECK(!loads(js, PLIST_Json | PLIST_Strict));
		}
	static const char *good[] = { "\xC2\x80", "\xC3\xA9", "\xE0\xA0\x80", "\xED\x9F\xBF", "\xEF\xBF\xBF", "\xF0\x90\x80\x80", "\xF4\x8F\xBF\xBE" };   /* U+10FFFF itself is refused, see json_refuses_u10ffff */
	for (unsigned i = 0; i < sizeof good / sizeof *good; ++i) {
		char js[32]; snprintf(js, sizeof js, "[\"%s\"]", good[i]);
		CHECK(loads(js, PLIST_Json));
		}
	}

TEST(xml_refuses_invalid_utf8) {
	static const char *bad[] = { "\xC0\xAF", "\xE0\x80\xAF", "\xF0\x80\x80\xAF", "\xED\xA0\x80", "\xF4\x90\x80\x80" };
	for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) {
		char x[128]; snprintf(x, sizeof x, "<plist><array><string>%s</string></array></plist>", bad[i]);
		CHECK(!loads(x, PLIST_Apple));
		}
	CHECK(loads("<plist><array><string>\xC3\xA9</string></array></plist>", PLIST_Apple));
	}

/* uc_ToU4 then u4_ToUc: well-formed input comes back byte for byte with no faults; anything else is replaced
   (U+FFFD), counted, and the result is always well-formed. */
static int conv_check(const unsigned char *s, int n) {
	int f1 = -1, f2 = -1, f3 = -1;
	Int4 u4 = uc_ToU4((char *)s, n, &f1);
	if (!u4) return 0;
	Char back = u4_ToUc(u4, Int4_count(u4) - 1, &f2);
	Short u2 = uc_ToU2((char *)s, n, &f3);
	int ok = back && u2 && uc_faults(back) == 0;
	if (ref_ok(s, n)) ok = ok && f1 == 0 && f2 == 0 && f3 == 0 && (int)strlen(back) == n && !memcmp(back, s, n);
	else ok = ok && f1 > 0 && f3 > 0;
	if (ok && !ref_ok(s, n)) {                                   /* the UTF-16 form must be well-formed too */
		Char c2 = u2_ToUc(u2, Short_count(u2) - 1, &f2); ok = c2 && f2 == 0; if (c2) freeO(c2); }
	if (back) freeO(back); if (u2) freeO(u2); freeO(u4);
	return ok;
	}

TEST(converters_never_emit_invalid_text) {
	unsigned char b[4]; long bad = 0;
	for (int x = 1; x < 256; ++x) { b[0] = x; if (!conv_check(b, 1)) ++bad; }
	for (int x = 1; x < 256; ++x) for (int y = 1; y < 256; ++y) { b[0] = x; b[1] = y; if (!conv_check(b, 2)) ++bad; }
	static const unsigned char S[] = { 0x41, 0x7F, 0x80, 0x8F, 0x90, 0x9F, 0xA0, 0xBF, 0xC0, 0xC1, 0xC2, 0xDF, 0xE0, 0xE1, 0xEC, 0xED, 0xEE, 0xEF, 0xF0, 0xF1, 0xF3, 0xF4, 0xF5, 0xF8, 0xFF };
	int ns = sizeof S;
	for (int i = 0; i < ns; ++i) for (int j = 0; j < ns; ++j) for (int k = 0; k < ns; ++k) {
		b[0] = S[i]; b[1] = S[j]; b[2] = S[k]; if (!conv_check(b, 3)) ++bad;
		for (int m = 0; m < ns; ++m) { b[3] = S[m]; if (!conv_check(b, 4)) ++bad; }
		}
	CHECK(bad == 0);
	}

TEST(utf32_values) {
	int4 bad[] = { 0xD800, 0xDBFF, 0xDC00, 0xDFFF, 0x110000, 0x1FFFFF, 0x200041, 0x7FFFFFFF, -1, (int4)0x80000000 };
	for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) {
		int4 a[2] = { bad[i], 0 }; int f = 0;
		Char c = u4_ToUc(a, 1, &f);
		CHECK(c && f == 1 && !strcmp(c, "\xEF\xBF\xBD"));       /* one fault, written as U+FFFD */
		if (c) freeO(c);
		}
	int4 ok[] = { 0x41, 0xE9, 0x7FF, 0x800, 0xD7FF, 0xE000, 0xFFFD, 0xFFFF, 0x10000, 0x10FFFF };
	for (unsigned i = 0; i < sizeof ok / sizeof *ok; ++i) {
		int4 a[2] = { ok[i], 0 }; int f = 0;
		Char c = u4_ToUc(a, 1, &f);
		CHECK(c && f == 0 && uc_faults(c) == 0);
		if (c) freeO(c);
		}
	}

TEST(utf16_values) {
	unsigned short lone_hi[] = { 0xD800, 0 }, lone_lo[] = { 0xDC00, 0 }, rev[] = { 0xDC00, 0xD800, 0 }, hhl[] = { 0xD800, 0xD800, 0xDC00, 0 }, ok[] = { 0xD83D, 0xDE00, 0 };
	struct { unsigned short *w; int n, faults; const char *want; } c[] = {
		{ lone_hi, 1, 1, "\xEF\xBF\xBD" }, { lone_lo, 1, 1, "\xEF\xBF\xBD" }, { rev, 2, 2, "\xEF\xBF\xBD\xEF\xBF\xBD" },
		{ hhl, 3, 1, "\xEF\xBF\xBD\xF0\x90\x80\x80" }, { ok, 2, 0, "\xF0\x9F\x98\x80" } };
	for (unsigned i = 0; i < sizeof c / sizeof *c; ++i) {
		int f = 0; Char s = u2_ToUc(c[i].w, c[i].n, &f);
		CHECK(s && f == c[i].faults); CHECK_STR(s, c[i].want);
		if (s) freeO(s);
		}
	}

TEST(xml_numeric_entities) {
	static const char *good[] = { "&#65;", "&#x41;", "&#233;", "&#x10FFFF;", "&#1114111;", "&#x00041;" };
	static const char *bad[] = { "&#0;", "&#x0;", "&#xD800;", "&#xDFFF;", "&#55296;", "&#x110000;", "&#1114112;",
		"&#4294967361;", "&#x100000041;", "&#99999999999999999999;", "&#-65;", "&#+65;", "&#;", "&#x;", "&#X41;", "&#x4g;", "&#6 5;" };
	for (unsigned i = 0; i < sizeof good / sizeof *good; ++i) { char x[128]; snprintf(x, sizeof x, "<plist><array><string>%s</string></array></plist>", good[i]); CHECK(loads(x, PLIST_Apple)); }
	for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) { char x[128]; snprintf(x, sizeof x, "<plist><array><string>%s</string></array></plist>", bad[i]); CHECK(!loads(x, PLIST_Apple)); }
	}

/* An embedded NUL is carried as U+10FFFF inside the library.  So that a real U+10FFFF cannot be mistaken for a NUL,
   the JSON loader refuses it, as raw bytes or as the escape pair \\udbff\\udfff, in strings and in keys; \\u0000 keeps working. */
TEST(json_refuses_u10ffff) {
	CHECK_STR(JJ("[\"\xF4\x8F\xBF\xBF\"]", 0), "ERR");
	CHECK_STR(JJ("[\"\\udbff\\udfff\"]", 0), "ERR");
	CHECK_STR(JJ("[\"x\xF4\x8F\xBF\xBFy\"]", 0), "ERR");
	CHECK_STR(JJ("[\"\\u0000\xF4\x8F\xBF\xBF\"]", 0), "ERR");       /* a NUL escape, then the real character */
	CHECK_STR(JJ("{\"\xF4\x8F\xBF\xBF\":1}", 0), "ERR");
	CHECK_STR(JJ("{\"\\udbff\\udfff\":1}", 0), "ERR");
	CHECK_STR(JJ("[\"\xF4\x8F\xBF\xBF\"]", PLIST_Strict), "ERR");
	CHECK_STR(JJ("[\"a\\u0000b\"]", 0), "[\"a\\u0000b\"]");
	CHECK_STR(JJ("[\"\\u0000\\u0000\"]", 0), "[\"\\u0000\\u0000\"]");
	CHECK_STR(JJ("{\"k\\u0000\":1}", 0), "{\"k\\u0000\":1}");
	CHECK_STR(JJ("[\"\xF4\x8F\xBF\xBE\"]", 0), "[\"\xF4\x8F\xBF\xBE\"]");     /* U+10FFFE is fine */
	CHECK_STR(JJ("[\"\\udbff\\udffe\"]", 0), "[\"\xF4\x8F\xBF\xBE\"]");
	CHECK_STR(JJ("[\"\xF0\x9F\x98\x80\"]", 0), "[\"\xF0\x9F\x98\x80\"]");
	}

/* Known limitation, pinned so a change is noticed: XML (and binary UTF-16) still accept a real U+10FFFF.  It is the NUL marker,
   so only a save as JSON shows it as U+0000; XML and binary save it as U+10FFFF.
   If you add the same refusal there, flip these checks to expect a load error. */
TEST(known_xml_u10ffff_is_the_nul_marker) {
	cleanO Obj a = L("<plist><array><string>&#x10FFFF;</string></array></plist>", PLIST_Apple);
	CHECK(a && !strcmp(J(a), "[\"\\u0000\"]"));
	cleanO Obj b = L("<plist><array><string>\xF4\x8F\xBF\xBF</string></array></plist>", PLIST_Apple);
	CHECK(b && !strcmp(J(b), "[\"\\u0000\"]"));
	}

int main(void) {
	RUN(scanner_matches_reference);
	RUN(json_refuses_invalid_utf8);
	RUN(xml_refuses_invalid_utf8);
	RUN(converters_never_emit_invalid_text);
	RUN(utf32_values);
	RUN(utf16_values);
	RUN(xml_numeric_entities);
	RUN(json_refuses_u10ffff);
	RUN(known_xml_u10ffff_is_the_nul_marker);
	SUMMARY();
	}
