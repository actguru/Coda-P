/* Base64, FileMem, files on disk, Array_ToData, errors, failed writes, Char_Split, numbers and the locale, and the top-level null regression. */
#include "test.h"
#include <unistd.h>
#include <locale.h>
#include <math.h>
#include <errno.h>
#include <pthread.h>
#include <stdatomic.h>
#include <sys/stat.h>
#if _WIN32
	#include <direct.h>
	#define makeDir(path) _mkdir(path)
#else
	#define makeDir(path) mkdir(path, 0700)
#endif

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

TEST(filemem_size_limit) {                                       /* it holds as much as fits in one object, and says so when there is more */
	enum { MAX = 0xFFFFFF };
	char *s = malloc(MAX); memset(s, 'x', MAX);
	cleanO FileMem fm = FileMem_Open(NULL);
	CHECK(obj_(oWrite, fm, s, MAX - 5000) == MAX - 5000);
	CHECK(obj_(oWrite, fm, s, 5000) == 5000);  CHECK(obj_(oTell, fm) == MAX);
	{ cleanO Data d = FileMem_ToData(fm);  CHECK(d && sizeO(d) == MAX); }
	CHECK(obj_(oPutc, fm, 'x') == -1);  CHECK(OError() && strstr(OError(), "over the limit"));  CHECK(obj_(oTell, fm) == MAX);
	{ OErrorSet(NULL); cleanO Data d = FileMem_ToData(fm);  CHECK(!d);  CHECK(OError() && strstr(OError(), "over the limit")); }
	cleanO FileMem two = FileMem_Open(NULL);                     /* a write that does not fit fails, and so do the smaller ones after it */
	CHECK(obj_(oWrite, two, s, 10) == 10);  CHECK(obj_(oWrite, two, s, MAX) == -1);  CHECK(obj_(oPrintf, two, "%d", 1) == -1);
	free(s);
	}

TEST(null_block) {
	uhuge fmts[] = { 0, PLIST_Apple, PLIST_Json, PLIST_Binary };
	for (int i = 0; i < 4; ++i) for (int n = 0; n < 200; n += 100) {
		OErrorSet(NULL);  CHECK(!CodaP_FromBlock(n, NULL, fmts[i]));  CHECK(OError() != NULL);
		OErrorSet(NULL);  CHECK(!CodaAny_FromBlock(n, NULL, fmts[i]));  CHECK(OError() != NULL);
		}
	}

TEST(null_object) {                                              /* no writer takes a null pointer, and each one says why */
	uhuge fmts[] = { PLIST_Apple, PLIST_Coda_C, PLIST_Binary, PLIST_Json, PLIST_Yaml, PLIST_Toml, PLIST_NextStep, PLIST_CSource };
	for (int i = 0; i < 8; ++i) {
		cleanO FileMem fm = FileMem_Open(NULL);  OErrorSet(NULL);
		CHECK(!CodaAny_toStream(fm, NULL, fmts[i] | PLIST_ObjectStream));  CHECK_STR((char *)OError(), "Void container?");
		CHECK(obj_(oTell, fm) == 0);
		}
	}

TEST(json_errors_have_a_line_number) {
	static const char *bad[] = { "[1,\n:]", "[1,\n99999999999999999999]", "{a:\n-0x80000000000000000000000000000000}", "\nabc", "\nInfinity", "\n-Infinity", "\n:", "[\n\"\\u12\"]", "[1\n" };
	static const char *strict[] = { "[1,\n]", "[\n,1]", "[1\n2]" };
	for (int i = 0; i < 9; ++i) { OErrorSet(NULL); CHECK(!loads(bad[i], 0));               CHECK(OError() && strstr(OError(), "line 2: ")); }
	for (int i = 0; i < 3; ++i) { OErrorSet(NULL); CHECK(!loads(strict[i], PLIST_Strict)); CHECK(OError() && strstr(OError(), "line 2: ")); }
	char deep[210] = "\n"; memset(deep + 1, '[', 200); CHECK(!loads(deep, 0)); CHECK(OError() && strstr(OError(), "line 2: too many levels"));
	}

