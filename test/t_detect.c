/* The loader that picks the format.  Each row: text, the format it must be, and the JSON of what loads, "ERR" if nothing may load, or 0 if that is not checked. */
#include "test.h"

#define A PLIST_Apple
#define J_ PLIST_Json
#define Y PLIST_Yaml
#define T PLIST_Toml
#define N PLIST_NextStep

static Obj F(const char *text, uhuge flags) { return CodaAny_FromBlock((int)strlen(text), (pointer)text, flags); }
static int refused(const char *text, uhuge flags, const char *why) { cleanO Obj o = F(text, flags); return !o && OError() && strstr(OError(), why); }

typedef struct { const char *in; uhuge fmt; const char *want; } Row;
static const Row rows[] = {
	/* JSON and JSON5, and what is none of the others */
	{"{\"a\":1}", J_, "{\"a\":1}"}, {" // c\n{a:1,}", J_, "{\"a\":1}"}, {"/* c = 1 */ [1]", J_, "[1]"}, {"\xEF\xBB\xBF[]", J_, "[]"}, {"{}", J_, "{}"}, {"{ /* x */ 'a' : '=' }", J_, "{\"a\":\"=\"}"}, {"{\"a = b\":1}", J_, "{\"a = b\":1}"},
	{"5", J_, "5"}, {"-5", J_, "-5"}, {"\"a: b\"", J_, "\"a: b\""}, {"\"a = \\\" b;\"", J_, "\"a = \\\" b;\""}, {"true // x = 1", J_, "true"}, {"null", J_, "null"}, {"", J_, "ERR"}, {" \n", J_, "ERR"}, {"hello world", J_, "ERR"}, {"// c", J_, "ERR"},
	{"[1]", J_, "[1]"}, {"[\"a\"]\n", J_, "[\"a\"]"}, {"[1]\n[2]", J_, "[1]"}, {"[\"a\"]\n[\"b\"]", J_, "[\"a\"]"}, {"[true]\n[false]", J_, "[true]"}, {"[1.5]\n{}", J_, "[1.5]"}, {"[[1]]\n", J_, "[[1]]"}, {"[[1],\n[2]]", J_, "[[1],[2]]"}, {"[\n1]", J_, "[1]"},
	/* not certain: this is also YAML, but JSON is what it was before */
	{"{a: hello}", J_, "{\"a\":\"hello\"}"}, {"{a: hello world}", J_, "ERR"}, {"[name]", J_, "[\"name\"]"},
	/* Unicode white space at the start is JSON5 */
	{"\f{a: 1}", J_, "{\"a\":1}"}, {"\v[a]", J_, "[\"a\"]"}, {"\xC2\xA0{a: 1}", J_, "{\"a\":1}"}, {" // c\n\xE3\x80\x80 [a]\n", J_, "[\"a\"]"}, {"\xC2\xA0/* c */{a: b}", J_, "{\"a\":\"b\"}"}, {"\xC2\xA0""5", J_, "5"}, {"\xC2\xA0""a: 1", Y, 0},
	/* XML */
	{"<?xml version=\"1.0\" encoding=\"UTF-8\"?><plist version=\"1.0\"><string>a</string></plist>", A, "\"a\""}, {" <!-- c --><plist version=\"1.0\"><true/></plist>", A, 0}, {"<codalist>", A, "ERR"}, {"<a", A, "ERR"},
	/* YAML */
	{"a: 1", Y, "{\"a\":1}"}, {"a:\n  b: 2", Y, "{\"a\":{\"b\":2}}"}, {"\"a = b\": 1", Y, "{\"a = b\":1}"}, {"a: x = y", Y, "{\"a\":\"x = y\"}"}, {"a: http://x/?y=z", Y, "{\"a\":\"http:\\/\\/x\\/?y=z\"}"}, {"a b: c; d", Y, "{\"a b\":\"c; d\"}"},
	{"don't: 1", Y, "{\"don't\":1}"}, {"5\" disk: it's old", Y, "{\"5\\\" disk\":\"it's old\"}"}, {"'a: b': 1", Y, "{\"a: b\":1}"},
	{"- 1\n- 2", Y, "[1,2]"}, {"-\n  1", Y, "[1]"}, {"---\n{a: b}", Y, "{\"a\":\"b\"}"}, {"--- 5", Y, "5"}, {"%YAML 1.2\n---\na", Y, "\"a\""}, {"# c\na: 1", Y, "{\"a\":1}"}, {"# c\n{a: b}", Y, "{\"a\":\"b\"}"}, {"# c\n[a, b]", Y, "[\"a\",\"b\"]"},
	{"&x a: *x", Y, 0}, {"!!str 5", Y, "\"5\""}, {"|\n a\n", Y, "\"a\\n\""}, {"? a\n: b", Y, "{\"a\":\"b\"}"}, {"<<: {a: 1}", Y, "{\"a\":1}"}, {"a:\r\n  - b\r\n", Y, "{\"a\":[\"b\"]}"}, {"# c\nhello", Y, "\"hello\""},
	/* TOML */
	{"a = 1", T, "{\"a\":1}"}, {"--- = 1", T, "{\"---\":1}"}, {"- = 1", T, "{\"-\":1}"}, {"a=1", T, "{\"a\":1}"}, {"\"a: b\" = 1", T, "{\"a: b\":1}"}, {"a.b = \"x: y; z\"", T, "{\"a\":{\"b\":\"x: y; z\"}}"}, {"# c\n\na = 1 # x;", T, "{\"a\":1}"}, {"# c", T, "{}"}, {"a = 1 # x; y", T, "{\"a\":1}"},
	{"a = [\n 1, # ;\n 2 ]", T, "{\"a\":[1,2]}"}, {"a = { b = 1 }", T, "{\"a\":{\"b\":1}}"}, {"a = { b = 1, c = 2 }", T, "{\"a\":{\"b\":1,\"c\":2}}"}, {"a = \"\"\"x\n\"y;\" z\"\"\"", T, "{\"a\":\"x\\n\\\"y;\\\" z\"}"}, {"a = 'x;'", T, "{\"a\":\"x;\"}"},
	{"[name]\na = 1", T, "{\"name\":{\"a\":1}}"}, {"[a.b]\n[c]", T, "{\"a\":{\"b\":{}},\"c\":{}}"}, {"[[x]] # c\ny = 1", T, "{\"x\":[{\"y\":1}]}"}, {"[ a . \"b c\" ]\r\nd = 1", T, "{\"a\":{\"b c\":{\"d\":1}}}"}, {"[\"a\".b]\nc=1", T, "{\"a\":{\"b\":{\"c\":1}}}"}, {"[\"a\"]\n\n[\"b\"]\nc = 1", T, "{\"a\":{},\"b\":{\"c\":1}}"}, {"[1]\na = 1", T, "{\"1\":{\"a\":1}}"}, {"# c\n[name]", T, "{\"name\":{}}"}, {"[name] # c", T, "{\"name\":{}}"},
	/* NeXTSTEP */
	{"{ a = 1; }", N, "{\"a\":\"1\"}"}, {"{ \"a b\" /* c */ = (x); }", N, "{\"a b\":[\"x\"]}"}, {"{a;}", N, "{\"a\":\"a\"}"}, {"(a, b)", N, "[\"a\",\"b\"]"}, {"// !$*UTF8*$!\n{\n}\n", N, "{}"}, {"// !$*UTF8*$!\nabc", N, "\"abc\""},
	{"<0fbd 77>", N, "{\"CF$Data\":\"D713\"}"}, {"<>", N, "{\"CF$Data\":\"\"}"}, {"<*I5>", N, "5"}, {"/* c */\n\"a\" = \"b\";", N, "{\"a\":\"b\"}"}, {"\"a\" = \"b\";", N, "{\"a\":\"b\"}"}, {"a = b;", N, "{\"a\":\"b\"}"}, {"\"a\";", N, "{\"a\":\"a\"}"}, {"\"a\" =\n \"b\";", N, "{\"a\":\"b\"}"},
	{"a = { b = 1; };", N, "{\"a\":{\"b\":\"1\"}}"}, {"a = {\n b = \"x,\";\n};", N, "{\"a\":{\"b\":\"x,\"}}"}, {"a = (1, 2);", N, "{\"a\":[\"1\",\"2\"]}"}, {"a = <00>;", N, "{\"a\":{\"CF$Data\":\"AA==\"}}"},
	};

