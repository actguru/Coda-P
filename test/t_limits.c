/* Size and work limits.  Each is checked at both sides of the line, so a change in either direction is noticed. */
#include "test.h"
#include <unistd.h>

TEST(constants) {
	CHECK(PLIST_MAX_NODES == (1 << 20));
	CHECK(PLIST_MAX_SHARE == 60000);
	CHECK(MAX_PLEVEL == 100);
	}

static Array ints(int n) {
	Array a = newO(Array);
	for (int i = 0; i < n; ++i) { Huge h = Huge_Value(i); Array_addObject(a, h); freeO(h); }
	return a;
	}

TEST(node_limit_on_writers) {
	cleanO Array under = ints(PLIST_MAX_NODES / 2);
	cleanO Array over = ints(PLIST_MAX_NODES + 10);
	huge fmts[] = { PLIST_Json, PLIST_Apple, PLIST_Coda_C };
	for (unsigned i = 0; i < 3; ++i) {
		cleanO Data a = W(under, fmts[i]);  CHECK(a);
		cleanO Data b = W(over, fmts[i]);   CHECK(!b);
		}
	}

TEST(output_size_limit) {                                        /* one object, and so one output, is capped at about 16 MiB */
	char *s = malloc(1 << 20); memset(s, 'x', (1 << 20) - 1); s[(1 << 20) - 1] = 0;
	cleanO Array a = newO(Array);
	for (int i = 0; i < 20; ++i) { Char c = Char_Value(s); Array_addObject(a, c); freeO(c); }
	cleanO Data j = W(a, PLIST_Json);      CHECK(!j);
	cleanO Data x = W(a, PLIST_Apple);     CHECK(!x);
	cleanO Data n = W(a, PLIST_Binary | BINARY_NoComp); CHECK(!n);
	cleanO Array b = newO(Array);
	for (int i = 0; i < 10; ++i) { Char c = Char_Value(s); Array_addObject(b, c); freeO(c); }
	cleanO Data ok = W(b, PLIST_Json);     CHECK(ok);
	free(s);
	}

TEST(file_size_limit) {
	enum { MB = 1 << 20 };
	char path[] = "/tmp/codap_big_XXXXXX";
	int fd = mkstemp(path); CHECK(fd >= 0); if (fd < 0) return; close(fd);
	FILE *f = fopen(path, "wb"); char *blk = malloc(MB); memset(blk, ' ', MB); memcpy(blk, "[1]", 3);
	for (int i = 0; i < 17; ++i) fwrite(blk, 1, MB, f);
	fclose(f);
	Obj r = Json_Load(path, 0);  CHECK(!r);                      /* files over 16 MiB are refused */
	f = fopen(path, "wb"); for (int i = 0; i < 15; ++i) fwrite(blk, 1, MB, f); fclose(f);
	Obj s = Json_Load(path, 0);  CHECK(s); if (s) freeO(s);
	free(blk); unlink(path);
	}

TEST(block_size_is_not_limited_by_the_loader) {                  /* a block is the caller's own memory: no cap here */
	enum { MB = 1 << 20 };
	char *blk = malloc(17 * MB); CHECK(blk != NULL); if (!blk) return;
	memset(blk, ' ', 17 * MB); memcpy(blk, "[1]", 3);
	Obj r = Json_FromBlock(17 * MB, blk, 0);   CHECK(r); if (r) freeO(r);
	free(blk);
	}

