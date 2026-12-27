/* Several threads load at the same moment, before anything else has loaded.  A table that the library fills on first use must
   not be seen half filled.  Only the first load of a process can show that, so each round is a new process. */
#include "test.h"
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#ifdef _WIN32
	#include <process.h>
	enum { NTHREAD = 8, ROUNDS = 40 };                           /* a new process takes longer there */
#else
	#include <sys/wait.h>
	enum { NTHREAD = 8, ROUNDS = 200 };
#endif

static const char *docs[] = {
	"<plist><dict><key>i</key><integer>1</integer><key>r</key><real>1.5</real><key>s</key><string>x</string>"
		"<key>d</key><data>QUJD</data><key>t</key><date>2001-01-01T00:00:00Z</date></dict></plist>",
	"<codalist><array><uid>7</uid><integer>1</integer><string>x</string></array></codalist>",
	"{\"a\":[1,2.5,\"x\",true,null]}",
	"a: &x [1, 2.5, x, true, ~]\nb: *x\nc: !!binary QUJD\nd: 2001-01-01T00:00:00Z\n",
	"a = [1, 2.5, \"x\", true]\nd = 2001-01-01T00:00:00Z\n[t.u]\nk = 'v'\n",
	"{ a = (1, \"x y\", <0102>); b = { c = d; }; }",
	};
static const char *doc; static uhuge fmt;
static atomic_int ready, go, bad;

static void *loader(void *arg) {
	(void)arg;
	atomic_fetch_add(&ready, 1);
	while (!atomic_load(&go)) sched_yield();
	Obj o = CodaAny_FromBlock((int)strlen(doc), (pointer)doc, 0);
	FileMem fm = FileMem_Open(NULL);
	if (!o || !CodaAny_toStream(fm, o, PLIST_ObjectStream | fmt)) atomic_fetch_add(&bad, 1);
	freeO(fm); freeO(o); OErrorSet(NULL);
	return NULL;
	}

static int one_round(void) {                                     /* runs in the child: the number of threads that failed */
	pthread_t t[NTHREAD]; int n = 0;
	while (n < NTHREAD && !pthread_create(&t[n], NULL, loader, NULL)) ++n;
	while (atomic_load(&ready) < n) sched_yield();
	atomic_store(&go, 1);
	for (int i = 0; i < n; ++i) pthread_join(t[i], NULL);
	return n < NTHREAD ? 99 : atomic_load(&bad);
	}

static const uhuge formats[] = { PLIST_Coda_C, PLIST_Coda_C, PLIST_Coda_C, PLIST_Yaml, PLIST_Toml, PLIST_NextStep };   /* what each of the docs is saved as */

#ifdef _WIN32
static char *program;
static int failed_rounds(int kind) {                             /* Windows has no fork(): each round runs this program again, with the kind as its argument */
	int failed = 0; char arg[8], quoted[1000]; snprintf(arg, sizeof arg, "%d", kind); snprintf(quoted, sizeof quoted, "\"%s\"", program); fflush(stdout);
	for (int r = 0; r < ROUNDS; ++r) if (_spawnl(_P_WAIT, program, quoted, arg, (char *)NULL)) ++failed;
	return failed;
	}
#else
static int failed_rounds(int kind) {
	int failed = 0; doc = docs[kind]; fmt = formats[kind]; fflush(stdout);
	for (int r = 0; r < ROUNDS; ++r) {
		pid_t pid = fork(); if (pid < 0) return -1;
		if (!pid) _exit(one_round());
		int st = 0; if (waitpid(pid, &st, 0) != pid || !WIFEXITED(st) || WEXITSTATUS(st)) ++failed;
		}
	return failed;
	}
#endif

TEST(first_load_in_threads_apple_xml) { CHECK(failed_rounds(0) == 0); }
TEST(first_load_in_threads_coda_xml)  { CHECK(failed_rounds(1) == 0); }
TEST(first_load_in_threads_json)      { CHECK(failed_rounds(2) == 0); }
TEST(first_load_in_threads_yaml)      { CHECK(failed_rounds(3) == 0); }
TEST(first_load_in_threads_toml)      { CHECK(failed_rounds(4) == 0); }
TEST(first_load_in_threads_nextstep)  { CHECK(failed_rounds(5) == 0); }

/* ---- one thread at a time ---- */
static void *small_stack(void *arg) {                            /* loads doc and saves it again */
	(void)arg;
	Obj o = CodaP_FromBlock((int)strlen(doc), (pointer)doc, 0);
	FileMem fm = FileMem_Open(NULL);
	int ok = o && CodaP_toStream(fm, o, PLIST_ObjectStream | PLIST_Apple);
	freeO(fm); freeO(o); OErrorSet(NULL);
	return ok ? (void *)doc : NULL;
	}

TEST(nested_xml_in_a_small_stack) {                              /* 98 nested dictionaries took 432 KB */
	enum { SIZE = 4000 };
	char *s = malloc(SIZE), *p = s;
	p += snprintf(p, SIZE - (p - s), "<plist>");
	for (int i = 0; i < 98; ++i) p += snprintf(p, SIZE - (p - s), "<dict><key>k</key>");
	p += snprintf(p, SIZE - (p - s), "<true/>");
	for (int i = 0; i < 98; ++i) p += snprintf(p, SIZE - (p - s), "</dict>");
	snprintf(p, SIZE - (p - s), "</plist>");
	pthread_attr_t at; pthread_t t; void *ret = NULL; doc = s;
	pthread_attr_init(&at);  CHECK(!pthread_attr_setstacksize(&at, 256 * 1024));
	CHECK(!pthread_create(&t, &at, small_stack, NULL));  pthread_join(t, &ret);  CHECK(ret == s);
	pthread_attr_destroy(&at);  free(s);
	}

static void *failed_load(void *arg) { CHECK(!CodaP_FromBlock(2, "[1", 0)); if (arg) OErrorSet(NULL); return NULL; }

TEST(last_error_of_a_thread) {                                   /* it is freed by OErrorSet(NULL), as docs/API.md says */
	huge before = Object_Counter;
	for (int i = 0; i < 10; ++i) { pthread_t t; CHECK(!pthread_create(&t, NULL, failed_load, &before)); pthread_join(t, NULL); }
	CHECK(Object_Counter == before);
	}

int main(int argc, char **argv) {
	if (argc == 2 && *argv[1] >= '0' && *argv[1] <= '5') { int k = *argv[1] - '0'; doc = docs[k]; fmt = formats[k]; return one_round(); }
#ifdef _WIN32
	program = argv[0];
#endif
	RUN(first_load_in_threads_apple_xml);
	RUN(first_load_in_threads_coda_xml);
	RUN(first_load_in_threads_json);
	RUN(first_load_in_threads_yaml);
	RUN(first_load_in_threads_toml);
	RUN(first_load_in_threads_nextstep);
	RUN(nested_xml_in_a_small_stack);
	RUN(last_error_of_a_thread);
	SUMMARY();
	}
