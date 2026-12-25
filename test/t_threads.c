/* Several threads load at the same moment, before anything else has loaded.  A table that the library fills on first use must
   not be seen half filled.  Only the first load of a process can show that, so each round is a new process. */
#include "test.h"
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <sys/wait.h>

enum { NTHREAD = 8, ROUNDS = 200 };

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

static int failed_rounds(const char *text, uhuge format) {     /* loads text, saves as format */
	int failed = 0; doc = text; fmt = format; fflush(stdout);
	for (int r = 0; r < ROUNDS; ++r) {
		pid_t pid = fork(); if (pid < 0) return -1;
		if (!pid) _exit(one_round());
		int st = 0; if (waitpid(pid, &st, 0) != pid || !WIFEXITED(st) || WEXITSTATUS(st)) ++failed;
		}
	return failed;
	}

TEST(first_load_in_threads_apple_xml) { CHECK(failed_rounds(docs[0], PLIST_Coda_C) == 0); }
TEST(first_load_in_threads_coda_xml)  { CHECK(failed_rounds(docs[1], PLIST_Coda_C) == 0); }
TEST(first_load_in_threads_json)      { CHECK(failed_rounds(docs[2], PLIST_Coda_C) == 0); }
TEST(first_load_in_threads_yaml)      { CHECK(failed_rounds(docs[3], PLIST_Yaml) == 0); }
TEST(first_load_in_threads_toml)      { CHECK(failed_rounds(docs[4], PLIST_Toml) == 0); }
TEST(first_load_in_threads_nextstep)  { CHECK(failed_rounds(docs[5], PLIST_NextStep) == 0); }

int main(void) {
	RUN(first_load_in_threads_apple_xml);
	RUN(first_load_in_threads_coda_xml);
	RUN(first_load_in_threads_json);
	RUN(first_load_in_threads_yaml);
	RUN(first_load_in_threads_toml);
	RUN(first_load_in_threads_nextstep);
	SUMMARY();
	}