TEST(table) {
	for (unsigned i = 0; i < sizeof rows / sizeof *rows; ++i) {
		const Row *r = &rows[i]; int n = (int)strlen(r->in);
		char *exact = malloc(n ? n : 1); memcpy(exact, r->in, n);              /* no zero at the end, so that a read past the end is seen */
		uhuge fmt = CodaAny_Detect(n, exact); ++t_checks;
		if (fmt != r->fmt) { ++t_failed; t_cur_failed = 1; printf("  FAIL row %u: \"%s\" is taken for %llx, not %llx\n", i, r->in, fmt, r->fmt); }
		PList_set_lastLoadType(0);
		cleanO Obj o = CodaAny_FromBlock(n, exact, 0); free(exact);
		if (r->want) { CHECK_STR(o ? J(o) : "ERR", r->want); if (strcmp(o ? J(o) : "ERR", r->want)) printf("    (row %u: \"%s\" error: %s)\n", i, r->in, OError() ? OError() : "none"); }
		if (o) CHECK(PList_lastLoadType() == (huge)fmt);
		/* what CodaP_FromBlock loads in full must load the same here */
		cleanO Obj old = CodaP_FromBlock(n, (pointer)r->in, PLIST_NoTrailing);
		if (old) { char *want = strdup(J(old)); CHECK_STR(o ? J(o) : "ERR", want); free(want); }
		}
	}

