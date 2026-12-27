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

TEST(small_plist_with_huge_output) {                             /* 30,000 uses of one 1 MB string: 30 GB as text.  It must stop at 16 MiB, not build it all */
	char path[300]; if (!t_temp(path, sizeof path)) return;
	char *s = malloc(1 << 20); memset(s, 'x', (1 << 20) - 1); s[(1 << 20) - 1] = 0;
	cleanO Char c = Char_Value(s);  free(s);
	cleanO Array a = newO(Array);
	for (int i = 0; i < 30000; ++i) Array_addObject(a, c);
	uhuge fmts[] = { PLIST_Apple, PLIST_Coda_C, PLIST_Json, PLIST_Yaml, PLIST_Toml, PLIST_NextStep, PLIST_CSource, PLIST_Binary | BINARY_NoComp };
	cleanO Dictionary d = newO(Dictionary);  Dict_set(d, "a", a);   /* TOML needs a table at the top */
	for (int f = 0; f < 8; ++f) {
		OErrorSet(NULL);
		CHECK(!CodaAny_save(path, d, fmts[f]));
		CHECK(OError() && strstr(OError(), "over the limit"));
		cleanO FileMem fm = FileMem_Open(NULL);  OErrorSet(NULL);
		CHECK(!CodaAny_toStream(fm, d, fmts[f] | PLIST_ObjectStream));
		CHECK(OError() && strstr(OError(), "over the limit"));
		CHECK(obj_(oTell, fm) <= 0xFFFFFF);
		cleanO Data t = FileMem_ToData(fm);  CHECK(!t);          /* what was written before the error is not the plist */
		}
	unlink(path);
	}

