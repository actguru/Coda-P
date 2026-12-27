/* C source writer.  csource_sample.c is what it writes for the property list made by sample() below.
   It is compiled into this test, so the test can call it and compare what it makes with the original.
   After a change to the writer that is meant to change the text: run  t_csource csource_sample.c  and build again. */
#include <float.h>
#include "test.h"
#include <math.h>
#include <locale.h>
#include "csource_sample.c"

static Data CW(Obj obj, char *name, uhuge flags) {
	cleanO FileMem fm = FileMem_Open(NULL);
	if (!CSource_toStream(fm, obj, name, PLIST_ObjectStream | flags)) return NULL;
	return FileMem_ToData(fm);
	}
/* the last statement for a single value: "return(...);" */
static const char *CT(Obj obj) {
	static char buf[4096];
	cleanO Data d = CW(obj, "f", 0); if (!d) return "(fail)";
	int n = (int)sizeO(d); if (n >= (int)sizeof buf) return "(long)";
	memcpy(buf, d, n); buf[n] = 0;
	char *at = strstr(buf, "return("), *end = at ? strstr(at, ");\n\t}\n") : NULL; if (!end) return "(no return)";
	*end = 0; return at + 7;
	}
static int refused(Obj obj, char *name, uhuge flags, const char *why) {
	cleanO Data d = CW(obj, name, flags);
	return !d && OError() && strstr(OError(), why);
	}

/* same classes, bytes, names and order; a string in b may be a constant */
static int same(Obj a, Obj b) {
	if (!a || !b) return a == b;
	if (isOs(b)) return isa_(a, Char) && !isa_(a, DateString) && !strcmp(a, b);   /* strings are written as Os("...") */
	if (classO(a) != classO(b)) return 0;
	if (isa_(a, Array)) {
		int n = Array_count((Array)a); Char x = Array_name((Array)a), y = Array_name((Array)b);
		if (n != Array_count((Array)b) || Array_isaSet((Array)a) != Array_isaSet((Array)b) || !x != !y || (x && strcmp(x, y))) return 0;
		for (int i = 0; i < n; ++i) if (!same(Array_sub(a, i), Array_sub(b, i))) return 0;
		return 1;
		}
	if (isa_(a, Dictionary)) {
		Char x = Dictionary_name((Dictionary)a), y = Dictionary_name((Dictionary)b);
		if (Dictionary_count((Dictionary)a) != Dictionary_count((Dictionary)b) || !x != !y || (x && strcmp(x, y))) return 0;
		for (Keyword k = Dictionary_scan(a); k; k = Dictionary_next(k)) if (!same(k->item, Dict_sub(b, k->word))) return 0;
		return 1;
		}
	if (isa_(a, Char)) return !strcmp(a, b);
	return sizeO(a) == sizeO(b) && !memcmp(a, b, sizeO(a));
	}

/* casting a double too big for a float is undefined, and older clangs stop on it */
static float toFloat(double r) { return r > FLT_MAX ? INFINITY : r < -FLT_MAX ? -INFINITY : (float)r; }

