/* Base64, FileMem, files on disk, Array_ToData, errors, failed writes, Char_Split, numbers and the locale, and the top-level null regression. */
#include "test.h"
#include <unistd.h>
#include <locale.h>
#include <pthread.h>
#include <stdatomic.h>

TEST(base64_encode) {
	char out[32];
	CHECK(Data_base64encode(out, sizeof out, "", 0, 1) == 0);
	CHECK(Data_base64encode(out, sizeof out, "f", 1, 1) == 4 && !memcmp(out, "Zg==", 4));
	CHECK(Data_base64encode(out, sizeof out, "fo", 2, 1) == 4 && !memcmp(out, "Zm8=", 4));
	CHECK(Data_base64encode(out, sizeof out, "foo", 3, 1) == 4 && !memcmp(out, "Zm9v", 4));
	CHECK(Data_base64encode(out, sizeof out, "f", 1, 0) == 2 && !memcmp(out, "Zg", 2));       /* no padding asked for */
	CHECK(Data_base64encode(out, 3, "foo", 3, 1) == -2);                                       /* buffer too small */
	CHECK(Data_base64encode(out, 4, "foo", 3, 1) == 4);                                        /* exact fit, no NUL written */
	}

TEST(base64_decode) {
	char out[32];
	CHECK(Data_base64decode(out, sizeof out, "Zm9v", 4) == 3 && !memcmp(out, "foo", 3));
	CHECK(Data_base64decode(out, sizeof out, "Zm8=", 4) == 2 && !memcmp(out, "fo", 2));
	CHECK(Data_base64decode(out, sizeof out, "Zg==", 4) == 1 && out[0] == 'f');
	CHECK(Data_base64decode(out, sizeof out, "Zg", 2) == 1 && out[0] == 'f');                   /* padding is optional */
	CHECK(Data_base64decode(out, sizeof out, "Zm 9v\n", 6) == 3 && !memcmp(out, "foo", 3));    /* other characters are skipped */
	CHECK(Data_base64decode(out, sizeof out, "", 0) == 0);
	CHECK(Data_base64decode(out, 2, "Zm9v", 4) == -2);                                         /* output buffer too small */
	}

TEST(base64_roundtrip_all_lengths) {
	unsigned char src[300]; char enc[500], dec[300];
	for (int i = 0; i < 300; ++i) src[i] = (unsigned char)(i * 37 + 11);
	for (int n = 0; n <= 300; ++n) {
		int e = Data_base64encode(enc, sizeof enc, (char *)src, n, 1);
		CHECK(e == 4 * ((n + 2) / 3));
		int d = Data_base64decode(dec, sizeof dec, enc, e);
		CHECK(d == n && !memcmp(dec, src, n));
		}
	}

TEST(filemem) {
	cleanO FileMem fm = FileMem_Open(NULL);
	cleanO Data empty = FileMem_ToData(fm);
	CHECK(!empty || sizeO(empty) == 0);
	cleanO Obj o = L("[1,2,3]", PLIST_Json);
	CHECK(Json_toStream(fm, o, PLIST_ObjectStream | PLIST_Json));
	CHECK(Json_toStream(fm, o, PLIST_ObjectStream | PLIST_Json));                  /* appends */
	cleanO Data d = FileMem_ToData(fm);
	CHECK(d && sizeO(d) >= 14);
	}

TEST(failed_writes_are_reported) {                               /* a file opened for reading refuses every write; /dev/full (Linux) is a full disk */
	char path[] = "/tmp/codap_ro_XXXXXX";
	int fd = mkstemp(path); CHECK(fd >= 0); if (fd < 0) return; close(fd);
	const char *names[] = { path, "/dev/full" }, *modes[] = { "rb", "wb" };
	cleanO Obj o = L("{\"a\":[1,2,{\"CF$Data\":\"QUJD\"}]}", PLIST_Json);  CHECK(o);
	huge fmts[] = { PLIST_Apple, PLIST_Coda_C, PLIST_Binary, PLIST_Json, PLIST_Json | JSON_Pretty | JSON5_NoEscLF | PList_chunk_set(4) };
	for (int i = 0; i < 2; ++i) for (int f = 0; f < 5; ++f) {
		FILE *os = fopen(names[i], modes[i]); if (!os) continue;
		setvbuf(os, NULL, _IONBF, 0);
		OErrorSet(NULL);
		CHECK(!CodaP_toStream(os, o, fmts[f]));  CHECK(OError() != NULL);
		fclose(os);
		}
	unlink(path);
	}