TEST(file_size_limit) {
	enum { MB = 1 << 20 };
	char path[300]; if (!t_temp(path, sizeof path)) return;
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

static Data chain(int levels, int refs, const void *leaf, int size) {  /* arrays of refs references to the next array (1-byte refs, 4-byte offsets); the last one refers to the leaf */
	int total = 8 + levels * (6 + refs) + size + 4 * (levels + 1) + 32, p = 8, off[100];
	Data d = newOC(Data, total); unsigned char *b = (unsigned char *)d; memset(b, 0, total); memcpy(b, "bplist00", 8);
	for (int i = 0; i < levels; ++i) {
		off[i] = p; b[p++] = 0xAF; b[p++] = 0x12; for (int s = 24; s >= 0; s -= 8) b[p++] = (unsigned char)(refs >> s);
		memset(b + p, i + 1, refs); p += refs;
		}
	off[levels] = p; memcpy(b + p, leaf, size); p += size;
	int tab = p;
	for (int i = 0; i <= levels; ++i) for (int s = 24; s >= 0; s -= 8) b[p++] = (unsigned char)(off[i] >> s);
	b[p + 6] = 4; b[p + 7] = 1; b[p + 15] = (unsigned char)(levels + 1);
	for (int k = 0; k < 4; ++k) b[p + 28 + k] = (unsigned char)(tab >> (24 - 8 * k));
	return d;
	}

static int refused_for(Data d, const char *why) {                 /* the load fails, and the message says why */
	Obj r = ABin_FromBlock((int)sizeO(d), d, PLIST_Binary); if (r) { freeO(r); return 0; }
	return OError() && strstr(OError(), why) != NULL;
	}

TEST(binary_loader_node_limit) {                                 /* the top array is a node too */
	cleanO Data under = chain(1, PLIST_MAX_NODES - 1, "\x09", 1);
	cleanO Obj r = ABin_FromBlock((int)sizeO(under), under, PLIST_Binary);  CHECK(r && Array_count(r) == PLIST_MAX_NODES - 1);
	cleanO Data over = chain(1, PLIST_MAX_NODES, "\x09", 1);      CHECK(refused_for(over, "nodes"));
	cleanO Data copies = chain(9, 120000, "\x09", 1);             CHECK(refused_for(copies, "nodes"));  /* 1 MB; each level doubles the copies */
	}

static char *repeated(const char *head, const char *item, int n, const char *tail) {   /* head, item n times, tail */
	size_t h = strlen(head), m = strlen(item), t = strlen(tail);
	char *d = malloc(h + m * n + t + 1), *p = d;
	memcpy(p, head, h); p += h;
	for (int i = 0; i < n; ++i, p += m) memcpy(p, item, m);
	strcpy(p, tail);
	return d;
	}

static int count_loaded(const void *d, size_t size, const char *why) {   /* items in the top array, or -1 if refused with this message */
	OErrorSet(NULL);
	cleanO Obj r = CodaP_FromBlock((int)size, (pointer)d, 0);
	if (r) return Array_count(r);
	return OError() && strstr(OError(), why) ? -1 : -2;
	}

TEST(text_loader_node_limit) {                                   /* JSON and XML: the top array is a node too, and so is every value in a dictionary */
	enum { MAX = PLIST_MAX_NODES };
	static const char *xml = "<plist><array>", *end = "</array></plist>";
	static const struct { int xml; const char *item; int nodes; } v[] = {
		{ 0, "1,", 1 }, { 0, "[],", 1 }, { 0, "{a:1},", 2 }, { 1, "<true/>", 1 }, { 1, "<dict><key>a</key><true/></dict>", 2 },
		{ 0, "{CF$UID:1},", 1 }, { 1, "<dict><key>CF$Null</key><true/></dict>", 1 } };   /* one value written as a dictionary counts once, as when it is saved */
	for (unsigned i = 0; i < sizeof(v)/sizeof(*v); ++i) {
		int n = (MAX - 1) / v[i].nodes;
		const char *head = v[i].xml ? xml : "[", *tail = v[i].xml ? end : "]";
		char *under = repeated(head, v[i].item, n, tail);      CHECK(count_loaded(under, strlen(under), "") == n);            free(under);
		char *over = repeated(head, v[i].item, n + 1, tail);   CHECK(count_loaded(over, strlen(over), "nodes") == -1);       free(over);
		}
	char *commas = repeated("[", ",", 3 * MAX, "1]");          CHECK(count_loaded(commas, strlen(commas), "") == 1);  free(commas);   /* only values count */
	}

TEST(largest_plist_that_saves_also_loads) {
	static const struct { bool uid; uhuge fmt; } v[] = { { 0, PLIST_Json }, { 0, PLIST_Apple }, { 0, PLIST_Coda_C }, { 1, PLIST_Json } };
	enum { N = PLIST_MAX_NODES - 1 };                              /* and the array itself.  A million UIDs are over 16 MiB as XML */
	for (int k = 0; k < 4; ++k) {
		cleanO Array a = newO(Array);
		while (Array_count(a) < N) {                             /* a new value every 50,000 items keeps its reference count low */
			cleanO Obj o = v[k].uid ? (Obj)HugeUID_Value(1) : (Obj)Bool_Value(1);
			for (int i = 0; i < 50000 && Array_count(a) < N; ++i) Array_addObject(a, o);
			}
		cleanO Data d = W(a, v[k].fmt);  CHECK(d);
		CHECK(d && count_loaded(d, sizeO(d), "") == N);
		}
	}

TEST(binary_loader_text_limit) {                                 /* one string or data object, referred to many times, is copied each time */
	enum { N = 1000000 };
	unsigned char *leaf = malloc(N + 6); memset(leaf, 'x', N + 6);
	leaf[1] = 0x12; leaf[2] = 0; leaf[3] = (unsigned char)(N >> 16); leaf[4] = (unsigned char)(N >> 8); leaf[5] = (unsigned char)N;
	leaf[0] = 0x5F; cleanO Data s = chain(1, 1000, leaf, N + 6);   CHECK(refused_for(s, "strings and data"));
	leaf[0] = 0x4F; cleanO Data d = chain(1, 1000, leaf, N + 6);   CHECK(refused_for(d, "strings and data"));
	leaf[2] = 0; leaf[3] = (unsigned char)((N / 2) >> 16); leaf[4] = (unsigned char)((N / 2) >> 8); leaf[5] = (unsigned char)(N / 2);
	leaf[0] = 0x6F; cleanO Data u = chain(1, 1000, leaf, N + 6);   CHECK(refused_for(u, "strings and data"));
	leaf[0] = 0x4F; cleanO Data ok = chain(1, 100, leaf, N + 6);
	cleanO Obj r = ABin_FromBlock((int)sizeO(ok), ok, PLIST_Binary);  CHECK(r && Array_count(r) == 100);
	free(leaf);
	}

TEST(binary_writer_node_limit) {                                 /* never write a file that the loader refuses */
	cleanO Array a = newO(Array);
	for (int i = 0; i < PLIST_MAX_NODES - 1; ++i) Array_addObject(a, NULL);
	{ cleanO Data d = W(a, PLIST_Binary); CHECK(d); cleanO Obj r = d ? ABin_FromBlock((int)sizeO(d), d, PLIST_Binary) : NULL; CHECK(r); }
	Array_addObject(a, NULL);
	{ cleanO Data d = W(a, PLIST_Binary); CHECK(!d); }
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

static Char filled(int n, int cc) { Char s = newOC(Char, n + 1); memset(s, cc, n); s[n] = 0; return s; }

TEST(dictionary_with_too_many_keys) {                            /* the list of keys does not fit in one object: an error, not an exit */
	cleanO Dictionary d = newO(Dictionary); char key[16];
	for (int b = 0; b < 210; ++b) {                              /* a new value every 10,000 keys, so its reference count stays far below 65,535 */
		cleanO Obj v = Bool_Value(1);
		for (int i = 0; i < 10000; ++i) { snprintf(key, sizeof key, "%d", b * 10000 + i); Dictionary_setKey(d, key, v); }
		}
	huge fmts[] = { PLIST_Apple, PLIST_Json };                   /* binary is refused too, but takes 15 seconds to get there */
	for (int f = 0; f < 2; ++f) { OErrorSet(NULL); cleanO Data out = W(d, fmts[f]); CHECK(!out); CHECK(OError() != NULL); }
	}

TEST(json_string_escapes_near_the_limit) {                       /* an escape can make a string 6 times longer: too long is an error, not an exit */
	huge json = PLIST_Json;
	cleanO Char ctl = filled(2800000, 1);    { cleanO Data d = W(ctl, json); CHECK(!d); CHECK(OError() && strstr(OError(), "limit")); }
	cleanO Char quo = filled(9000000, '"');  { cleanO Data d = W(quo, json); CHECK(!d); }
	cleanO Char sla = filled(9000000, '/');  { cleanO Data d = W(sla, json); CHECK(!d); }
	{ cleanO Data d = W(sla, json | JSON_NoEscapeSlash); CHECK(d && sizeO(d) == 9000002); }           /* nothing is escaped, so it fits */
	cleanO Char nls = filled(3000000, '\n'); { cleanO Data d = W(nls, json); CHECK(d && sizeO(d) == 6000002); }
	}

TEST(json_long_strings_with_escapes_round_trip) {                /* 8188 is where the writer changes from its own buffer to an allocated one */
	const char *ends[] = { "\001", "\n", "/", "\\", "\"", "</", "\001\002", "x" };
	huge opts[] = { 0, JSON_NoEscapeSlash, JSON_HTML, JSON5_NoEscLF, JSON_HTML | JSON_NoEscapeSlash };
	for (int n = 8170; n < 8200; ++n) for (unsigned e = 0; e < 8; ++e) for (unsigned o = 0; o < 5; ++o) {
		cleanO Char s = filled(n + 2, 0); memset(s, 'a', n); strcpy(s + n, ends[e]);
		cleanO Data d = W(s, PLIST_Json | opts[o]);
		cleanO Obj r = d ? Json_FromBlock((int)sizeO(d), d, 0) : NULL;
		CHECK(r && !strcmp((char *)r, (char *)s));
		}
	}

/* 1 = a dictionary with two long keys, the second one inside the first, is the same after a save and a load */
static int long_keys(int n, char ch, uhuge fmt) {
	char *k = malloc(n + 2); memset(k, ch, n); k[n] = 'a'; k[n + 1] = 0;
	cleanO Dictionary d = newO(Dictionary), in = newO(Dictionary);
	Dictionary_takeKey(in, k, Char_Value("in")); Dict_set(d, k, in);
	k[n] = 'b'; Dictionary_takeKey(d, k, Char_Value("b"));
	int ok = 0;
	cleanO FileMem fm = FileMem_Open(NULL);
	if (CodaAny_toStream(fm, d, PLIST_ObjectStream | fmt)) {
		cleanO Data t = FileMem_ToData(fm); cleanO Obj o = CodaAny_FromBlock((int)sizeO(t), t, fmt);
		if (o && isa_(o, Dictionary) && Dictionary_count((Dictionary)o) == 2) {
			Obj b = Dictionary_subKey(o, k); k[n] = 'a'; Obj a = Dictionary_subKey(o, k);
			Obj v = a && isa_(a, Dictionary) ? Dictionary_subKey(a, k) : NULL;
			ok = b && v && !strcmp((char *)b, "b") && !strcmp((char *)v, "in");
			}
		}
	free(k); return ok;
	}

TEST(long_keys_round_trip) {                                     /* a key may be as long as any other string */
	static const uhuge fmts[] = { PLIST_Apple, PLIST_Coda_C, PLIST_Binary, PLIST_Json, PLIST_Yaml, PLIST_Toml, PLIST_NextStep };
	static const int len[] = { 1, 817, 818, 819, 1636, 1637, 1638, 4094, 4095, 4096, 4097, 8184, 8185, 8186, 8187, 8188, 8189, 8192, 9000, 300000 };
	static const char ch[] = { 'k', '&', '"', '\n' };
	for (int f = 0; f < 7; ++f) for (int j = 0; j < 20; ++j) for (int c = 0; c < 4; ++c) {
		int ok = long_keys(len[j], ch[c], fmts[f]); CHECK(ok);
		if (!ok) printf("  format 0x%llx, %d of character %d: %s\n", (unsigned long long)fmts[f], len[j], ch[c], OError() ? (char *)OError() : "");
		}
	}

TEST(long_keywords_round_trip) {                                 /* <keyword> and named arrays, Coda-C XML only */
	static const int len[] = { 819, 1638, 4096, 4097, 8186, 8187, 100000 };
	for (int j = 0; j < 7; ++j) {
		char *k = malloc(len[j] + 1); memset(k, j & 1 ? '&' : 'k', len[j]); k[len[j]] = 0;
		cleanO Keyword w = Keyword_Value(k, 0); w->item = Char_Value("v");
		cleanO Data t = W(w, PLIST_Coda_C); CHECK(t);
		cleanO Obj o = t ? CodaP_FromBlock((int)sizeO(t), t, PLIST_Coda_C) : NULL;
		CHECK(o && isa_(o, Keyword) && !strcmp(((Keyword)o)->word, k) && !strcmp((char *)((Keyword)o)->item, "v"));
		free(k);
		}
	}

TEST(key_too_long_is_an_error) {                                 /* 3.4 million & are 17 MB as XML */
	enum { N = 3400000 };
	char *k = malloc(N + 1); memset(k, '&', N); k[N] = 0;
	cleanO Dictionary d = newO(Dictionary); Dictionary_takeKey(d, k, Char_Value("v"));
	cleanO Data x = W(d, PLIST_Apple); CHECK(!x); CHECK(OError() != NULL);
	memset(k, 1, N); cleanO Dictionary e = newO(Dictionary); Dictionary_takeKey(e, k, Char_Value("v"));
	cleanO Data j = W(e, PLIST_Json); CHECK(!j);
	free(k);
	}

TEST(wide_integers) {                                            /* 128-bit integers of a binary plist, saved as text and loaded again */
	static const struct { uhuge hi, lo; const char *text; } v[] = {
		{ 0, ~0ULL, "18446744073709551615" }, { ~0ULL, 1, "-18446744073709551615" },
		{ ~0ULL, 0, "0xFFFFFFFFFFFFFFFF0000000000000000" }, { 1, 0, "0x10000000000000000" },   /* -2^64 was written as -0 */
		{ ~0ULL-1, ~0ULL, "0xFFFFFFFFFFFFFFFEFFFFFFFFFFFFFFFF" },
		{ ~0ULL>>1, ~0ULL, "0x7FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF" }, { 1ULL<<63, 0, "0x80000000000000000000000000000000" } };
	huge fmts[] = { PLIST_Apple, PLIST_Coda_C, PLIST_Binary, PLIST_Json, PLIST_Yaml };
	for (unsigned i = 0; i < sizeof(v)/sizeof(*v); ++i) {
		unsigned char b[61] = "bplist00\xA1\x0A\x14";                /* [ integer ] */
		for (int j = 0; j < 8; ++j) { b[11+j] = (unsigned char)(v[i].hi >> (56-8*j)); b[19+j] = (unsigned char)(v[i].lo >> (56-8*j)); }
		b[9] = 1; b[27] = 8; b[28] = 10;                             /* offsets of the two objects */
		b[29+6] = 1; b[29+7] = 1; b[29+15] = 2; b[29+31] = 27;       /* trailer */
		cleanO Array o = (Array)CodaP_FromBlock(61, b, PLIST_Binary);  CHECK(o);
		Huge h = o ? (Huge)Array_sub(o, 0) : NULL;
		CHECK(h && Huge_count(h) == 2 && (uhuge)h[0] == v[i].lo && (uhuge)h[1] == v[i].hi);
		for (unsigned f = 0; h && f < sizeof(fmts)/sizeof(*fmts); ++f) {
			cleanO FileMem m = FileMem_Open(NULL);  CHECK(CodaAny_toStream(m, o, fmts[f] | PLIST_ObjectStream));
			cleanO Data d = FileMem_ToData(m);  CHECK(d);
			if (d && fmts[f] != PLIST_Binary) CHECK(has(d, v[i].text));
			cleanO Array r = d ? (Array)CodaAny_FromBlock((int)sizeO(d), d, fmts[f]) : NULL;  CHECK(r);
			Huge g = r ? (Huge)Array_sub(r, 0) : NULL;
			CHECK(g && Huge_count(g) == 2 && g[0] == h[0] && g[1] == h[1]);
			}
		}
	}

static Obj nested(int n, int dict, Obj inner) {                  /* n containers inside each other, around inner (or nothing) */
	for (int i = 0; i < n; ++i) {
		Obj o = dict ? (Obj)newO(Dictionary) : (Obj)newO(Array);
		if (inner) { if (dict) Dictionary_takeKey(o, "k", inner); else Array_takeObject(o, inner); }
		inner = o;
		}
	return inner;
	}

TEST(depth_that_saves_also_loads) {                              /* the writer and the loader of each format stop at the same depth */
	static const uhuge fmts[] = { PLIST_Apple, PLIST_Coda_C, PLIST_Binary, PLIST_Json, PLIST_Yaml, PLIST_Toml, PLIST_NextStep };
	for (int f = 0; f < 7; ++f) for (int dict = fmts[f] == PLIST_Toml; dict < 2; ++dict) for (int leaf = 0; leaf < 2; ++leaf) for (int n = 95; n < 105; ++n) {
		cleanO Obj o = nested(n, dict, leaf ? Char_Value("x") : NULL);
		cleanO FileMem fm = FileMem_Open(NULL);
		int saved = CodaAny_toStream(fm, o, fmts[f] | PLIST_ObjectStream) != NULL;
		CHECK(saved == (n + leaf <= MAX_PLEVEL));
		if (!saved) continue;
		cleanO Data d = FileMem_ToData(fm);
		cleanO Obj r = CodaAny_FromBlock((int)sizeO(d), d, fmts[f]);  CHECK(r);
		}
	for (int n = 99; n < 102; ++n) {                             /* text one level too deep, not made by a writer */
		char t[256]; memset(t, '[', n); memset(t + n, ']', n); t[2 * n] = 0;
		CHECK(loads(t, PLIST_Json) == (n <= MAX_PLEVEL));
		}
	}

TEST(smallest_integer) {                                         /* -2^63 fits in 64 bits, so it is one word in every format */
	static const struct { const char *text; uhuge fmt; } v[] = {
		{ "[-9223372036854775808]", PLIST_Json }, { "[-0x8000000000000000]", PLIST_Json }, { "[-9223372036854775808]", PLIST_Yaml },
		{ "<plist><array><integer>-9223372036854775808</integer></array></plist>", PLIST_Apple } };
	for (int i = 0; i < 4; ++i) {
		cleanO Array a = (Array)CodaAny_FromBlock((int)strlen(v[i].text), (pointer)v[i].text, v[i].fmt);  CHECK(a);
		Huge h = a ? (Huge)Array_sub(a, 0) : NULL;
		CHECK(h && Huge_count(h) == 1 && *h == BIT63);
		cleanO Data d = a ? W(a, PLIST_Binary) : NULL;  CHECK(has(d, "\x13\x80"));          /* an 8-byte integer */
		cleanO Array b = d ? (Array)CodaP_FromBlock((int)sizeO(d), d, 0) : NULL;
		CHECK(b && Huge_count((Huge)Array_sub(b, 0)) == 1 && *(Huge)Array_sub(b, 0) == BIT63);
		}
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
	RUN(wide_integers);
	RUN(depth_that_saves_also_loads);
	RUN(smallest_integer);
	RUN(integer_range);
	RUN(node_limit_on_writers);
	RUN(output_size_limit);
	RUN(small_plist_with_huge_output);
	RUN(file_size_limit);
	RUN(block_size_is_not_limited_by_the_loader);
	RUN(shared_dictionary_limit);
	RUN(binary_loader_node_limit);
	RUN(text_loader_node_limit);
	RUN(largest_plist_that_saves_also_loads);
	RUN(binary_loader_text_limit);
	RUN(binary_writer_node_limit);
	RUN(string_and_data_lengths_near_the_limit);
	RUN(dictionary_with_too_many_keys);
	RUN(json_string_escapes_near_the_limit);
	RUN(json_long_strings_with_escapes_round_trip);
	RUN(long_keys_round_trip);
	RUN(long_keywords_round_trip);
	RUN(key_too_long_is_an_error);
	SUMMARY();
	}