static Obj sample(void) {
	Dictionary top = newO(Dictionary); Dictionary_set_name(top, "The \"top\"\n");
	Array s = newO(Array);
	static const char *text[] = {"", "plain", "a\nb\tc\\d\"e", "what?" "?/ ???", "\x01" "7\x7f" "8", "Caf\xC3\xA9 \xF0\x9F\x98\x80", "\xC2\x85\xE2\x80\xAE\xEF\xBB\xBF\xE2\x80\x8B", "\xFF\xC3\xA9 not UTF-8", "a\xF4\x8F\xBF\xBF" "b",
		"%s %d */ /* //", "line one is long enough\nline two is long enough\n\nline four",
		"a long text on one line: 0123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789" "?" "?" "?" "?" "?"};
	for (unsigned i = 0; i < sizeof text / sizeof *text; ++i) { Array_takeObject(s, Char_Value(text[i])); Dictionary_takeKey(top, (char *)(*text[i] ? text[i] : "empty"), Huge_Value(i)); }
	Dictionary_takeKey(top, "strings", s);

	Array n = newO(Array); Array_set_name(n, "numbers");
	Array_takeObject(n, Huge_Value(0)); Array_takeObject(n, Huge_Value(INT64_MIN)); Array_takeObject(n, Huge_Value(INT64_MAX));
	static double r[] = {0.1, 1, -0.0, 1e20, 5e-324, 1.7976931348623157e308, 123456789012345.67, 1.0 / 3, 3.25, INFINITY, -INFINITY};
	for (unsigned i = 0; i < sizeof r / sizeof *r; ++i) { Array_takeObject(n, Real_Value(r[i])); Array_takeObject(n, Float_Value(toFloat(r[i]))); }
	Array_takeObject(n, Int4_Value(INT32_MIN)); Array_takeObject(n, Short_Value(-32768)); Array_takeObject(n, Bool_Value(1)); Array_takeObject(n, Bool_Value(0));
	Array_takeObject(n, Real_NewBlock(0, 11, r)); Array_takeObject(n, Huge_NewBlock(0, 2, (huge[]){INT64_MIN, -1}));
	Array_takeObject(n, Float_NewBlock(0, 2, (float[]){0.1f, -1})); Array_takeObject(n, Int4_NewBlock(0, 2, (int4[]){INT32_MIN, 7})); Array_takeObject(n, Short_NewBlock(0, 2, (short[]){-1, 7}));
	Dictionary_takeKey(top, "numbers", n);

	Array o = newO(Array);
	Array_addObject(o, 0); Array_takeObject(o, JsonNull_Value()); Array_takeObject(o, HugeUID_Value(7)); Array_takeObject(o, DateString_Value("2001-01-01T00:00:00Z"));
	Array_takeObject(o, Data_NewBlock(0, 7, "\0001\xFF\"\\\n?")); Array_takeObject(o, newO(Array)); Array_takeObject(o, newO(Dictionary));
	Array set = newO(Array); Array_toaSet(set); Array_takeObject(set, Char_Value("in a set")); Array_takeObject(o, set);
	Dictionary_takeKey(top, "others", o); Dictionary_takeKey(top, "null", JsonNull_Value());

	/* long enough to need several functions: one wide array, one wide dictionary, and big ones inside a big one */
	Array wide = newO(Array); for (int i = 0; i < 600; ++i) Array_takeObject(wide, Huge_Value(i));
	Dictionary_takeKey(top, "wide", wide);
	Array boxes = newO(Array);
	for (int k = 0; k < 2; ++k) {
		Dictionary d = newO(Dictionary);
		for (int i = 0; i < 130 + 130 * k; ++i) { char key[20]; snprintf(key, sizeof key, "key %03d", i); Array a = newO(Array); Array_takeObject(a, Huge_Value(i)); Dictionary_takeKey(d, key, a); }
		Array_takeObject(boxes, d); Array_takeObject(boxes, Huge_Value(k));
		}
	Dictionary_takeKey(top, "boxes", boxes);
	return top;
	}

TEST(compiled_sample) {
	cleanO Obj want = sample(); cleanO Obj a = csource_sample(); cleanO Obj b = csource_sample();
	CHECK(same(want, a)); CHECK(same(want, b)); CHECK(a != b);
	Dictionary_takeKey((Dictionary)a, "new", Huge_Value(1)); CHECK(!same(a, b)); CHECK(same(want, b));   /* each call makes its own copy */
	}