TEST(late_write_failure_is_reported) {                           /* the output starts well and then fails: a buffered stream onto a full disk */
	FILE *os = fopen("/dev/full", "wb"); if (!os) return;        /* Linux only */
	cleanO Array a = newO(Array);
	for (int i = 0; i < 20000; ++i) { Huge h = Huge_Value(i); Array_addObject(a, h); freeO(h); }
	CHECK(!Json_toStream(os, a, 0));
	CHECK(!PList_toStream(os, a, 0));
	fclose(os);
	}

TEST(array_to_data) {
	cleanO Array a = newO(Array);
	cleanO Data e = Array_ToData(a);
	CHECK(e && sizeO(e) == 0);                                /* an empty array gives an empty Data */
	Char s = Char_Value("ab"); Array_addObject(a, s); freeO(s);
	cleanO Data d = Array_ToData(a);
	CHECK(d && sizeO(d) == 3 && !memcmp(d, "ab", 3));         /* a Char counts its NUL */
	}

TEST(save_and_load_files) {
	char path[] = "/tmp/codap_test_XXXXXX";
	int fd = mkstemp(path); CHECK(fd >= 0); if (fd >= 0) close(fd);
	cleanO Obj o = L("{\"a\":[1,\"x\"],\"b\":true}", PLIST_Json);
	huge fmts[] = { PLIST_Apple, PLIST_Coda_C, PLIST_Binary, PLIST_Json };
	for (unsigned i = 0; i < 4; ++i) {
		CHECK(CodaP_save(path, o, fmts[i]));
		cleanO Obj r = CodaP_Load(path, 0);
		CHECK(r && !strcmp(J(r), J(o)));
		CHECK(PList_lastLoadType() == fmts[i]);
		cleanO Obj r2 = CodaP_Load(path, fmts[i]);
		CHECK(r2);
		cleanO Obj r3 = CodaP_Load(path, PLIST_FORMATS & ~fmts[i]);   /* every other format allowed, this one not */
		CHECK(!r3);
		}
	CHECK(PList_save(path, o, PLIST_Apple));  { Obj t = PList_Load(path, 0); CHECK(t); if (t) freeO(t); }
	CHECK(Json_save(path, o, PLIST_Json));    { Obj t = Json_Load(path, 0);  CHECK(t); if (t) freeO(t); }
	CHECK(ABin_save(path, o, PLIST_Binary));  { Obj t = ABin_Load(path, 0);  CHECK(t); if (t) freeO(t); }
	Obj x = PList_Load(path, 0); CHECK(!x);                   /* a binary file is not XML */
	Obj y = CodaP_Load("/nonexistent/dir/file.plist", 0); CHECK(!y);
	unlink(path);
	}

TEST(top_level_null_every_format) {                           /* regression: XML used to return an internal marker for a top-level null */
	huge fmts[] = { PLIST_Apple, PLIST_Coda_C, PLIST_Binary, PLIST_Json };
	cleanO Obj n = L("null", PLIST_Json);
	CHECK(n);
	for (unsigned i = 0; i < 4; ++i) {
		cleanO Data d = W(n, fmts[i]);
		CHECK(d);
		cleanO Obj r = d ? CodaP_FromBlock((int)sizeO(d), d, fmts[i]) : NULL;
		CHECK(r && !strcmp(J(r), "null"));
		}
	}

TEST(errors_are_reported) {
	OErrorSet(NULL);
	cleanO Obj bad = L("[1,", PLIST_Json);
	CHECK(!bad);
	CHECK(OError() != NULL && *(char *)OError());
	}

TEST(char_split_keeps_long_pieces) {                             /* pieces used to be cut at 4,095 characters */
	static char text[20002];
	memset(text, 'a', 10000); text[10000] = ','; memset(text + 10001, 'b', 10000); text[20001] = 0;
	cleanO Array a = Char_Split(text, ",");  CHECK(a && Array_count(a) == 2);
	if (a) CHECK(strlen(Array_sub(a, 0)) == 10000 && strlen(Array_sub(a, 1)) == 10000);
	}

Char Float_ToString(Float self);
double cs_toReal(const char *string);

