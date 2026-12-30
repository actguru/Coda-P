/* Binary plists: hand-built hostile files, writer output checks, and regressions. */
#include "test.h"

/* Build a bplist from object byte strings (offsets and refs are one byte, so the whole file must be under 256 bytes). */
typedef struct { const unsigned char *b; int n; } Ob;
static Data build(const Ob *o, int cnt, int top) {
	unsigned char buf[512]; int p = 0, off[64];
	memcpy(buf, "bplist00", 8); p = 8;
	for (int i = 0; i < cnt; ++i) { off[i] = p; memcpy(buf + p, o[i].b, o[i].n); p += o[i].n; }
	int tab = p;
	for (int i = 0; i < cnt; ++i) buf[p++] = (unsigned char)off[i];
	unsigned char tr[32] = {0}; tr[6] = 1; tr[7] = 1; tr[15] = (unsigned char)cnt; tr[23] = (unsigned char)top; tr[31] = (unsigned char)tab;
	memcpy(buf + p, tr, 32); p += 32;
	return Data_NewBlock(NULL, p, buf);
}
#define OB(...) { (const unsigned char[]){__VA_ARGS__}, sizeof((const unsigned char[]){__VA_ARGS__}) }
static Obj LB(Data d, huge fl) { return ABin_FromBlock((int)sizeO(d), d, fl); }
static const char *BJ(Ob *o, int cnt, int top) { static char b[512]; cleanO Data d = build(o, cnt, top); cleanO Obj r = LB(d, PLIST_Binary);
	if (!r) return "ERR"; snprintf(b, sizeof b, "%s", J(r)); return b; }

TEST(valid_minimal) {
	Ob a[] = { OB(0x08) };            CHECK_STR(BJ(a, 1, 0), "false");
	Ob b[] = { OB(0x09) };            CHECK_STR(BJ(b, 1, 0), "true");
	Ob c[] = { OB(0x10, 0x2A) };      CHECK_STR(BJ(c, 1, 0), "42");
	Ob d[] = { OB(0xA1, 0x01), OB(0x10, 0x07) };   CHECK_STR(BJ(d, 2, 0), "[7]");
	Ob e[] = { OB(0xD1, 0x01, 0x02), OB(0x51, 'k'), OB(0x10, 0x01) };   CHECK_STR(BJ(e, 3, 0), "{\"k\":1}");
	Ob f[] = { OB(0x00) };            CHECK_STR(BJ(f, 1, 0), "null");        /* top-level null */
	/* the same key twice: the first value stays, whatever the values are, as in Apple's loader */
	Ob g[] = { OB(0xD3, 0x01, 0x02, 0x01, 0x03, 0x04, 0x04), OB(0x51, 'a'), OB(0x51, 'b'), OB(0x10, 0x01), OB(0x10, 0x02) };   CHECK_STR(BJ(g, 5, 0), "{\"a\":1,\"b\":2}");
	Ob h[] = { OB(0xD2, 0x01, 0x02, 0x03, 0x04), OB(0x51, 'a'), OB(0x61, 0, 'a'), OB(0x00), OB(0xA1, 0x02) };                   CHECK_STR(BJ(h, 5, 0), "{\"a\":null}");
	Ob i[] = { OB(0xD3, 0x01, 0x01, 0x01, 0x02, 0x02, 0x03), OB(0x51, 'a'), OB(0xA1, 0x01), OB(0x00) };                         CHECK_STR(BJ(i, 4, 0), "{\"a\":[\"a\"]}");
	/* PLIST_Strict refuses it, but not the same key in two dictionaries */
	{ cleanO Data d = build(g, 5, 0); CHECK(!LB(d, PLIST_Strict)); CHECK(OError() && strstr(OError(), "duplicate key 'a'")); CHECK(!LB(d, PLIST_Binary | PLIST_Stricter)); OErrorSet(NULL); }
	{ cleanO Data d = build(h, 5, 0); CHECK(!LB(d, PLIST_Strict)); }
	Ob k[] = { OB(0xD2, 0x01, 0x02, 0x03, 0x03), OB(0x51, 'a'), OB(0x51, 'b'), OB(0xD1, 0x01, 0x04), OB(0x09) };
	{ cleanO Data d = build(k, 5, 0); cleanO Obj o = LB(d, PLIST_Stricter); CHECK_STR(o ? J(o) : "ERR", "{\"a\":{\"a\":true},\"b\":{\"a\":true}}"); }
	}