TEST(strings_are_constants) {
	cleanO Obj a = csource_sample(); Array s = (Array)Dict_sub(a, "strings"); CHECK(s && Array_count(s) == 12);
	for (int i = 0; s && i < Array_count(s); ++i) CHECK(isOs(Array_sub(s, i)));
	cleanO Dictionary d = newO(Dictionary); Array_takeObject(s, Char_Value("made")); Dictionary_setKey(d, "s", s); Dictionary_setKey(d, "k", Os("v"));
	cleanO Data text = CW(d, "f", 0); CHECK(text && has(text, "\tDictionary_setKey(d0,\"k\",Os(\"v\"));") && has(text, "\tArray_addObject(a1,Os(\"made\"));") && !has(text, "Char_Value"));
	/* the constants save like any other string */
	static huge fmts[] = {PLIST_Apple, PLIST_Coda_C, PLIST_Binary, PLIST_Yaml, PLIST_NextStep}; cleanO Array want = newO(Array), got = newO(Array);
	for (int i = 0; i < 7; ++i) { Char c = (Char)Array_sub(s, i); Array_takeObject(want, Char_Value(c)); Array_addObject(got, c); }
	for (unsigned f = 0; f < sizeof fmts / sizeof *fmts; ++f) {
		cleanO FileMem m = FileMem_Open(NULL), n = FileMem_Open(NULL); CHECK(!CodaAny_toStream(m, want, fmts[f] | PLIST_ObjectStream) == !CodaAny_toStream(n, got, fmts[f] | PLIST_ObjectStream));
		cleanO Data x = FileMem_ToData(m), y = FileMem_ToData(n); CHECK(x && y && sizeO(x) == sizeO(y) && !memcmp(x, y, sizeO(x)));
		}
	}

TEST(sample_is_up_to_date) {
	cleanO Obj o = sample(); cleanO Data d = CW(o, "csource_sample", PLIST_SortKeys); CHECK(d); if (!d) return;
	FILE *fp = fopen("csource_sample.c", "rb"); if (!fp) { printf("  note: not run in test/, so the text of csource_sample.c was not compared\n"); return; }
	char *buf = malloc(sizeO(d) + 1); size_t n = fread(buf, 1, sizeO(d) + 1, fp); fclose(fp);
	CHECK(n == (size_t)sizeO(d) && !memcmp(buf, d, n)); free(buf);
	}

TEST(single_values) {
	#define ONE(make, want) do { cleanO Obj o = make; CHECK_STR(CT(o), want); } while (0)
	ONE(Huge_Value(-5), "Huge_Value(-5LL)"); ONE(Huge_Value(INT64_MIN), "Huge_Value(-9223372036854775807LL-1)"); ONE(Real_Value(1), "Real_Value(1.0)"); ONE(Real_Value(0.1), "Real_Value(0.1)");
	ONE(Real_Value(-0.0), "Real_Value(-0.0)"); ONE(Real_Value(NAN), "Real_Value(NAN)"); ONE(Float_Value(0.1f), "Float_Value(0.1f)"); ONE(Float_Value(1e20f), "Float_Value(1e+20f)");
	ONE(Bool_Value(1), "Bool_Value(1)"); ONE(JsonNull_Value(), "JsonNull_Value()"); ONE(Char_Value("a\n1\x01" "2?" "?/"), "Os(\"a\\n1\\0012?\\?/\")");
	ONE(Char_Value("\xE2\x80\xAE\xC3\xA9"), "Os(\"\\342\\200\\256\xC3\xA9\")"); ONE(Data_NewBlock(0, 3, "\0a\xC3"), "Data_NewBlock(0,3,\"\\000a\\303\")");
	ONE(Int4_NewBlock(0, 2, (int4[]){1, -2}), "Int4_NewBlock(0,2,(int4[]){1,-2})");
	}

TEST(names) {
	cleanO Obj o = Huge_Value(1);
	static char *good[] = {"a", "_x", "settings_plist", "A9", "Int"}, *bad[] = {"", "9a", "a b", "a-b", "int", "return", "main", "a;", "\xC3\xA9", "a\n"};
	for (unsigned i = 0; i < sizeof good / sizeof *good; ++i) { cleanO Data d = CW(o, good[i], 0); CHECK(d); }
	for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) CHECK(refused(o, bad[i], 0, "name of a C function"));
	CHECK(refused(o, NULL, 0, "name of a C function"));
	char lng[300]; memset(lng, 'a', 299); lng[299] = 0; CHECK(refused(o, lng, 0, "name of a C function")); lng[200] = 0; cleanO Data d = CW(o, lng, 0); CHECK(d);
	}