/* everything the writers make is found again, whatever the value is */
TEST(own_files) {
	static const char *values[] = {"{}", "[]", "[1,2]", "[[1]]", "[[\"a\"],[\"b\"]]", "{\"a\":1}", "{\"a = b\":{\"c: d\":\"e;\"}}", "{\"a\":{\"b\":{\"c\":[]}}}", "{\"\":\"\"}", "{\"#\":\"#\"}", "{\"/*\":\"//\"}", "{\"a\":[{\"b\":1},{\"b\":2}]}", "{\"name\":{\"x\":\"y\"}}",
		"{\"a\":\"line 1;\\nline = 2\\n\"}", "{\"[x]\":[true,false]}", "{\"<a>\":{\"CF$Data\":\"AQID\"}}", "{\"---\":\"- a\"}", "[{\"a\":1}]", "[[[]]]", "[\"a: b\",\"c = d\"]"};
	static const uhuge fmts[] = {PLIST_Coda_C, PLIST_Apple, PLIST_Binary, PLIST_Json, PLIST_Json | JSON_Pretty, PLIST_Yaml, PLIST_Toml, PLIST_NextStep};
	int tomls = 0;
	for (unsigned i = 0; i < sizeof values / sizeof *values; ++i) for (unsigned k = 0; k < sizeof fmts / sizeof *fmts; ++k) {
		cleanO Obj o = L(values[i], 0); CHECK(o); if (!o) continue;
		cleanO FileMem fm = FileMem_Open(NULL);
		if (!CodaAny_toStream(fm, o, fmts[k] | PLIST_ObjectStream)) { CHECK(fmts[k] == PLIST_Toml && *values[i] == '['); continue; }   /* TOML has only tables at the top */
		cleanO Data d = FileMem_ToData(fm); uhuge fmt = PList_formats(fmts[k]);
		if (fmt == PLIST_Toml) { ++tomls; if (!strcmp(values[i], "{}") || sizeO(d) == 0) continue; }                                      /* an empty file */
		cleanO Obj b = CodaAny_FromBlock((int)sizeO(d), d, 0); CHECK(b);
		if (!b || PList_lastLoadType() != (huge)fmt) { ++t_failed; t_cur_failed = 1; printf("  FAIL %s in format %llx:\n%.*s\n", values[i], fmt, (int)sizeO(d), (char *)d); continue; }
		if (fmt == PLIST_NextStep) continue;                                                                                               /* its numbers are strings */
		char *want = strdup(J(o)); CHECK_STR(J(b), want); free(want);
		}
	CHECK(tomls > 9);
	}

