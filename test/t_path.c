/* Keypaths: PList_getPath, PList_takePath, PList_removePath. */
#include "test.h"

#define ERR(text) do { CHECK(OError() != NULL); if (OError()) CHECK_STR((char *)OError(), text); OErrorSet(NULL); } while (0)

static Obj sample(void) {
	return L("{servers:[{name:'a',port:80},{name:'b'}],'a/b':1,'m\\\\n':2,'\\\\/':3,'~1':4,'':{'':5},n:[null,7],s:'text'}", PLIST_Json);
	}
/* The JSON of what is at the path, or "none" */
static const char *at(Obj root, const char *path) { Obj o = PList_getPath(root, path); return o ? J(o) : "none"; }

TEST(get) {
	cleanO Obj o = sample();  CHECK(o);  if (!o) return;
	CHECK(PList_getPath(o, "/") == o);
	CHECK_STR(at(o, "/servers/0/port"), "80");
	CHECK_STR(at(o, "/servers/1"), "{\"name\":\"b\"}");
	CHECK_STR(at(o, "/servers/01/name"), "\"b\"");
	CHECK(PList_getPath(o, "/servers") == Dictionary_subKey(o, "servers"));     /* borrowed, not a copy */
	OErrorSet(NULL);
	CHECK(!PList_getPath(o, "/servers/2"));            ERR("path(/servers/2): bad index '2' for an array of 2");
	CHECK(!PList_getPath(o, "/nope"));                 ERR("path(/nope): no key 'nope'");
	CHECK(!PList_getPath(o, "/nope/0"));               ERR("path(/nope/0): no key 'nope'");
	CHECK(!PList_getPath(o, "/s/0"));                  ERR("path(/s/0): no container to look up '0' in");
	CHECK(!PList_getPath(o, "servers"));               ERR("path(servers): must start with a slash");
	CHECK(!PList_getPath(o, ""));                      ERR("path(): must start with a slash");
	CHECK(!PList_getPath(o, NULL));                    ERR("path: no path");
	CHECK(!PList_getPath(NULL, "/a"));                 ERR("path: no plist");
	const char *bad[] = { "-1", "+", "", "1x", " 1", "0x1", "4294967296", "18446744073709551616", "99999999999999999999999999999999" };
	for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) {
		char path[80];  snprintf(path, sizeof path, "/servers/%s", bad[i]);
		CHECK(!PList_getPath(o, path));  CHECK(OError() && strstr(OError(), "bad index"));
		}
	}

TEST(get_null) {                                                /* a null in an array is found: no object, and no error */
	cleanO Array a = newO(Array);  Array_addObject(a, NULL);
	Error_F("old");  CHECK(!PList_getPath(a, "/0"));  CHECK(!OError());
	CHECK(!PList_getPath(a, "/0/x"));  ERR("path(/0/x): '0' is null, not a container");
	CHECK(!PList_takePath(a, "/0/x", Huge_Value(1)));  CHECK(OError() != NULL);  OErrorSet(NULL);
	CHECK(!PList_removePath(a, "/0/x"));  CHECK(OError() != NULL);
	}

TEST(slash_and_backslash) {
	cleanO Obj o = sample();  CHECK(o);  if (!o) return;
	CHECK_STR(at(o, "/a\\/b"), "1");
	CHECK_STR(at(o, "/m\\\\n"), "2");
	CHECK_STR(at(o, "/\\\\\\/"), "3");                           /* a backslash, then a slash */
	CHECK_STR(at(o, "/~1"), "4");                                /* a ~ is an ordinary character */
	CHECK_STR(at(o, "//"), "5");                                 /* empty keys */
	CHECK(PList_takePath(o, "/x\\/y\\\\", Huge_Value(9)));
	Obj x = Dictionary_subKey(o, "x/y\\");  CHECK(x && isa_(x, Huge) && *(Huge)x == 9);
	CHECK(PList_takePath(o, "/x\\\\/z", Huge_Value(9)) == false);  ERR("path(/x\\\\/z): no key 'x\\'");      /* \\ and then a slash that ends the key */
	CHECK(PList_removePath(o, "/x\\/y\\\\"));  CHECK(!Dictionary_subKey(o, "x/y\\"));
	CHECK(!PList_getPath(o, "/m\\n"));  ERR("path(/m\\n): a \\ must be followed by / or \\");
	const char *bad[] = { "/a\\", "/\\", "/a\\\\\\", "/s\\ ", "/\\a/b" };
	for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) {
		CHECK(!PList_getPath(o, bad[i]));  CHECK(OError() && strstr(OError(), "must be followed"));  OErrorSet(NULL);
		CHECK(!PList_takePath(o, bad[i], Huge_Value(1)));  CHECK(OError() != NULL);  OErrorSet(NULL);
		CHECK(!PList_removePath(o, bad[i]));  CHECK(OError() != NULL);
		}
	}