TEST(names_from_files) {
	static char *files[][2] = {{"settings.c", "settings_plist"}, {"/a.b/my-set.tar.c", "my_set_plist"}, {"9x", "_9x_plist"}, {"int.c", "int_plist"}, {".c", "_plist"}, {"", "_plist"}, {"a/", "a__plist"}, {"\xC3\xA9.c", "___plist"}, {NULL, "new_plist"}};
	cleanO Obj o = Huge_Value(1);
#ifdef _WIN32
	{ cleanO Char w = CSource_funName("C:\\some.dir\\my-set.c"); CHECK_STR(w, "my_set_plist"); cleanO Char r = CSource_funName("C:my-set.c"); CHECK_STR(r, "my_set_plist"); }
#endif
	for (unsigned i = 0; i < sizeof files / sizeof *files; ++i) { cleanO Char n = CSource_funName(files[i][0]); CHECK_STR(n, files[i][1]); cleanO Data d = CW(o, n, 0); CHECK(d); }
	char lng[300]; memset(lng, 'a', 299); lng[299] = 0; cleanO Char n = CSource_funName(lng); cleanO Data d = CW(o, n, 0); CHECK(d);
	}

TEST(limits_and_errors) {
	cleanO Obj one = Huge_Value(1);
	CHECK(refused(one, "f", PLIST_Json, "bad flags"));
	cleanO Array other = newO(Array); Array_takeObject(other, FileMem_Open(NULL)); CHECK(refused(other, "f", 0, "not supported in C source"));
	CHECK(!CSource_toStream(NULL, one, "f", 0)); CHECK(!CSource_toStream((Obj)stdout, NULL, "f", 0));
	for (int levels = 99; levels <= 101; ++levels) {
		Obj o = newO(Array); for (int i = 1; i < levels; ++i) { Array up = newO(Array); Array_takeObject(up, o); o = up; }
		if (levels <= 100) { cleanO Data d = CW(o, "f", 0); CHECK(d); } else CHECK(refused(o, "f", 0, "levels"));
		freeO(o);
		}
	/* 2 to the power 30 objects, made of 30 arrays that each hold the next one twice */
	Obj o = Huge_Value(1); for (int i = 0; i < 30; ++i) { Array up = newO(Array); Array_addObject(up, o); Array_addObject(up, o); freeO(o); o = up; }
	CHECK(refused(o, "f", 0, "nodes")); freeO(o);
	FILE *full = fopen("/dev/full", "w"); if (full) { setvbuf(full, NULL, _IONBF, 0); cleanO Obj big = sample(); CHECK(!CSource_toStream((Obj)full, big, "f", 0)); CHECK(!CSource_toStream((Obj)full, one, "f", 0)); fclose(full); }
	}

TEST(files) {
	char path[300]; if (!t_temp(path, sizeof path)) return;
	cleanO Obj o = sample(); CHECK(CSource_save(path, o, "f", 0)); cleanO Data d = CW(o, "f", 0);
	FILE *fp = fopen(path, "rb"); fseek(fp, 0, SEEK_END); CHECK(ftell(fp) == (long)sizeO(d)); fclose(fp); unlink(path);
	CHECK(!CSource_save("/no/such/folder/x.c", o, "f", 0));
	}

TEST(numbers_do_not_follow_the_locale) {
	static const char *names[] = {"de_DE.UTF-8", "de_DE.utf8", "fr_FR.UTF-8", "de_DE"}; int used = 0;
	for (unsigned i = 0; i < 4 && !used; ++i) if (setlocale(LC_ALL, names[i])) { used = 1; ONE(Real_Value(3.25), "Real_Value(3.25)"); ONE(Float_Value(0.1f), "Float_Value(0.1f)"); }
	setlocale(LC_ALL, "C"); if (!used) printf("  note: no comma-decimal locale is installed, so the locale test was skipped\n");
	}

int main(int argc, char **argv) {
	if (argc > 1) { cleanO Obj o = sample(); return CSource_save(argv[1], o, "csource_sample", PLIST_SortKeys) ? 0 : 1; }
	RUN(compiled_sample); RUN(strings_are_constants); RUN(sample_is_up_to_date); RUN(single_values); RUN(names); RUN(names_from_files); RUN(limits_and_errors); RUN(files); RUN(numbers_do_not_follow_the_locale);
	SUMMARY();
	}