TEST(rejects_bad_structure) {
	Ob cyc[] = { OB(0xA1, 0x00) };                          CHECK_STR(BJ(cyc, 1, 0), "ERR");   /* an array holding itself */
	Ob cyc2[] = { OB(0xA1, 0x01), OB(0xA1, 0x00) };         CHECK_STR(BJ(cyc2, 2, 0), "ERR");
	Ob oref[] = { OB(0xA1, 0x05) };                          CHECK_STR(BJ(oref, 1, 0), "ERR");   /* reference out of range */
	Ob top[] = { OB(0x08) };                                 CHECK_STR(BJ(top, 1, 3), "ERR");    /* top object out of range */
	Ob big[] = { OB(0xAF, 0x13, 0xFF, 0xFF, 0xFF, 0xFF) };   CHECK_STR(BJ(big, 1, 0), "ERR");    /* array count far past the file */
	Ob str[] = { OB(0x5F, 0x13, 0x10, 0x00, 0x00, 0x00) };   CHECK_STR(BJ(str, 1, 0), "ERR");    /* string longer than the file */
	Ob dat[] = { OB(0x4F, 0x13, 0x10, 0x00, 0x00, 0x00) };   CHECK_STR(BJ(dat, 1, 0), "ERR");
	Ob mark[] = { OB(0xE0) };                                CHECK_STR(BJ(mark, 1, 0), "ERR");   /* undefined marker */
	Ob trunc[] = { OB(0x23, 0x01) };                         CHECK_STR(BJ(trunc, 1, 0), "ERR");  /* real needs 8 bytes */
	}

TEST(dict_keys_must_be_strings) {                                /* object 0 loads the container (object 1) first, then the dictionary uses it as a key */
	Ob arr[] = { OB(0xA2, 0x01, 0x02), OB(0xA1, 0x03), OB(0xD1, 0x01, 0x03), OB(0x09) };                          CHECK_STR(BJ(arr, 4, 0), "ERR");
	Ob set[] = { OB(0xA2, 0x01, 0x02), OB(0xC1, 0x03), OB(0xD1, 0x01, 0x03), OB(0x09) };                          CHECK_STR(BJ(set, 4, 0), "ERR");
	Ob dic[] = { OB(0xA2, 0x01, 0x02), OB(0xD1, 0x04, 0x03), OB(0xD1, 0x01, 0x03), OB(0x09), OB(0x51, 'k') };     CHECK_STR(BJ(dic, 5, 0), "ERR");
	Ob fst[] = { OB(0xD1, 0x01, 0x02), OB(0xA1, 0x02), OB(0x09) };                                                CHECK_STR(BJ(fst, 3, 0), "ERR");   /* not loaded before */
	Ob num[] = { OB(0xD1, 0x01, 0x01), OB(0x10, 0x07) };                                                          CHECK_STR(BJ(num, 2, 0), "ERR");
	Ob shr[] = { OB(0xA3, 0x01, 0x01, 0x02), OB(0xA1, 0x03), OB(0xD1, 0x04, 0x01), OB(0x09), OB(0x51, 'k') };     CHECK_STR(BJ(shr, 5, 0), "[[true],[true],{\"k\":[true]}]");   /* sharing as a value is fine */
	}