TEST(take) {
	cleanO Obj o = L("{a:[1,2],b:{}}", PLIST_Json);  CHECK(o);  if (!o) return;
	CHECK(PList_takePath(o, "/b/c", Char_Value("new")));
	CHECK(PList_takePath(o, "/b/c", Char_Value("newer")));
	CHECK(PList_takePath(o, "/a/0", Huge_Value(10)));
	CHECK(PList_takePath(o, "/a/2", Huge_Value(3)));             /* the count appends, and so does + */
	CHECK(PList_takePath(o, "/a/+", newO(Dictionary)));
	CHECK(PList_takePath(o, "/a/3/+", Huge_Value(5)));           /* in a dictionary + is a key */
	CHECK_STR(J(o), "{\"a\":[10,2,3,{\"+\":5}],\"b\":{\"c\":\"newer\"}}");
	cleanO Char mine = Char_Value("mine");
	CHECK(PList_takePath(o, "/b/c", keepO(mine)));  CHECK(PList_getPath(o, "/b/c") == mine);
	CHECK(PList_takePath(o, "/b/c", NULL));  CHECK_STR(at(o, "/b"), "{}");        /* as Dictionary_takeKey */
	CHECK(PList_takePath(o, "/a", NULL));  CHECK_STR(J(o), "{\"b\":{}}");
	cleanO Array a = newO(Array);  CHECK(PList_takePath(a, "/+", NULL));  CHECK(Array_count(a) == 1);
	}

TEST(take_fails) {                                              /* the object is released (or RUN counts a leak), and nothing changes */
	cleanO Obj o = sample();  CHECK(o);  if (!o) return;
	char before[400];  snprintf(before, sizeof before, "%s", J(o));
	const char *bad[] = { "/", "", "x", "/nope/x", "/servers/3", "/servers/-1", "/servers/x", "/s/x", "/servers/0/port/x", "/servers/+/x", NULL };
	for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) {
		OErrorSet(NULL);  CHECK(!PList_takePath(o, bad[i], Char_Value("lost")));  CHECK(OError() != NULL);
		}
	CHECK(!PList_takePath(NULL, "/a", Char_Value("lost")));
	CHECK_STR(J(o), before);
	}

TEST(remove_item) {
	cleanO Obj o = sample();  CHECK(o);  if (!o) return;
	CHECK(PList_removePath(o, "/servers/0/port"));  CHECK_STR(at(o, "/servers/0"), "{\"name\":\"a\"}");
	CHECK(PList_removePath(o, "/servers/0"));       CHECK_STR(at(o, "/servers"), "[{\"name\":\"b\"}]");
	Error_F("old");  CHECK(!PList_removePath(o, "/servers/0/port"));  CHECK(!OError());      /* not there: false, and no error */
	const char *bad[] = { "/", "", "/servers/1", "/servers/+", "/nope/x", "/s/x", NULL };
	for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) { OErrorSet(NULL);  CHECK(!PList_removePath(o, bad[i]));  CHECK(OError() != NULL); }
	}

TEST(keyword) {
	cleanO Array a = newO(Array);
	Array_takeObject(a, Keyword_TakeItem("!Ref", L("[1]", PLIST_Json)));
	CHECK_STR(at(a, "/0/0/0"), "1");
	CHECK(PList_takePath(a, "/0/0/+", Huge_Value(2)));  CHECK_STR(at(a, "/0/0"), "[1,2]");
	CHECK(PList_takePath(a, "/0/0", Huge_Value(3)));    CHECK_STR(at(a, "/0/0"), "3");
	CHECK(!PList_getPath(a, "/0/1"));  CHECK(!PList_takePath(a, "/0/1", Huge_Value(4)));  CHECK(!PList_removePath(a, "/0/0"));
	CHECK(OError() && strstr(OError(), "remove the Keyword"));
	}

TEST(long_paths) {                                              /* 20,000 levels, and a key of 100,000 characters */
	enum { DEEP = 20000, LONG = 100000 };
	Array top = newO(Array), a = top;
	for (int i = 0; i < DEEP; ++i) { Array b = newO(Array);  Array_takeObject(a, b);  a = b; }
	char *path = malloc(2 * DEEP + 1);  for (int i = 0; i < DEEP; ++i) memcpy(path + 2 * i, "/0", 2);  path[2 * DEEP] = 0;
	CHECK(PList_getPath(top, path) == a);
	free(path);  freeO(top);
	char *key = malloc(LONG + 2);  memset(key, 'k', LONG + 1);  key[0] = '/';  key[LONG + 1] = 0;
	cleanO Dictionary d = newO(Dictionary);
	CHECK(PList_takePath(d, key, Huge_Value(1)));  CHECK(Dictionary_subKey(d, key + 1) != NULL);  CHECK(PList_removePath(d, key));
	CHECK(!PList_getPath(d, key));  CHECK(OError() && strlen(OError()) < 200);
	free(key);
	}

int main(void) {
	RUN(get);
	RUN(get_null);
	RUN(slash_and_backslash);
	RUN(take);
	RUN(take_fails);
	RUN(remove_item);
	RUN(keyword);
	RUN(long_paths);
	SUMMARY();
	}