TEST(failed_writes_are_reported) {                               /* a file opened for reading refuses every write; /dev/full (Linux) is a full disk */
	char path[300]; if (!t_temp(path, sizeof path)) return;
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
	char path[300]; if (!t_temp(path, sizeof path)) return;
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

TEST(folder_names) {                                            /* a name that starts with ! would load from Coda-C XML as a Keyword */
	static const char *const dirs[][2] = { { "!coda-test", "\\!coda-test" }, { "coda-test!", "coda-test!" } };
	for (int i = 0; i < 2; ++i) {
		char *path = (char *)dirs[i][0];
		rmdir(path);  CHECK(!file_Folder(path));
		if (makeDir(path)) { CHECK(!"mkdir"); continue; }
		cleanO Array list = file_Folder(path);
		rmdir(path);
		CHECK(list && Array_count(list) == 0);  if (!list) continue;
		CHECK_STR(Array_get_name(list), dirs[i][1]);
		CHECK_STR(file_folder_name(list), path);
		cleanO Data d = W(list, PLIST_Coda_C);  CHECK(d);  if (!d) continue;
		cleanO Obj back = PList_FromBlock((int)sizeO(d), d, PLIST_Coda_C);
		CHECK(back && isa_(back, Array));
		if (back && isa_(back, Array)) CHECK_STR(file_folder_name((Array)back), path);
		}
	cleanO Array none = newO(Array);  CHECK(!file_folder_name(none));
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

/* coda-p.h declares these only with CODA_C_RAW */
double coda_strtod(const char *str, char **end);
float coda_strtof(const char *str, char **end);
int coda_snprintf(char *buf, size_t size, const char *format, ...);

TEST(number_functions) {                                         /* the same text and values on every system: Windows has its own ideas about both */
	static const struct { const char *format; double value; const char *want; } out[] = {
		{ "%.17g", 1e20, "1e+20" }, { "%.17g", 1e-7, "9.9999999999999995e-08" }, { "%.3e", 1e5, "1.000e+05" }, { "%.3g", 1e300, "1e+300" }, { "%.2E", 1e-300, "1.00E-300" }, { "%.0e", -1e9, "-1e+09" },
		{ "%.16e", INFINITY, "inf" }, { "%.8e", -INFINITY, "-inf" }, { "%.17g", NAN, "nan" }, { "%G", INFINITY, "INF" }, { "%.2f", 3.25, "3.25" } };
	static const struct { const char *text; double value; int used; } in[] = {
		{ "inf", INFINITY, 3 }, { " -INF ", -INFINITY, 5 }, { "+Infinity", INFINITY, 9 }, { "infinite", INFINITY, 3 }, { "1.5e3x", 1500, 5 }, { "in", 0, 0 }, { "", 0, 0 } };
	char buf[64], *end;
	for (unsigned i = 0; i < sizeof out / sizeof *out; ++i) {
		int n = coda_snprintf(buf, sizeof buf, out[i].format, out[i].value);  CHECK_STR(buf, out[i].want);  CHECK(n == (int)strlen(buf));
		}
	CHECK(coda_snprintf(buf, sizeof buf, "%.*g", 3, 1e20) == 5);  CHECK_STR(buf, "1e+20");
	CHECK(coda_snprintf(buf, sizeof buf, "%.*g", 3, INFINITY) == 3);  CHECK_STR(buf, "inf");
	CHECK(coda_snprintf(buf, sizeof buf, "%s %d", "1e+020", 7) == 8);  CHECK_STR(buf, "1e+020 7");
	coda_snprintf(buf, sizeof buf, "%.17g", -NAN);  CHECK(!strcmp(buf, "nan") || !strcmp(buf, "-nan"));     /* Windows: -nan(ind) */
	for (unsigned i = 0; i < sizeof in / sizeof *in; ++i) {
		double d = coda_strtod(in[i].text, &end);  CHECK(d == in[i].value);  CHECK(end == in[i].text + in[i].used);
		float f = coda_strtof(in[i].text, &end);   CHECK(f == (float)in[i].value);  CHECK(end == in[i].text + in[i].used);
		}
	double d = coda_strtod("-nan", &end);  CHECK(isnan(d) && !*end);
	errno = 0;  CHECK(isinf(coda_strtof("1e39", 0)) && errno == ERANGE);     /* too large for a float, not for a double */
	errno = 0;  CHECK(isinf(coda_strtod("1e309", 0)) && errno == ERANGE);
	errno = 0;  CHECK(isinf(coda_strtof("inf", 0)) && errno == 0);
	}

TEST(every_nan_loads_again) {
	double nans[] = { NAN, -NAN };
	for (int i = 0; i < 2; ++i) {
		cleanO Real real = Real_Value(nans[i]);
		cleanO FileMem fm = FileMem_Open(NULL);  CHECK(PList_toStream(fm, real, PLIST_ObjectStream | PLIST_Coda_C));
		cleanO Data text = FileMem_ToData(fm);  cleanO Obj back = CodaP_FromBlock((int)sizeO(text), text, PLIST_Coda_C);
		CHECK(back && isa_(back, Real) && isnan(*(Real)back));
		}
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
	RUN(filemem_size_limit);
	RUN(null_block);
	RUN(null_object);
	RUN(json_errors_have_a_line_number);
	RUN(failed_writes_are_reported);
	RUN(late_write_failure_is_reported);
	RUN(array_to_data);
	RUN(save_and_load_files);
	RUN(folder_names); RUN(top_level_null_every_format);
	RUN(errors_are_reported);
	RUN(number_functions);
	RUN(every_nan_loads_again);
	RUN(char_split_keeps_long_pieces);
	RUN(numbers_do_not_follow_the_locale);
	RUN(numbers_while_another_thread_changes_the_locale);
	SUMMARY();
	}
