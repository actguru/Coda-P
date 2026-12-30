/* Flag rules: allowed-format sets, reserved bits, wrong format bits, chunk width, presets. */
#include "test.h"

static const char *APPLE = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
	"<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
	"<plist version=\"1.0\">\n<dict>\n\t<key>a</key>\n\t<integer>1</integer>\n</dict>\n</plist>\n";

TEST(layout) {
	CHECK(PLIST_FORMATS == 0xFFFF);
	CHECK(PLIST_Coda_C == 1 && PLIST_Apple == 2 && PLIST_Binary == 4 && PLIST_Json == 8);
	CHECK(PLIST_INI == 1 << 8 && INI_Typed == 1LL << 45 && !(PLIST_FORMATS & INI_Typed));
	CHECK(YAML_AllDocs == 1LL << 46 && (PLIST_KNOWN & YAML_AllDocs));
	CHECK(NextStep_Strings == 1LL << 47 && (PLIST_KNOWN & NextStep_Strings));
	CHECK(PLIST_Stricter == (PLIST_Strict | PLIST_NoTrailing));
	CHECK(!(PLIST_KNOWN & (BIT63)));
	CHECK(PList_chunk(PList_chunk_set(300)) == 300);
	CHECK(PList_chunk(PList_chunk_set(4095)) == 4095);
	CHECK(PList_chunk(PLIST_Json | PLIST_Strict | PLIST_SortKeys | PLIST_ITUNES) == 0);
	CHECK(PList_oneFormat(PLIST_Json) && !PList_oneFormat(PLIST_Json | PLIST_Apple) && !PList_oneFormat(0));
	CHECK(PList_formats(PLIST_Json | PLIST_Strict) == PLIST_Json);
	CHECK(!PList_hasReserved(PLIST_KNOWN));
	CHECK(PList_hasReserved(1LL << 9) && PList_hasReserved(BIT63) && PList_hasReserved(1LL << 21));
	CHECK(!PList_hasReserved(PList_chunk_set(4095)));      /* the whole chunk field is legal */
	}

TEST(reserved_bits_rejected_by_loaders) {
	long long bad[] = { 1LL << 9, 1LL << 15, 1LL << 21, 1LL << 30, BIT63 };
	for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) {
		cleanO Obj a = L("{}", bad[i]);                  CHECK(!a);
		cleanO Obj b = PList_FromBlock(strlen(APPLE), (pointer)APPLE, bad[i]);   CHECK(!b);
		cleanO Obj c = Json_FromBlock(2, "{}", bad[i]);  CHECK(!c);
		cleanO Obj d = ABin_FromBlock(8, "bplist00", bad[i]);   CHECK(!d);
		}
	CHECK(OError() != NULL);
	}

TEST(reserved_bits_rejected_by_writers) {
	cleanO Obj o = L("{\"a\":1}", 0);
	long long bad[] = { 1LL << 9, BIT63 };
	for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i)
		for (long long f = PLIST_Coda_C; f <= (long long)PLIST_Json; f <<= 1) { cleanO Data d = W(o, f | bad[i]); CHECK(!d); }
	}

TEST(writers_reject_wrong_format_bits) {
	cleanO Obj o = L("{\"a\":1}", 0);
	huge combos[] = { PLIST_Apple | PLIST_Json, PLIST_Apple | PLIST_Coda_C, PLIST_Coda_C | PLIST_Binary, PLIST_Binary | PLIST_Json };
	for (unsigned i = 0; i < sizeof combos / sizeof *combos; ++i) { cleanO Data d = W(o, combos[i]); CHECK(!d); }
	cleanO FileMem fm = FileMem_Open(NULL);
	CHECK(!PList_toStream(fm, o, PLIST_ObjectStream | PLIST_Json));
	CHECK(!Json_toStream(fm, o, PLIST_ObjectStream | PLIST_Apple));
	CHECK(!ABin_toStream(fm, o, PLIST_ObjectStream | PLIST_Json));
	cleanO Data empty = FileMem_ToData(fm);
	CHECK(!empty || sizeO(empty) == 0);                  /* a rejected write puts nothing in the stream */
	}

