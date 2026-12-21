/* Base64, FileMem, files on disk, Array_ToData, errors, and the top-level null regression. */
#include "test.h"
#include <unistd.h>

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

int main(void) {
	RUN(base64_encode);
	RUN(base64_decode);
	RUN(base64_roundtrip_all_lengths);
	RUN(filemem);
	RUN(array_to_data);
	RUN(save_and_load_files);
	RUN(top_level_null_every_format);
	RUN(errors_are_reported);
	SUMMARY();
	}