static Obj shared_dict(int N) {                                   /* a top array of N refs to one empty dictionary (4-byte refs) */
	static unsigned char buf[8 + 6 + 4 * 70000 + 1 + 4 * 2 + 32 + 16]; int p = 8;
	memcpy(buf, "bplist00", 8);
	int off0 = p;
	buf[p++] = 0xAF; buf[p++] = 0x12; buf[p++] = (N >> 24) & 255; buf[p++] = (N >> 16) & 255; buf[p++] = (N >> 8) & 255; buf[p++] = N & 255;
	for (int i = 0; i < N; ++i) { buf[p++] = 0; buf[p++] = 0; buf[p++] = 0; buf[p++] = 1; }
	int off1 = p; buf[p++] = 0xD0;
	int tab = p;
	int offs[2] = { off0, off1 };
	for (int o = 0; o < 2; ++o) { buf[p++] = 0; buf[p++] = 0; buf[p++] = (unsigned char)(offs[o] >> 8); buf[p++] = (unsigned char)offs[o]; }
	memset(buf + p, 0, 32); buf[p + 6] = 4; buf[p + 7] = 4; buf[p + 15] = 2; buf[p + 23] = 0;
	buf[p + 28] = (unsigned char)(tab >> 24); buf[p + 29] = (unsigned char)(tab >> 16); buf[p + 30] = (unsigned char)(tab >> 8); buf[p + 31] = (unsigned char)tab;
	p += 32;
	return ABin_FromBlock(p, buf, PLIST_Binary);
	}

TEST(shared_dictionary_limit) {                                   /* past PLIST_MAX_SHARE uses the loader may stop sharing; either way the load must succeed and be complete */
	Obj ok = shared_dict(50000);   CHECK(ok && Array_count(ok) == 50000);
	if (ok) { CHECK(Array_subInt(ok, 0) == Array_subInt(ok, 49999)); freeO(ok); }              /* all one shared object */
	Obj more = shared_dict(70000); CHECK(more && Array_count(more) == 70000);
	if (more) { CHECK(Array_subInt(more, 0) == Array_subInt(more, 1)); freeO(more); }
	}

TEST(string_and_data_lengths_near_the_limit) {
	char *s = malloc(1 << 20); memset(s, 'x', (1 << 20) - 1); s[(1 << 20) - 1] = 0;
	cleanO Array a = newO(Array);
	for (int i = 0; i < 4; ++i) { Char c = Char_Value(s); Array_addObject(a, c); freeO(c); }
	cleanO Data d = W(a, PLIST_Binary);  CHECK(d);
	cleanO Obj r = d ? ABin_FromBlock((int)sizeO(d), d, PLIST_Binary) : NULL;
	CHECK(r && Array_count(r) == 4);
	free(s);
	}

TEST(integer_range) {                                            /* sign and 64-bit magnitude: -(2^64-1) .. 2^64-1, in every format */
	const char *ok[] = { "[18446744073709551615]", "[-18446744073709551615]", "[9223372036854775808]", "[-9223372036854775809]", "[0]" };
	huge fmts[] = { PLIST_Apple, PLIST_Coda_C, PLIST_Binary, PLIST_Json };
	for (unsigned i = 0; i < 5; ++i) {
		cleanO Obj o = L(ok[i], PLIST_Json);  CHECK(o);
		for (unsigned f = 0; o && f < 4; ++f) {
			cleanO Data d = W(o, fmts[f]);  CHECK(d);
			cleanO Obj r = d ? CodaP_FromBlock((int)sizeO(d), d, 0) : NULL;  CHECK(r);
			cleanO Data j = r ? W(r, PLIST_Json) : NULL;
			CHECK(j && has(j, ok[i] + 1) );
			}
		}
	const char *bad[] = { "[18446744073709551616]", "[-18446744073709551616]", "[340282366920938463463374607431768211455]", "[123456789012345678901234567890]" };
	for (unsigned i = 0; i < 4; ++i) CHECK(!loads(bad[i], PLIST_Json));  /* refused, never rounded */
	CHECK(loads("[1e30]", PLIST_Json));                                 /* a real is fine */
	}

int main(void) {
	RUN(constants);
	RUN(integer_range);
	RUN(node_limit_on_writers);
	RUN(output_size_limit);
	RUN(file_size_limit);
	RUN(block_size_is_not_limited_by_the_loader);
	RUN(shared_dictionary_limit);
	RUN(string_and_data_lengths_near_the_limit);
	SUMMARY();
	}