TEST(format_flags) {
	CHECK(refused("a: 1", T | N, "YAML was not allowed")); CHECK(refused("a = 1", Y | J_, "TOML was not allowed")); CHECK(refused("(1)", Y | T, "NeXTSTEP was not allowed")); CHECK(refused("a: 1", J_, "YAML was not allowed"));
	CHECK(refused("<plist version=\"1.0\"><true/></plist>", Y | T, "XML was not allowed")); CHECK(refused("bplist00xxxxxxxx", Y | T, "binary was not allowed")); CHECK(refused("{}", PLIST_Apple | N, "JSON was not allowed"));
	CHECK(refused("<plist version=\"1.0\"><true/></plist>", PLIST_Coda_C | Y, "APPLE XML was not allowed"));
	cleanO Obj a = F("{a: hello}", Y);      CHECK_STR(a ? J(a) : "ERR", "{\"a\":\"hello\"}");        /* only one format, so it is not guessed */
	cleanO Obj b = F("[name]", T);          CHECK_STR(b ? J(b) : "ERR", "{\"name\":{}}");
	cleanO Obj c = F("hello", N);           CHECK_STR(c ? J(c) : "ERR", "\"hello\"");
	cleanO Obj d = F("", T);                CHECK_STR(d ? J(d) : "ERR", "{}");
	cleanO Obj e = F("{a: hello}", Y | T);  CHECK_STR(e ? J(e) : "ERR", "{\"a\":\"hello\"}");        /* JSON is not allowed, so it must be YAML */
	cleanO Obj f = F("a = 1", Y | T);       CHECK_STR(f ? J(f) : "ERR", "{\"a\":1}"); CHECK(PList_lastLoadType() == PLIST_Toml);
	CHECK(refused("a: 1", BIT63, "bad flags")); CHECK(refused("a = 1\na = 2", 0, "TOML line 2")); CHECK(refused("a: 1\na: 2", PLIST_Strict, "YAML line 2")); CHECK(refused("(1) x", PLIST_NoTrailing, "NeXTSTEP line 1"));
	CHECK(!CodaAny_FromBlock(0, NULL, 0)); CHECK(!CodaAny_FromBlock(-1, "a", 0)); CHECK(CodaAny_Detect(0, NULL) == PLIST_Json);
	}

TEST(saving) {
	cleanO Obj o = L("{\"a\":1}", 0);
	char path[300]; if (!t_temp(path, sizeof path)) return;
	static const uhuge fmts[] = {PLIST_Coda_C, PLIST_Apple, PLIST_Binary, PLIST_Json, PLIST_Yaml, PLIST_Toml, PLIST_NextStep};
	for (unsigned k = 0; k < sizeof fmts / sizeof *fmts; ++k) {
		CHECK(CodaAny_save(path, o, fmts[k])); cleanO Obj b = CodaAny_Load(path, 0); CHECK(b); CHECK(PList_lastLoadType() == (huge)fmts[k]);
		cleanO Obj c = CodaAny_Load(path, fmts[k]); CHECK(c);
		}
	CHECK(CodaAny_save(path, o, 0)); cleanO Obj b = CodaAny_Load(path, J_); CHECK(b);
	CHECK(!CodaAny_save(path, o, Y | T)); CHECK(!CodaAny_save(path, o, Y | J_));
	CHECK(!CodaP_save(path, o, Y)); CHECK(OError() && strstr(OError(), "bad flags"));   /* the older function refuses the new flags, and does not write JSON */
	/* C source is only saved; its function is named after the file */
	CHECK(CodaAny_save(path, o, PLIST_CSource)); cleanO Data c = Data_FromFile(path); char want[64]; snprintf(want, sizeof want, "Obj %s_plist(void) {\n", strrchr(path, '/') + 1); CHECK(c && has(c, want));
	CHECK(!CodaAny_save(path, o, PLIST_CSource | PLIST_Json)); CHECK(!CodaP_save(path, o, PLIST_CSource));
	cleanO FileMem fm = FileMem_Open(NULL); CHECK(CodaAny_toStream(fm, o, PLIST_CSource | PLIST_ObjectStream)); cleanO Data m = FileMem_ToData(fm); CHECK(has(m, "Obj new_plist(void) {\n"));
	CHECK(refused("{}", PLIST_CSource, "can only be saved")); cleanO Obj j = F("{}", PLIST_CSource | PLIST_Json); CHECK(j); CHECK(refused("a: 1", PLIST_CSource | PLIST_Json, "YAML was not allowed"));
	unlink(path); CHECK(!CodaAny_Load(path, 0));
	}

/* every start of every row, and rows with a changed character: nothing may read past the end, crash or leak */
TEST(damaged_text) {
	static const char pool[] = " \n\t#/*'\"<>()[]{}=:;,.-a1\\\xEF";
	for (unsigned i = 0; i < sizeof rows / sizeof *rows; ++i) for (int n = (int)strlen(rows[i].in), k = 1; k <= n; ++k) for (int c = -1; c < (int)sizeof pool; ++c) {
		char *m = malloc(k); memcpy(m, rows[i].in, k); if (c >= 0) m[k - 1] = pool[c];
		uhuge fmt = CodaAny_Detect(k, m); if (!PList_oneFormat(fmt)) CHECK(!"one format");
		cleanO Obj o = CodaAny_FromBlock(k, m, 0); (void)o; free(m);
		}
	CHECK(1);
	}

