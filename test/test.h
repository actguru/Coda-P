/* test.h: a tiny test harness for Coda-P.  Each t_*.c file is one program.
   Every TEST runs between two live-object counts, so a leak fails the test. */
#ifndef CODAP_TEST_H
#define CODAP_TEST_H
#include <coda-p.h>
	#undef APPLE	// XXX TODO
/* These limits are private to coda-p.c since 4.1.  The tests pin their values, so keep them in step with the source. */
#ifndef PLIST_MAX_NODES
	#define PLIST_MAX_NODES (1<<20)
#endif
#ifndef PLIST_MAX_SHARE
	#define PLIST_MAX_SHARE 60000
#endif
#ifndef MAX_PLEVEL
	enum { MAX_PLEVEL = 100 };
#endif
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
	#include <fcntl.h>
	#include <io.h>
#endif

static int t_checks, t_failed, t_tests, t_tests_failed, t_cur_failed;
static const char *t_cur;

#define CHECK(cond) do { ++t_checks; if (!(cond)) { ++t_failed; t_cur_failed = 1; \
	printf("  FAIL %s:%d: %s  [in %s]\n", __FILE__, __LINE__, #cond, t_cur); } } while (0)
#define CHECK_STR(got, want) do { const char *g_ = (got), *w_ = (want); ++t_checks; \
	if (!g_ || strcmp(g_, w_)) { ++t_failed; t_cur_failed = 1; \
	printf("  FAIL %s:%d: got \"%s\" want \"%s\"  [in %s]\n", __FILE__, __LINE__, g_ ? g_ : "(null)", w_, t_cur); } } while (0)

#define TEST(name) static void name(void)
#define RUN(name) do { t_cur = #name; t_cur_failed = 0; ++t_tests; OErrorSet(NULL); huge before_ = Object_Counter; name(); \
	OErrorSet(NULL); huge after_ = Object_Counter; if (after_ != before_) { ++t_failed; t_cur_failed = 1; \
	printf("  FAIL %s: %lld object(s) leaked\n", #name, (long long)(after_ - before_)); } \
	if (t_cur_failed) ++t_tests_failed; } while (0)
/* One result line per program, easy to spot: "PASS t_json.c  6 tests, 84 checks" or "FAIL ...".  Colored on a terminal (NO_COLOR turns it off). */
static void t_result(const char *file, int failed, const char *detail) {
	int color = isatty(1) && !getenv("NO_COLOR");
	printf("%s%s%s %s  %s\n", color ? (failed ? "\033[1;37;41m" : "\033[1;30;42m") : "", failed ? " FAIL " : " PASS ", color ? "\033[0m" : "", file, detail);
	fflush(stdout);
	}
#define SUMMARY() do { char d_[160]; snprintf(d_, sizeof d_, "%d tests, %d checks%s", t_tests, t_checks, t_failed ? "" : ", none failed"); \
	if (t_failed) snprintf(d_, sizeof d_, "%d tests, %d checks, %d FAILED", t_tests, t_checks, t_failed); \
	t_result(__FILE__, t_failed != 0, d_); return t_failed ? 1 : 0; } while (0)

/* ---- helpers ---- */
/* Makes an empty file with a new name, codap_ and six letters or digits, and puts its path in path.  False, and a failed check, if it can't. */
static int t_temp(char *path, int size) {
	const char *dir = "/tmp"; int fd;
#ifdef _WIN32
	dir = getenv("TEMP"); if (!dir) dir = ".";
#endif
	snprintf(path, size, "%s/codap_XXXXXX", dir);
	fd = mkstemp(path);  CHECK(fd >= 0);  if (fd < 0) return 0;
	close(fd); return 1;
}
/* Load text with the sniffing loader. */
static Obj L(const char *text, huge flags) { return CodaP_FromBlock((int)strlen(text), (pointer)text, flags); }
/* True if text loads with these flags (the object is freed). */
static int loads(const char *text, huge flags) { Obj o = L(text, flags); if (o) freeO(o); return o != NULL; }
/* Data is not zero-terminated: search it by size. */
static int has(Data d, const char *s) {
	if (!d) return 0;
	size_t n = (size_t)sizeO(d), m = strlen(s);
	for (size_t i = 0; i + m <= n; ++i) if (!memcmp((char *)d + i, s, m)) return 1;
	return 0;
}
static int lines(Data d) { int n = 0; for (size_t i = 0; d && i < (size_t)sizeO(d); ++i) n += (((char *)d)[i] == '\n'); return n; }
#define BIT63 ((long long)(1ULL << 63))
/* Write obj to a new Data in the given format flags (NULL on failure). */
static Data W(Obj obj, huge flags) {
	cleanO FileMem fm = FileMem_Open(NULL);
	if (!CodaP_toStream(fm, obj, PLIST_ObjectStream | flags)) return NULL;
	return FileMem_ToData(fm);
}
/* Compact JSON text of obj in a static buffer, "(fail: message)" if it cannot be written. */
static const char *JF(Obj obj, huge flags) {
	static char buf[4096];
	cleanO Data d = W(obj, PLIST_Json | flags);
	if (!d) { snprintf(buf, sizeof buf, "(fail: %s)", OError() ? (char *)OError() : "?"); return buf; }
	int n = (int)sizeO(d); if (n >= (int)sizeof buf) n = (int)sizeof buf - 1;
	memcpy(buf, d, n); buf[n] = 0;
	while (n > 0 && (buf[n-1] == '\n' || buf[n-1] == ' ')) buf[--n] = 0;
	return buf;
}
static const char *J(Obj obj) { return JF(obj, 0); }                /* keys in the dictionary's own order */
static const char *JS(Obj obj) { return JF(obj, PLIST_SortKeys); }   /* sorted, to compare without the order; the same buffer as J() */
/* Load JSON text and return it written back as compact JSON, or "ERR" if it does not load. */
static const char *JJ(const char *text, huge flags) {
	static char buf[4096];
	cleanO Obj o = L(text, PLIST_Json | flags);
	if (!o) return "ERR";
	snprintf(buf, sizeof buf, "%s", J(o));
	return buf;
}
#endif