TEST(numbers_do_not_follow_the_locale) {                         /* files use '.', even when printf and strtod use a comma */
	const char *names[] = { "de_DE.UTF-8", "de_DE.utf8", "de_DE", "fr_FR.UTF-8", "es_ES.UTF-8", "it_IT.UTF-8", "ps_AF.UTF-8", "ps_AF" };
	const char *json = "[3.25,-0.5,1e300,1.5e-7,42]";
	char want[80]; snprintf(want, sizeof want, "%s", JJ(json, 0));   /* what the C locale writes */
	int used = 0;
	for (unsigned i = 0; i < sizeof names / sizeof *names; ++i) {
		if (!setlocale(LC_NUMERIC, names[i])) continue;
		char half[16]; snprintf(half, sizeof half, "%.1f", 0.5); if (!strcmp(half, "0.5")) continue;
		++used;
		cleanO Obj o = L(json, PLIST_Json | PLIST_Strict);  CHECK(o); if (!o) continue;
		CHECK_STR(J(o), want);
		huge fmts[] = { PLIST_Apple, PLIST_Coda_C, PLIST_Binary };
		for (int f = 0; f < 3; ++f) {
			cleanO Data d = W(o, fmts[f]);  CHECK(d && (f == 2 || has(d, "<real>3.25")));
			cleanO Obj r = d ? CodaP_FromBlock((int)sizeO(d), d, 0) : NULL;  CHECK(r);
			if (r) CHECK_STR(J(r), want);
			}
		cleanO Float v = Float_Value(0.5f); cleanO Char f1 = Float_ToString(v);  CHECK_STR((char *)f1, "5.00000000e-01");
		CHECK(cs_toReal("3.25") == 3.25 && cs_toReal("3,25") == 3.0);
		char xml[80];
		snprintf(xml, sizeof xml, "<plist><real>3%.*s25</real></plist>", (int)strlen(half) - 2, half + 1);
		CHECK(!loads(xml, 0));                                       /* the locale's own decimal point is not accepted */
		CHECK(loads("<plist><real> 3.25 </real></plist>", 0));
		CHECK(!loads("<plist><real>3.25x</real></plist>", 0));
		CHECK(!loads("<plist><real>1.2.3</real></plist>", 0));
		CHECK(!loads("<plist><real>.</real></plist>", 0));
		CHECK(!loads("[1e999]", 0));
		}
	setlocale(LC_NUMERIC, "C");
	if (!used) printf("  note: no comma-decimal locale is installed, so the locale test was skipped\n");
	}

static atomic_int flip_stop, flips;
static void *flip_locale(void *name) {                            /* change the whole program's locale, over and over */
	while (!atomic_load(&flip_stop)) { setlocale(LC_ALL, name); setlocale(LC_ALL, "C"); atomic_fetch_add(&flips, 1); }
	return NULL;
	}

TEST(numbers_while_another_thread_changes_the_locale) {
	const char *names[] = { "de_DE.UTF-8", "de_DE.utf8", "de_DE", "fr_FR.UTF-8", "es_ES.UTF-8", "it_IT.UTF-8", "ps_AF.UTF-8" };
	const char *json = "[3.25,-0.5,1.5e-7,42]", *name = NULL;
	for (unsigned i = 0; i < sizeof names / sizeof *names && !name; ++i)
		if (setlocale(LC_ALL, names[i]) && *localeconv()->decimal_point != '.') name = names[i];
	setlocale(LC_ALL, "C");
	if (!name) { printf("  note: no comma-decimal locale is installed, so the locale thread test was skipped\n"); return; }
	char want[80]; snprintf(want, sizeof want, "%s", JJ(json, 0));
	cleanO Obj first = L(json, 0); cleanO Data wantx = W(first, PLIST_Apple);
	pthread_t t;  CHECK(!pthread_create(&t, NULL, flip_locale, (void *)name));
	while (!atomic_load(&flips)) ;
	int bad = 0;
	for (int i = 0; i < 20000; ++i) {
		cleanO Obj o = L(json, 0);  if (!o) { ++bad; continue; }
		if (strcmp(J(o), want)) ++bad;
		if (cs_toReal("3.25") != 3.25) ++bad;
		cleanO Data d = W(o, PLIST_Apple);
		if (!d || sizeO(d) != sizeO(wantx) || memcmp(d, wantx, sizeO(d))) ++bad;
		cleanO Obj r = d ? CodaP_FromBlock((int)sizeO(d), d, 0) : NULL;
		if (!r || strcmp(J(r), want)) ++bad;
		}
	atomic_store(&flip_stop, 1); pthread_join(t, NULL); setlocale(LC_ALL, "C");
	CHECK(!bad);
	}

int main(void) {
	RUN(base64_encode);
	RUN(base64_decode);
	RUN(base64_roundtrip_all_lengths);
	RUN(filemem);
	RUN(failed_writes_are_reported);
	RUN(late_write_failure_is_reported);
	RUN(array_to_data);
	RUN(save_and_load_files);
	RUN(top_level_null_every_format);
	RUN(errors_are_reported);
	RUN(char_split_keeps_long_pieces);
	RUN(numbers_do_not_follow_the_locale);
	RUN(numbers_while_another_thread_changes_the_locale);
	SUMMARY();
	}