TEST(strings_must_be_text) {                                     /* a NUL used to cut the string short, so two keys could become one */
	Ob nul[] = { OB(0x53, 'a', 0, 'x') };                    CHECK_STR(BJ(nul, 1, 0), "ERR");
	Ob end[] = { OB(0xA5, 0x01, 0x02, 0x03, 0x04, 0x05), OB(0x52, 'a', 0), OB(0x53, 'b', 0, 0), OB(0x62, 0, 'c', 0, 0), OB(0x51, 0), OB(0x61, 0, 0) };
	CHECK_STR(BJ(end, 6, 0), "[\"a\",\"b\",\"c\",\"\",\"\"]");       /* at the end it is dropped, as before */
	Ob ken[] = { OB(0xD1, 0x01, 0x02), OB(0x52, 'k', 0), OB(0x09) };                                          CHECK_STR(BJ(ken, 3, 0), "{\"k\":true}");
	Ob mid[] = { OB(0x54, 'a', 0, 'x', 0) };                 CHECK_STR(BJ(mid, 1, 0), "ERR");
	Ob n16[] = { OB(0x63, 0, 'a', 0, 0, 0, 'x') };           CHECK_STR(BJ(n16, 1, 0), "ERR");
	Ob key[] = { OB(0xD2, 0x01, 0x02, 0x03, 0x03), OB(0x53, 'a', 0, 'x'), OB(0x53, 'a', 0, 'y'), OB(0x09) };   CHECK_STR(BJ(key, 4, 0), "ERR");
	Ob k16[] = { OB(0xD1, 0x01, 0x02), OB(0x63, 0, 'a', 0, 0, 0, 'x'), OB(0x09) };                            CHECK_STR(BJ(k16, 3, 0), "ERR");
	Ob bad[] = { OB(0x52, 'a', 0xE9) };                      CHECK_STR(BJ(bad, 1, 0), "ERR");   /* Latin-1 */
	Ob ovl[] = { OB(0x52, 0xC0, 0x80) };                     CHECK_STR(BJ(ovl, 1, 0), "ERR");   /* overlong NUL */
	Ob bky[] = { OB(0xD1, 0x01, 0x02), OB(0x51, 0xFF), OB(0x09) };                                            CHECK_STR(BJ(bky, 3, 0), "ERR");
	Ob utf[] = { OB(0x52, 0xC3, 0xA9) };                     CHECK_STR(BJ(utf, 1, 0), "\"\xC3\xA9\"");   /* well-formed UTF-8 is not ASCII, but does no harm */
	Ob emp[] = { OB(0xA2, 0x01, 0x02), OB(0x50), OB(0x60) }; CHECK_STR(BJ(emp, 3, 0), "[\"\",\"\"]");
	Ob u16[] = { OB(0x62, 0, 'a', 0, 0xE9) };                CHECK_STR(BJ(u16, 1, 0), "\"a\xC3\xA9\"");
	}

TEST(truncation_never_crashes) {
	cleanO Obj o = L("{\"a\":[1,2.5,\"x\",true],\"b\":{\"c\":\"\\u00e9\"}}", PLIST_Json);
	cleanO Data d = W(o, PLIST_Binary);
	CHECK(d);
	for (int n = 0; d && n < (int)sizeO(d); ++n) { cleanO Obj r = ABin_FromBlock(n, d, PLIST_Binary); CHECK(!r); }
	}

TEST(byte_flips_never_crash) {
	cleanO Obj o = L("{\"a\":[1,2.5,\"x\",true,\"\\u00e9\\ud83d\\ude00\"],\"b\":{\"c\":{\"CF$UID\":9}},\"d\":{\"CF$Date\":\"2001-01-01T00:00:00Z\"}}", PLIST_Json);
	cleanO Data d = W(o, PLIST_Binary);
	CHECK(d);
	int n = d ? (int)sizeO(d) : 0, okc = 0;
	for (int i = 0; i < n; ++i)
		for (int v = 0; v < 256; v += 51) {
			Data m = Data_NewBlock(NULL, n, d);
			((unsigned char *)m)[i] = (unsigned char)v;
			Obj r = ABin_FromBlock(n, m, PLIST_Binary);
			if (r) { ++okc; freeO(r); }
			freeO(m);
			}
	CHECK(okc > 0);                                           /* sanity: some flips still load */
	}

TEST(utf16_strings_swap_bytes) {                              /* regression: the signed-short shift in the UTF-16 writer */
	cleanO Obj o = L("[\"\\u00e9\\u4e2d\\ud83d\\ude00\\uff00\"]", PLIST_Json);
	cleanO Data d = W(o, PLIST_Binary);
	cleanO Obj r = LB(d, PLIST_Binary);
	CHECK(r && !strcmp(J(r), J(o)));
	}

TEST(binary_options) {
	char big[3000]; memset(big, 'a', sizeof big - 1); big[sizeof big - 1] = 0;
	cleanO Array a = newO(Array);
	for (int i = 0; i < 5; ++i) { Char c = Char_Value(big); Array_addObject(a, c); freeO(c); }
	cleanO Data n = W(a, PLIST_Binary | BINARY_NoComp);
	cleanO Data x = W(a, PLIST_Binary | BINARY_MaxComp);
	cleanO Data d = W(a, PLIST_Binary);
	CHECK(n && x && d);
	CHECK(n && x && sizeO(x) <= sizeO(n));                    /* repeated strings are shared when compression is allowed */
	cleanO Obj rn = LB(n, PLIST_Binary), rx = LB(x, PLIST_Binary);
	CHECK(rn && rx && !strcmp(J(rn), J(rx)));
	}

