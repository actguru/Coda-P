/* Mutation fuzzer.  Takes valid documents in every format, damages them, then loads each with random flags and
   writes whatever loads in every format.  Passes if nothing crashes, trips a sanitizer, leaks an object or hangs.
   Usage: t_fuzz [seconds] [seed].  Fixed seed by default, so a failure repeats; `make fuzz FUZZ=600` for a long run. */
#include "test.h"
#include <time.h>

static unsigned long long rs = 88172645463325252ULL;
static unsigned rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (unsigned)(rs >> 11); }

static const char *seeds[] = {
	"{\"a\":[1,2.5,\"x\",true,null],\"b\":{\"c\":\"\\u00e9\\ud83d\\ude00\"},\"d\":{\"CF$Data\":\"AQIDBA==\"},\"e\":{\"CF$Date\":\"2001-01-01T00:00:00Z\"},\"f\":{\"CF$UID\":7}}",
	"[[[[[]]]],{},{\"k\":[{\"k\":[]}]},\"\",0,-1,9223372036854775807,1e300,-0.5]",
	"{\"long\":\"0123456789012345678901234567890123456789012345678901234567890123456789\",\"dup\":[\"s\",\"s\",\"s\"]}",
	};

static Data W2(Obj o, huge f) { return W(o, f); }

int main(int argc, char **argv) {
	double secs = argc > 1 ? atof(argv[1]) : 20; if (argc > 2) rs ^= (unsigned long long)atoll(argv[2]) * 0x9E3779B97F4A7C15ULL;
	huge fmts[] = { PLIST_Apple, PLIST_Coda_C, PLIST_Binary, PLIST_Json, PLIST_Binary | BINARY_NoComp, PLIST_Binary | BINARY_MaxComp, PLIST_Json | JSON_Pretty };
	enum { NF = 7, NS = 3 };
	huge before = Object_Counter;
	Data corpus[NS * NF]; int nc = 0;
	for (int s = 0; s < NS; ++s) { Obj o = L(seeds[s], PLIST_Json); if (!o) { printf("seed %d does not load\n", s); return 1; }
		for (int f = 0; f < NF; ++f) { Data d = W2(o, fmts[f]); if (d) corpus[nc++] = d; } freeO(o); }
	huge flagpool[] = { 0, PLIST_Strict, PLIST_Stricter, PLIST_NoTrailing, PLIST_Json, PLIST_Apple, PLIST_Binary, PLIST_Coda_C,
		PLIST_Apple | PLIST_Coda_C, PLIST_Binary | PLIST_Json, PLIST_Json | PLIST_Strict };
	clock_t t0 = clock(); long loads = 0, ok = 0, bad = 0;
	while ((double)(clock() - t0) / CLOCKS_PER_SEC < secs) {
		Data base = corpus[rnd() % nc]; int n = (int)sizeO(base);
		unsigned char *m = malloc(n + 16); memcpy(m, base, n); int mn = n;
		int muts = 1 + rnd() % 4;
		while (muts--) switch (rnd() % 6) {
			case 0: m[rnd() % mn] = (unsigned char)rnd(); break;
			case 1: m[rnd() % mn] ^= (unsigned char)(1u << (rnd() % 8)); break;
			case 2: if (mn > 8) { int p = rnd() % mn, l = 1 + rnd() % 8; if (p + l > mn) l = mn - p; memmove(m + p, m + p + l, mn - p - l); mn -= l; } break;
			case 3: if (mn < n + 8) { int p = rnd() % mn; memmove(m + p + 1, m + p, mn - p); m[p] = (unsigned char)rnd(); ++mn; } break;
			case 4: mn = 1 + rnd() % mn; break;
			case 5: { int p = rnd() % mn, l = 1 + rnd() % 8; if (p + l > mn) l = mn - p; memset(m + p, rnd() & 1 ? 0xFF : 0x00, l); } break;
			}
		if (getenv("FUZZ_DUMP")) { FILE *df = fopen(getenv("FUZZ_DUMP"), "wb"); fwrite(m, 1, mn, df); fclose(df); }   /* for finding the input behind a sanitizer report */
		huge fl = flagpool[rnd() % (sizeof flagpool / sizeof *flagpool)];
		Obj r = CodaP_FromBlock(mn, m, fl); ++loads;
		if (r) { ++ok;
			for (int f = 0; f < NF; ++f) { Data d = W2(r, fmts[f]); if (d) { Obj r2 = CodaP_FromBlock((int)sizeO(d), d, 0); if (r2) freeO(r2); freeO(d); } }
			freeO(r); }
		free(m);
		OErrorSet(NULL);
		}
	for (int i = 0; i < nc; ++i) freeO(corpus[i]);
	OErrorSet(NULL);
	if (Object_Counter != before) { printf("  FAIL: %lld object(s) leaked\n", (long long)(Object_Counter - before)); bad = 1; }
	char d[160]; snprintf(d, sizeof d, "%ld loads (%ld loaded), %s", loads, ok, bad ? "FAILED" : "no crash, no leak");
	t_result("t_fuzz.c", bad, d);
	return bad ? 1 : 0;
	}
