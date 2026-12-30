/* Mutation fuzzer.  Takes valid documents in every format, damages them, then loads each with random flags and
   writes whatever loads in every format.  Passes if nothing crashes, trips a sanitizer, leaks an object or hangs, and what
   was saved as YAML, TOML or NeXTSTEP loads again.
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

/* What the writers of the newer formats never produce: anchors, merges, block and flow text, comments, dotted keys, bare words. */
static const struct { huge fmt; const char *text; } texts[] = {
	{ PLIST_Json, "// c\n{a:'\\x41\\v\\0\\\n',\xC2\xA0\\u0061_$b\\u20ac:[\v-0x10,\f-0xFFFFFFFFFFFFFFFFFF,+1,.5,5.,0xFF,-Infinity,NaN,],/* c */'c':\"\\\r\n\\x00\\\xE2\x80\xA8\",\xEF\xBB\xBF" "d\xE3\x80\x80:true\xE2\x80\x83,}" },
	{ PLIST_Yaml, "%YAML 1.2\n--- # start\na: &x {k: 1, l: [~, yes, 0x1F, .inf, 1e3]}\nb:\n  <<: *x\n  m: |+\n    one\n     two\n\n  n: >-\n    folded\n    text\n"
		"? c\n: - *x\n  - - 'it''s'\n    - \"\\u00e9\\x41\\\n      z\"\nd: !!binary AQID\ne: !!str 5\nf: 2001-01-01T00:00:00Z\n...\n" },
	{ PLIST_Yaml, "a: !Ref B\nb: !GetAtt [A, !<tag:x.org:y> 1]\nc: !If\n  - &x !Sub \"${a}: b\"\n  - *x\n  - !!set {k, l: !T |\n      t\n    }\nd: !M\n  e: !D {CF$Data: AQID}\n" },
	{ PLIST_Yaml, "a: &x 1\n---\n- *x\n... # c\n%YAML 1.2\n---\n- &x b\n- *x\n--- |\n  t\n---\n" },
	{ PLIST_Yaml, "%TAG !e! tag:x.org:\n%TAG !y! tag:yaml.org,2002:\n--- # start\na: !e!b [1]\nc: !y!str 5\nd: !!int 6\n" },
	{ PLIST_Yaml, "- plain text\n  on two lines\n- [a, b: c, \"d\": e, {f, g: }]\n- |2\n    x\n- *none\n" },
	{ PLIST_Toml, "# comment\na = 1_000\nb.c.\"d e\" = 0xFF\n[t.u]\nx = 1979-05-27T07:32:00Z\ny = [1.5, -inf, 'lit', \"\\u00e9\\n\", { p = 1, q.r = true }, ]\n"
		"[[arr]]\ns = \"\"\"\nmany \\\n   lines\"\"\"\n[[arr]]\ns = '''raw '' text'''\n[arr.sub]\nk = 0b101\n" },
	{ PLIST_NextStep, "// !$*UTF8*$!\n{ /* c */ a = b; \"c d\" = (1, \"x\\n\\U00e9\\101\", <0102 0a0b>, ); e = { f = path/to.c; }; 'g' = \"\"; }\n" },
	{ PLIST_INI, "; comment\na = \"b c\"\nzip=01234\n[s.t] # x\nn = -1.5e3\non = True\np = C:\\dir\\f\n[u]\n[s.t]\nn = 18446744073709551615\n m = 2\n\n\t; c\n  o\n" },
	};

static Data W2(Obj o, huge f) {
	cleanO FileMem fm = FileMem_Open(NULL);
	if (!CodaAny_toStream(fm, o, PLIST_ObjectStream | f)) return NULL;
	return FileMem_ToData(fm);
	}

int main(int argc, char **argv) {
	double secs = argc > 1 ? atof(argv[1]) : 20; if (argc > 2) rs ^= (unsigned long long)atoll(argv[2]) * 0x9E3779B97F4A7C15ULL;
	huge fmts[] = { PLIST_Apple, PLIST_Coda_C, PLIST_Binary, PLIST_Json, PLIST_Binary | BINARY_NoComp, PLIST_Binary | BINARY_MaxComp, PLIST_Json | JSON_Pretty,
		PLIST_Yaml, PLIST_Toml, PLIST_NextStep, PLIST_NextStep | NextStep_Strings, PLIST_CSource };
	static const char *names[] = { "Apple XML", "Coda XML", "binary", "JSON", "binary", "binary", "JSON", "YAML", "TOML", "NeXTSTEP", ".strings" };
	enum { NF = 12, NLOAD = 11, NNEW = 7, NS = 3, NT = sizeof texts / sizeof *texts };   /* NLOAD: C source is only saved.  From NNEW on: the newer formats */
	huge before = Object_Counter;
	Data corpus[NS * NF + NT]; int nc = 0;
	for (int s = 0; s < NS; ++s) { Obj o = L(seeds[s], PLIST_Json); if (!o) { printf("seed %d does not load\n", s); return 1; }
		for (int f = 0; f < NLOAD; ++f) { Data d = W2(o, fmts[f]); if (d) corpus[nc++] = d; } freeO(o); }
	for (int t = 0; t < NT; ++t) corpus[nc++] = Data_NewBlock(0, (int)strlen(texts[t].text), (pointer)texts[t].text);
	huge flagpool[] = { 0, PLIST_Strict, PLIST_Stricter, PLIST_NoTrailing, PLIST_Json, PLIST_Apple, PLIST_Binary, PLIST_Coda_C,
		PLIST_Apple | PLIST_Coda_C, PLIST_Binary | PLIST_Json, PLIST_Json | PLIST_Strict,
		PLIST_Yaml, PLIST_Toml, PLIST_NextStep, PLIST_Yaml | PLIST_Strict, PLIST_Yaml | PLIST_NoTrailing, PLIST_Yaml | PLIST_Json, PLIST_Yaml | YAML_AllDocs, PLIST_Toml | PLIST_NextStep,
		PLIST_INI, PLIST_INI | INI_Typed, PLIST_INI | INI_Typed | PLIST_Strict };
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
		Obj r = CodaAny_FromBlock(mn, m, fl); ++loads;
		if (r) { ++ok;
			for (int f = 0; f < NF; ++f) { Data d = W2(r, fmts[f]); if (!d) continue;
				if (!sizeO(d) && f >= NNEW) { freeO(d); continue; }   /* an empty Dictionary is an empty .strings file */
				if (f < NLOAD) { Obj r2 = CodaAny_FromBlock((int)sizeO(d), d, f < NNEW ? 0 : fmts[f]);
					if (!r2 && f >= NNEW) r2 = CodaAny_FromBlock((int)sizeO(d), d, fmts[f] | PLIST_Strict);   /* {CF$Date: any text}, which only a strict load keeps */
					if (!r2 && f >= NNEW && !bad++) printf("  FAIL: load %ld: the saved %s does not load: %s\n", loads, names[f], OError() ? OError() : "?");
					freeO(r2); }
				freeO(d); }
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