TEST(writers_default_formats) {
	cleanO Obj o = L("{\"a\":1}", 0);
	cleanO Data j = W(o, 0);                              /* CodaP_toStream: no format bit means JSON */
	CHECK(j && ((char *)j)[0] == '{');
	cleanO Data x = W(o, PLIST_Apple);
	CHECK(has(x, "<plist"));
	cleanO Data c = W(o, PLIST_Coda_C);
	CHECK(has(c, "<codalist"));
	cleanO Data b = W(o, PLIST_Binary);
	CHECK(b && !memcmp(b, "bplist00", 8));
	}

TEST(loader_allowed_sets) {
	CHECK(loads(APPLE, 0));                                       /* none = all */
	CHECK(loads(APPLE, PLIST_Apple));
	CHECK(loads(APPLE, PLIST_Apple | PLIST_Coda_C));              /* a set of two XML dialects */
	CHECK(loads(APPLE, PLIST_Apple | PLIST_Json));                /* the set may name formats the input is not */
	CHECK(loads(APPLE, PLIST_Apple | PLIST_Binary | PLIST_Json));
	CHECK(!loads(APPLE, PLIST_Json));                             /* XML is not in the set */
	CHECK(!loads(APPLE, PLIST_Coda_C));                           /* wrong XML dialect */
	CHECK(!loads(APPLE, PLIST_Binary | PLIST_Json));
	CHECK(!loads("[1]", PLIST_Apple | PLIST_Binary));             /* JSON is not in the set */
	CHECK(loads("[1]", PLIST_Apple | PLIST_Json));
	}

TEST(format_specific_loaders_do_not_redirect) {
	cleanO Obj a = PList_FromBlock(3, "[1]", 0);           CHECK(!a);
	cleanO Obj b = Json_FromBlock(strlen(APPLE), (pointer)APPLE, 0);   CHECK(!b);
	cleanO Obj c = ABin_FromBlock(3, "[1]", 0);            CHECK(!c);
	}

/* Load a block with the sniffing loader, free the result, and report the format it was loaded as (0 if it did not load). */
static huge loaded_as(const void *block, int size) {
	Obj o = CodaP_FromBlock(size, (pointer)block, 0);
	if (!o) return 0;
	freeO(o);
	return PList_lastLoadType();
	}

TEST(last_load_type) {
	CHECK(loaded_as(APPLE, (int)strlen(APPLE)) == PLIST_Apple);
	CHECK(loaded_as("[1]", 3) == PLIST_Json);
	cleanO Obj j = L("[1]", 0);
	cleanO Data bin = W(j, PLIST_Binary);
	CHECK(loaded_as(bin, (int)sizeO(bin)) == PLIST_Binary);
	cleanO Data cc = W(j, PLIST_Coda_C);
	CHECK(loaded_as(cc, (int)sizeO(cc)) == PLIST_Coda_C);
	}

TEST(strict_does_not_imply_notrailing) {
	CHECK(!strcmp(JJ("[1] x", PLIST_Strict), "[1]"));      /* trailing text ignored */
	CHECK(!strcmp(JJ("[1] x", PLIST_NoTrailing), "ERR"));
	CHECK(!strcmp(JJ("[1] x", PLIST_Stricter), "ERR"));
	CHECK(!strcmp(JJ("[1] \n", PLIST_Stricter), "[1]"));   /* white space after is fine */
	}

TEST(chunk_width_only_from_chunk_field) {
	char big[200]; memset(big, 'A', sizeof big);
	cleanO Data d = Data_NewBlock(NULL, 150, big);
	cleanO Array a = newO(Array); Array_takeObject(a, keepO(d));
	cleanO Data x0 = W(a, PLIST_Apple);
	cleanO Data x1 = W(a, PLIST_Apple | PLIST_SortKeys | PLIST_ITUNES);   /* option bits must not change wrapping */
	CHECK(x0 && x1);
	CHECK(lines(x0) == lines(x1));
	cleanO Data x2 = W(a, PLIST_Apple | PList_chunk_set(24));
	cleanO Data x3 = W(a, PLIST_Apple | PList_chunk_set(24) | PLIST_SortKeys);
	CHECK(x2 && x3 && sizeO(x2) == sizeO(x3));
	CHECK(x2 && x0 && sizeO(x2) > sizeO(x0));              /* narrower lines give more of them */
	}