/* The functions of one format take their own flag, as the older ones do, and refuse the flag of another format. */
TEST(own_format_flag) {
	static const struct { uhuge fmt; const char *text; Obj (*load)(int, pointer, uhuge); Obj (*save)(Obj, Obj, uhuge); } fs[] = {
		{ PLIST_Yaml, "a: b", Yaml_FromBlock, Yaml_toStream }, { PLIST_Toml, "a = 'b'", Toml_FromBlock, Toml_toStream },
		{ PLIST_NextStep, "{ a = b; }", NextStep_FromBlock, NextStep_toStream } };
	for (int k = 0; k < 3; ++k) {
		uhuge fmt = fs[k].fmt, sets[] = { 0, fmt, fmt | PLIST_Json, fmt | PLIST_Strict };
		for (int j = 0; j < 4; ++j) {
			PList_set_lastLoadType(0);
			cleanO Obj o = fs[k].load((int)strlen(fs[k].text), (pointer)fs[k].text, sets[j]);
			CHECK_STR(o ? J(o) : "ERR", "{\"a\":\"b\"}"); CHECK(PList_lastLoadType() == (huge)fmt);
			cleanO FileMem fm = FileMem_Open(NULL);
			CHECK(!o || !fs[k].save(fm, o, PLIST_ObjectStream | sets[j]) == (j == 2));          /* a writer takes one format */
			}
		cleanO Obj n = fs[k].load((int)strlen(fs[k].text), (pointer)fs[k].text, PLIST_Json); CHECK(!n);
		}
	cleanO Obj o = F("{}", 0); cleanO FileMem fm = FileMem_Open(NULL);
	CHECK(CSource_toStream(fm, o, "f", PLIST_ObjectStream | PLIST_CSource)); CHECK(!CSource_toStream(fm, o, "f", PLIST_ObjectStream | PLIST_Yaml));
	}

/* UTF-16 text with a byte order mark: property lists only.  be: the byte order; the text is ASCII but for ~, a 16-bit unit of its own. */
static Data wide(const char *text, int be, int unit) {
	int n = (int)strlen(text); unsigned char *b = malloc(2 * n + 2);
	for (int i = -1; i < n; ++i) { int u = i < 0 ? 0xFEFF : text[i] == '~' ? unit : text[i]; b[2 * i + 3 - be] = (unsigned char)(u >> 8); b[2 * i + 2 + be] = (unsigned char)u; }
	Data d = Data_NewBlock(NULL, 2 * n + 2, b); free(b); return d;
	}
typedef Obj (*Loader)(int, pointer, uhuge);
static const char *WJ(const char *text, int unit, uhuge flags, Loader load) {                /* the JSON, the same in both byte orders */
	static char b[2][300];
	for (int be = 0; be < 2; ++be) { cleanO Data d = wide(text, be, unit); cleanO Obj o = load((int)sizeO(d), d, flags); snprintf(b[be], sizeof b[be], "%s", o ? J(o) : "ERR"); }
	return strcmp(b[0], b[1]) ? "(the byte orders differ)" : b[0];
	}