static int same_after_maxcomp(Array a, int size) {               /* 1 = written with BINARY_MaxComp it has this size, and loads as it was */
	cleanO Data d = W(a, PLIST_Binary | BINARY_MaxComp);  if (!d || sizeO(d) != size) { printf("  size %d, not %d\n", d ? (int)sizeO(d) : -1, size); return 0; }
	cleanO Array r = (Array)LB(d, PLIST_Binary);  if (!r || Array_count(r) != Array_count(a)) return 0;
	for (int i = 0; i < Array_count(a); ++i) {
		Obj x = Array_sub(a, i), y = Array_sub(r, i);
		if (!x != !y && !isa_JsonNull(x ? x : y)) return 0;
		if (x && isa_(x, Float)) { if (!y || !isa_(y, Real) || *(Real)y != *(Float)x) return 0; continue; }   /* it loads as a Real */
		if (x && y && (kindO(x) != kindO(y) || sizeO(x) != sizeO(y) || memcmp(x, y, sizeO(x)))) return 0;
		}
	return 1;
	}

TEST(maxcomp_shares_equal_values) {
	cleanO Array a = newO(Array);
	unsigned char b[300]; for (int i = 0; i < 300; ++i) b[i] = (unsigned char)i;
	for (int k = 0; k < 3; ++k) {                                /* everything three times */
		Array_takeObject(a, Real_Value(1.5));  Array_takeObject(a, Real_Value(-1.5));  Array_takeObject(a, Float_Value(1.5f));
		Array_takeObject(a, Bool_Value(1));    Array_takeObject(a, Bool_Value(0));     Array_addObject(a, NULL);
		Array_takeObject(a, Data_NewBlock(0, 32, b));  Array_takeObject(a, Data_NewBlock(0, 33, b));  Array_takeObject(a, Data_NewBlock(0, 300, b));
		b[299] ^= 1;  Array_takeObject(a, Data_NewBlock(0, 300, b));  b[299] ^= 1;
		}
	/* header; array of 30; 2 reals, 1 float, 2 booleans, null; 4 data; 11 offsets of 2 bytes; trailer */
	CHECK(same_after_maxcomp(a, 8 + 3 + 30 + 2 * 9 + 5 + 3 + (32 + 33 + 300 + 300) + (3 + 3 + 4 + 4) + 2 * 11 + 32));
	}

TEST(maxcomp_is_fast) {                                          /* 150,000 different reals took over 30 seconds without the sanitizers */
	enum { N = 150000 };
	cleanO Array a = newO(Array);
	for (int i = 0; i < N; ++i) Array_takeObject(a, Real_Value(i + 0.5));
	CHECK(same_after_maxcomp(a, 8 + 6 + 4 * N + 9 * N + 4 * (N + 1) + 32));
	}

TEST(writer_finds_every_object) {                             /* the writer finds objects by address: many of them, some in more than one place */
	enum { N = 20000 };
	cleanO Array a = newO(Array);
	cleanO Dict one = newO(Dict);  Dict_take(one, "n", Huge_Value(7));
	for (int i = 0; i < N; ++i) {
		if (i % 4 == 0) Array_addObject(a, one);                 /* the same dictionary each time */
		else if (i % 4 == 1) Array_addObject(a, NULL);
		else { char k[16]; snprintf(k, sizeof k, "k%d", i % 100);  Dict d = newO(Dict); Dict_take(d, k, Real_Value(i + 0.5)); Array_takeObject(a, d); }
		}
	cleanO Data d = W(a, PLIST_Binary), n = W(a, PLIST_Binary | BINARY_NoComp);
	CHECK(d && n);  if (!d || !n) return;
	cleanO Array r = (Array)LB(d, PLIST_Binary), rn = (Array)LB(n, PLIST_Binary);
	CHECK(r && rn && Array_count(r) == N && Array_count(rn) == N);  if (!r || !rn) return;
	cleanO Data x = W(a, PLIST_Json), y = W(r, PLIST_Json), z = W(rn, PLIST_Json);
	CHECK(x && y && z && sizeO(x) == sizeO(y) && sizeO(x) == sizeO(z) && !memcmp(x, y, sizeO(x)) && !memcmp(x, z, sizeO(x)));
	CHECK(Array_sub(r, 0) == Array_sub(r, 4) && Array_sub(r, 0) == Array_sub(r, N - 4));   /* still one dictionary */
	Array_addObject(a, a);  CHECK(!W(a, PLIST_Binary));  Array_removeLast(a);               /* fails halfway */
	}