/* where each of the six keys is first written, as a string of digits: "012345" is the order of the names */
static const char *order(Data d, const char *const *names) {
	static char buf[8]; int at[6], n = d ? (int)sizeO(d) : 0;
	for (int k = 0; k < 6; ++k) {
		int len = (int)strlen(names[k]); at[k] = -1;
		for (int i = 0; i + len <= n && at[k] < 0; ++i) if (!memcmp((char *)d + i, names[k], len)) at[k] = i;
		if (at[k] < 0) return "missing";
		}
	for (int k = 0; k < 6; ++k) { int rank = 0; for (int j = 0; j < 6; ++j) rank += at[j] < at[k]; buf[rank] = '0' + k; }
	buf[6] = 0; return buf;
	}

static Data AW(Obj obj, uhuge flags) {
	cleanO FileMem fm = FileMem_Open(NULL);
	if (!CodaAny_toStream(fm, obj, PLIST_ObjectStream | flags)) return NULL;
	return FileMem_ToData(fm);
	}

static int equal(Data a, Data b) { return a && b && sizeO(a) == sizeO(b) && !memcmp(a, b, sizeO(a)); }

/* Every format keeps the order of the keys, and sorts them with PLIST_SortKeys, at every level */
TEST(key_order) {
	#pragma GCC diagnostic push
	#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
	uhuge old = PLIST_UnsortedDict;
	#pragma GCC diagnostic pop
	CHECK(old == 1ULL << 18 && PLIST_SortKeys == 1ULL << 20 && !(PLIST_ITUNES & (old | PLIST_SortKeys)));
	static const char *const names[] = {"keyZ", "keyB", "keyM", "keyY", "keyA", "keyX"};      /* the order they are added in */
	cleanO Obj o = L("{keyZ:1,keyB:2,keyM:{keyY:3,keyA:4,keyX:5}}", 0); CHECK(o); if (!o) return;
	static const uhuge fmts[] = {PLIST_Coda_C, PLIST_Apple, PLIST_Binary, PLIST_Json, PLIST_Yaml, PLIST_Toml, PLIST_NextStep, PLIST_CSource};
	for (unsigned f = 0; f < sizeof fmts / sizeof *fmts; ++f) {
		cleanO Data plain = AW(o, fmts[f]), sorted = AW(o, fmts[f] | PLIST_SortKeys);
		cleanO Data was = AW(o, fmts[f] | old), both = AW(o, fmts[f] | old | PLIST_SortKeys);
		CHECK(plain && sorted && !equal(plain, sorted));
		CHECK(equal(plain, was));                           /* PLIST_UnsortedDict does nothing */
		CHECK(equal(sorted, both));
		if (fmts[f] != PLIST_Binary && fmts[f] != PLIST_CSource) {      /* these two do not write the keys top down */
			CHECK_STR(order(plain, names), "012345");
			CHECK_STR(order(sorted, names), fmts[f] == PLIST_Toml ? "102453" : "124530");      /* B, M { A, X, Y }, Z; TOML has the table M last */
			}
		if (fmts[f] == PLIST_CSource) continue;             /* cannot be loaded; t_csource.c compiles it */
		cleanO Obj p = plain ? CodaAny_FromBlock((int)sizeO(plain), plain, 0) : NULL, s = sorted ? CodaAny_FromBlock((int)sizeO(sorted), sorted, 0) : NULL;
		cleanO Data pj = p ? W(p, PLIST_Json) : NULL, sj = s ? W(s, PLIST_Json) : NULL;
		CHECK_STR(order(pj, names), "012345");
		CHECK_STR(order(sj, names), fmts[f] == PLIST_Toml ? "102453" : "124530");
		}
	/* a new value for a key leaves the key where it is, and a new key goes last */
	Dict_take((Dictionary)o, "keyZ", Huge_Value(6)); Dict_take((Dictionary)o, "keyC", Huge_Value(7));
	CHECK_STR(J(o), "{\"keyZ\":6,\"keyB\":2,\"keyM\":{\"keyY\":3,\"keyA\":4,\"keyX\":5},\"keyC\":7}");
	}

int main(void) {
	RUN(key_order);
	RUN(layout);
	RUN(reserved_bits_rejected_by_loaders);
	RUN(reserved_bits_rejected_by_writers);
	RUN(writers_reject_wrong_format_bits);
	RUN(writers_default_formats);
	RUN(loader_allowed_sets);
	RUN(format_specific_loaders_do_not_redirect);
	RUN(last_load_type);
	RUN(strict_does_not_imply_notrailing);
	RUN(chunk_width_only_from_chunk_field);
	SUMMARY();
	}