TEST(utf16) {
	const char *s = "/* c */\r\n\"k~\" = \"a\r\nb\";\r\n", *sj = "{\"k\xC3\xA9\":\"a\\r\\nb\"}";
	CHECK_STR(WJ(s, 0xE9, 0, NextStep_FromBlock), sj); CHECK_STR(WJ(s, 0xE9, PLIST_Stricter, NextStep_FromBlock), sj); CHECK_STR(WJ(s, 0xE9, 0, CodaAny_FromBlock), sj); CHECK_STR(WJ(s, 0xE9, PLIST_NextStep | PLIST_Json, CodaAny_FromBlock), sj);
	CHECK_STR(WJ("\"~~\"", 0x4E2D, 0, NextStep_FromBlock), "\"\xE4\xB8\xAD\xE4\xB8\xAD\"");
	static const char *head[] = { "", "<?xml version=\"1.0\"?>", "<?xml version=\"1.0\" encoding=\"UTF-16\"?>", "<?xml version='1.0' encoding='utf-16' standalone='yes'?>", "<?xml version=\"1.0\" encoding=\"UTF-8\"?>" };
	static const Loader xml[] = { PList_FromBlock, CodaP_FromBlock, CodaAny_FromBlock };
	for (unsigned i = 0; i < sizeof head / sizeof *head; ++i) for (int k = 0; k < 3; ++k) {
		char t[200]; snprintf(t, sizeof t, "%s<plist><string>~</string></plist>", head[i]);
		CHECK_STR(WJ(t, 0xE9, PLIST_Stricter, xml[k]), "\"\xC3\xA9\""); CHECK_STR(WJ(t, 0xE9, PLIST_Apple, xml[k]), "\"\xC3\xA9\""); CHECK_STR(WJ(t, 0xE9, PLIST_Json, k ? xml[k] : PList_FromBlock), "ERR");
		}
	CHECK_STR(WJ("<?xml version='1.0' encoding='latin1'?><plist><string>~</string></plist>", 0xE9, 0, PList_FromBlock), "ERR");
	CHECK(refused("<?xml version='1.0' encoding='UTF-16'?><plist><dict/></plist>", 0, "encoding"));         /* it says so, but is not */
	/* a surrogate pair */
	unsigned char pair[] = { 0xFF, 0xFE, '"', 0, 0x3D, 0xD8, 0x00, 0xDE, '"', 0, 0, 0 };
	cleanO Obj p = NextStep_FromBlock(sizeof pair, pair, 0); CHECK(p); CHECK_STR(p ? (char *)p : "", "\xF0\x9F\x98\x80");   /* and a NUL at the end */
	/* what is not text */
	CHECK_STR(WJ("\"~\"", 0xD83D, 0, NextStep_FromBlock), "ERR"); CHECK(strstr(OError(), "surrogate")); CHECK_STR(WJ("\"~\"", 0xDE00, 0, CodaAny_FromBlock), "ERR"); CHECK(strstr(OError(), "surrogate"));
	CHECK_STR(WJ("\"a~\"", 0, 0, NextStep_FromBlock), "ERR"); CHECK(strstr(OError(), "offset 6")); CHECK_STR(WJ("<plist><string>~</string></plist>", 0, 0, CodaP_FromBlock), "ERR");
	CHECK_STR(WJ("~{}", 0xFEFF, 0, NextStep_FromBlock), "ERR");                                      /* two marks */
	CHECK(!NextStep_FromBlock((int)sizeof pair - 1, pair, 0)); CHECK(strstr(OError(), "odd")); CHECK(!CodaP_FromBlock(3, "\xFF\xFE<", 0)); CHECK(!CodaAny_FromBlock(2, "\xFF\xFE", 0)); CHECK(!NextStep_FromBlock(2, "\xFE\xFF", 0)); CHECK(!CodaAny_FromBlock(1, "\xFF", 0));
	CHECK(!NextStep_FromBlock(12, "\xFF\xFE\0\0{\0\0\0}\0\0\0", 0));                                  /* UTF-32 */
	/* the other formats must be UTF-8 */
	static const char *no[] = { "[1]", "{\"a\": 1}", "a: b", "a = 1", "", "// c" };
	for (unsigned i = 0; i < sizeof no / sizeof *no; ++i) { CHECK_STR(WJ(no[i], 0, 0, CodaAny_FromBlock), "ERR"); CHECK(strstr(OError(), "UTF-16")); CHECK_STR(WJ(no[i], 0, 0, CodaP_FromBlock), "ERR"); CHECK(strstr(OError(), "UTF-16")); }
	static const uhuge one[] = { PLIST_Json, PLIST_Yaml, PLIST_Toml, PLIST_INI };
	for (int i = 0; i < 4; ++i) CHECK_STR(WJ("a = 1", 0, one[i], CodaAny_FromBlock), "ERR");
	/* the format is told, and no error is left behind */
	static const struct { const char *text; uhuge fmt; } fs[] = { { "\"a\" = \"b\";", N }, { "{ a = b; }", N }, { "<plist/>", A }, { "[1]", J_ }, { "a: b", Y }, { "\"~\"", N } };
	for (unsigned i = 0; i < sizeof fs / sizeof *fs; ++i) { cleanO Data d = wide(fs[i].text, i & 1, 0xD800); OErrorSet(NULL); CHECK(CodaAny_Detect((int)sizeO(d), d) == fs[i].fmt); CHECK(!OError()); }
	/* no byte is read past the end */
	for (int cut = 0; cut <= 20; ++cut) { cleanO Data d = wide("{a=\"~\";}", cut & 1, 0xE9); if (cut > (int)sizeO(d)) break; char *b = malloc(cut + !cut); memcpy(b, d, cut); Obj o = CodaAny_FromBlock(cut, b, 0); if (o) freeO(o); free(b); }
	}

int main(void) { RUN(utf16); RUN(table); RUN(own_files); RUN(format_flags); RUN(saving); RUN(damaged_text); RUN(own_format_flag); SUMMARY(); }