TEST(date_edges) {
	/* real 0x33 = date; seconds since 2001 as a double */
	unsigned char nan[] = { 0x33, 0x7F, 0xF8, 0, 0, 0, 0, 0, 0 };
	unsigned char huge_[] = { 0x33, 0x43, 0xD5, 0x65, 0x64, 0x54, 0x00, 0x00, 0x00 };   /* about 1e18 seconds */
	unsigned char ok[] = { 0x33, 0, 0, 0, 0, 0, 0, 0, 0 };
	Ob a[] = { { nan, sizeof nan } };   CHECK_STR(BJ(a, 1, 0), "ERR");
	Ob b[] = { { huge_, sizeof huge_ } }; CHECK_STR(BJ(b, 1, 0), "ERR");
	Ob c[] = { { ok, sizeof ok } };     CHECK_STR(BJ(c, 1, 0), "{\"CF$Date\":\"2001-01-01T00:00:00Z\"}");
	/* a fraction is dropped, toward the earlier second on both sides of 2001 */
	static const struct { double secs; const char *want; } f[] = {
		{ 0.75, "2001-01-01T00:00:00Z" }, { 0.5, "2001-01-01T00:00:00Z" }, { 1.0, "2001-01-01T00:00:01Z" }, { -0.25, "2000-12-31T23:59:59Z" }, { -1.0, "2000-12-31T23:59:59Z" },
		{ -63145526400.0, "0000-01-01T00:00:00Z" }, { -63145526400.5, NULL }, { 252423993599.75, "9999-12-31T23:59:59Z" }, { 252423993600.0, NULL } };
	for (unsigned i = 0; i < sizeof f / sizeof *f; ++i) {
		unsigned long long bits; memcpy(&bits, &f[i].secs, 8);
		unsigned char d[9] = { 0x33 }; for (int j = 0; j < 8; ++j) d[1 + j] = (unsigned char)(bits >> (56 - 8 * j));
		char want[64]; snprintf(want, sizeof want, "{\"CF$Date\":\"%s\"}", f[i].want ? f[i].want : "");
		Ob o[] = { { d, sizeof d } };   CHECK_STR(BJ(o, 1, 0), f[i].want ? want : "ERR");
		}
	}

TEST(shared_container_amplification) {                        /* a tiny file whose DAG expands to billions of nodes must fail fast */
	/* object i is an array of two refs to object i+1: 2^N nodes when expanded */
	enum { N = 30 };
	Ob o[N + 1]; static unsigned char body[N + 1][3];
	for (int i = 0; i < N; ++i) { body[i][0] = 0xA2; body[i][1] = (unsigned char)(i + 1); body[i][2] = (unsigned char)(i + 1); o[i].b = body[i]; o[i].n = 3; }
	body[N][0] = 0x08; o[N].b = body[N]; o[N].n = 1;
	cleanO Data d = build(o, N + 1, 0);
	/* loading the shared structure is fine; writing it as XML or JSON must stop at PLIST_MAX_NODES */
	cleanO Obj r = LB(d, PLIST_Binary);
	if (r) { CHECK(!W(r, PLIST_Json)); CHECK(!W(r, PLIST_Apple)); }
	}

int main(void) {
	RUN(valid_minimal);
	RUN(rejects_bad_structure);
	RUN(dict_keys_must_be_strings);
	RUN(strings_must_be_text);
	RUN(truncation_never_crashes);
	RUN(byte_flips_never_crash);
	RUN(utf16_strings_swap_bytes);
	RUN(binary_options);
	RUN(maxcomp_shares_equal_values);
	RUN(maxcomp_is_fast);
	RUN(writer_finds_every_object);
	RUN(date_edges);
	RUN(shared_container_amplification);
	SUMMARY();
	}
