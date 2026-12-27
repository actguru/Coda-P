/* Round trips: random object graphs written and reloaded in every format.  Fixed seeds, so a failure repeats.
   Apple XML, Coda-C XML and binary must reproduce the graph exactly.  JSON is lossy (integral reals become integers,
   -0.0 and NaN/Inf do not survive), so for JSON only a second write is compared: load(write(x)) must write the same bytes. */
#include "test.h"
#include <math.h>
#define t_isa(o,C) (!strcmp(kindO(o),#C))    /* local helper; named so it cannot clash with a macro from coda-c.h */
static unsigned long long rs=88172645463325252ULL;
static unsigned rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return (unsigned)(rs>>11); }
static char *rstr(int utf){ // random valid UTF-8 string, no NUL
	static char b[600]; int n=rnd()%40,p=0;
	static const char *sp[]={"<",">","&","\"","'","]]>","&amp;","\\","/","\t","\n","\r"," ","<!--","%s","\\u0041","{","}","[","]",",",":"};
	while(n--&&p<500){ int k=rnd()%10;
		if(k<4){ b[p++]=32+rnd()%95; }
		else if(k<6){ const char *s=sp[rnd()%(sizeof sp/sizeof*sp)]; int l=strlen(s); memcpy(b+p,s,l); p+=l; }
		else if(k==6&&utf){ int c=0x80+rnd()%0x780; b[p++]=0xC0|(c>>6); b[p++]=0x80|(c&63); }
		else if(k==7&&utf){ int c=0x800+rnd()%0xF000; if(c>=0xD800&&c<=0xDFFF) c=0xE000; b[p++]=0xE0|(c>>12); b[p++]=0x80|((c>>6)&63); b[p++]=0x80|(c&63); }
		else if(k==8&&utf){ int c=0x10000+rnd()%0x100000; b[p++]=0xF0|(c>>18); b[p++]=0x80|((c>>12)&63); b[p++]=0x80|((c>>6)&63); b[p++]=0x80|(c&63); }
		else if(k==9){ b[p++]=1+rnd()%31; } else b[p++]='a'+rnd()%26; }
	b[p]=0; return b; }
static double rreal(void){ switch(rnd()%8){ case 0: return 0.0; case 1: return -0.0; case 2: return 1e308*(rnd()&1?1:-1)*(1+rnd()%9)/10; case 3: return 4.9e-324*(1+rnd()%1000); case 4: return (double)(int)rnd(); case 5: return rnd()/4294967296.0; case 6: return ldexp((double)rnd()*rnd(),(int)(rnd()%2000)-1000); default: return 0.1*(int)(rnd()%100); } }
static char *rdate(void){ static char b[40]; int y=1902+rnd()%8000,m=1+rnd()%12,d=1+rnd()%28; snprintf(b,sizeof b,"%04d-%02d-%02dT%02d:%02d:%02dZ",y,m,d,rnd()%24,rnd()%60,rnd()%60); return b; }
static Obj gen(int depth,int utf){
	int k=rnd()%(depth>3?7:10);
	switch(k){
	case 0: return Char_Value(rstr(utf));
	case 1: { huge v; switch(rnd()%5){ case 0: v=0; break; case 1: v=(huge)rnd()-2147483648LL; break; case 2: v=9223372036854775807LL; break; case 3: v=(-9223372036854775807LL-1); break; default: v=(huge)(((unsigned long long)rnd()<<32)|rnd()); } return Huge_Value(v); }
	case 2: return Real_Value(rreal());
	case 3: return Bool_Value(rnd()&1);
	case 4: { int n=rnd()%300; unsigned char b[300]; for(int i=0;i<n;++i) b[i]=rnd(); return Data_NewBlock(0,n,b); }
	case 5: return DateString_Value(rdate());
	case 6: return Char_Value(rstr(utf));
	case 7: case 8: { Array a=newO(Array); int n=rnd()%6; while(n--) Array_takeObject(a,gen(depth+1,utf)); return a; }
	default: { Dictionary d=newO(Dictionary); int n=rnd()%6; while(n--){ char *k=strdup(rstr(utf)); if(!*k) { free(k); continue; } Dictionary_takeKey(d,k,gen(depth+1,utf)); free(k); } return d; } } }
enum { WHYSIZE=300 };                                            /* the size of every why buffer */
static int same(Obj a,Obj b,char *why){
	if(t_isa(a,Dictionary)){ if(!t_isa(b,Dictionary)){ strcpy(why,"dict vs other"); return 0; }
		int n=Dictionary_count(a); if(n!=Dictionary_count(b)){ snprintf(why,WHYSIZE,"dict count %d vs %d",n,Dictionary_count(b)); return 0; }
		cleanC Pointer v=Dictionary_AllKeysC(a); char **kv=(char**)v; for(int j=0;j<n;++j){ Obj x=Dictionary_subKey(a,kv[j]),y=Dictionary_subKey(b,kv[j]); if(!y){ snprintf(why,WHYSIZE,"key missing [%.30s]",kv[j]); return 0; } if(!same(x,y,why)) return 0; } return 1; }
	if(t_isa(a,Array)){ if(!t_isa(b,Array)){ strcpy(why,"array vs other"); return 0; } int n=Array_count(a); if(n!=Array_count(b)){ strcpy(why,"array count"); return 0; } for(int j=0;j<n;++j) if(!same(Array_subInt(a,j),Array_subInt(b,j),why)) return 0; return 1; }
	if(t_isa(a,DateString)){ if(!t_isa(b,DateString)&&!t_isa(b,Char)){ strcpy(why,"date vs other"); return 0; } if(strcmp((char*)a,(char*)b)){ snprintf(why,WHYSIZE,"date %s vs %s",(char*)a,(char*)b); return 0; } return 1; }
	if(t_isa(a,Char)){ if(!t_isa(b,Char)){ strcpy(why,"string vs other"); return 0; } if(strcmp((char*)a,(char*)b)){ snprintf(why,WHYSIZE,"string differs [%.40s] vs [%.40s]",(char*)a,(char*)b); return 0; } return 1; }
	if(t_isa(a,Huge)){ if(!t_isa(b,Huge)){ snprintf(why,WHYSIZE,"huge vs other (%lld)",(long long)*(Huge)a); return 0; } if(*(Huge)a!=*(Huge)b){ snprintf(why,WHYSIZE,"huge %lld vs %lld",(long long)*(Huge)a,(long long)*(Huge)b); return 0; } return 1; }
	if(t_isa(a,Real)){ if(!t_isa(b,Real)){ snprintf(why,WHYSIZE,"real vs other (%.17g)",*(double*)a); return 0; } double x=*(double*)a,y=*(double*)b; if(memcmp(&x,&y,8)){ snprintf(why,WHYSIZE,"real %.17g vs %.17g",x,y); return 0; } return 1; }
	if(t_isa(a,Bool)){ if(!t_isa(b,Bool)||*(Bool)a!=*(Bool)b){ strcpy(why,"bool"); return 0; } return 1; }
	if(t_isa(a,Data)){ if(!t_isa(b,Data)){ strcpy(why,"data vs other"); return 0; } if(Data_count(a)!=Data_count(b)||memcmp(a,b,Data_count(a))){ strcpy(why,"data bytes"); return 0; } return 1; }
	strcpy(why,"unknown leaf"); return 0; }
static Data wr(Obj o,huge f){ FileMem fm=FileMem_Open(0); Obj r=CodaP_toStream(fm,o,PLIST_ObjectStream|f); Data d=r?FileMem_ToData(fm):0; freeO(fm); return d; }
static int run(const char *name, huge fmt, int n, int exact) {
	int bad = 0;
	for (int i = 0; i < n; ++i) {
		rs ^= (unsigned long long)i * 0x9E3779B97F4A7C15ULL; rnd();
		Obj g = gen(0, 1);
		if (!t_isa(g, Dictionary) && !t_isa(g, Array)) { Array a = newO(Array); Array_takeObject(a, g); g = a; }
		Data d = wr(g, fmt);
		if (!d) { if (!(fmt & PLIST_Json)) { ++bad; printf("  [%s] case %d: write failed: %.100s\n", name, i, OError() ? (char *)OError() : ""); } freeO(g); continue; }
		Obj r = CodaP_FromBlock((int)sizeO(d), d, fmt & PLIST_FORMATS);
		if (!r) { ++bad; printf("  [%s] case %d: reload failed: %.100s\n", name, i, OError() ? (char *)OError() : ""); freeO(d); freeO(g); continue; }
		char why[WHYSIZE] = "";
		if (exact && !same(g, r, why)) { ++bad; printf("  [%s] case %d: differs: %s\n", name, i, why); }
		Data d2 = wr(r, fmt);
		if (!exact && d2) {                                     /* lossy format: the first reload may change values, so compare the next pair */
			Obj r2 = CodaP_FromBlock((int)sizeO(d2), d2, fmt & PLIST_FORMATS); Data d3 = r2 ? wr(r2, fmt) : NULL;
			if (!d3 || sizeO(d2) != sizeO(d3) || memcmp(d2, d3, sizeO(d2))) { ++bad; printf("  [%s] case %d: not stable after one reload\n", name, i); }
			if (d3) freeO(d3);
			if (r2) freeO(r2);
			}
		else if (!d2 || sizeO(d) != sizeO(d2) || memcmp(d, d2, sizeO(d))) { ++bad; printf("  [%s] case %d: second write differs\n", name, i); }
		if (d2) freeO(d2);
		freeO(r); freeO(d); freeO(g);
		}
	return bad;
	}
TEST(apple_xml) { CHECK(run("Apple XML", PLIST_Apple, 1500, 1) == 0); }
TEST(coda_c_xml) { CHECK(run("Coda-C XML", PLIST_Coda_C, 1500, 1) == 0); }
TEST(binary) { CHECK(run("Binary", PLIST_Binary, 1500, 1) == 0); }
TEST(binary_no_compression) { CHECK(run("Binary NoComp", PLIST_Binary | BINARY_NoComp, 500, 1) == 0); }
TEST(binary_max_compression) { CHECK(run("Binary MaxComp", PLIST_Binary | BINARY_MaxComp, 500, 1) == 0); }
TEST(json) { CHECK(run("JSON", PLIST_Json, 1500, 0) == 0); }
TEST(json_pretty) { CHECK(run("JSON pretty", PLIST_Json | JSON_Pretty, 500, 0) == 0); }
TEST(xml_chunked) { CHECK(run("XML chunk 40", PLIST_Apple | PList_chunk_set(40), 500, 1) == 0); }
TEST(cf_keys_with_ordinary_text) {                               /* a dictionary that only looks like a date or data is kept, and does not spoil the file */
	static const char *text[] = { "{\"CF$Date\":\"tomorrow\"}", "{\"CF$Date\":\"\"}", "{\"CF$Date\":5}", "{\"CF$Data\":\"hello!\"}", "{\"CF$Data\":[]}", "{\"CF$UID\":\"x\"}", "{\"CF$Null\":\"x\"}" };
	static const uhuge fmts[] = { PLIST_Apple, PLIST_Coda_C, PLIST_Binary, PLIST_Json, PLIST_Yaml, PLIST_Toml, PLIST_NextStep };
	for (int i = 0; i < 7; ++i) for (int f = 0; f < 7; ++f) {
		char t[80], want[80]; snprintf(t, sizeof t, "{\"a\":[%s],\"b\":%s}", text[i], text[i]);
		snprintf(want, sizeof want, "%s", t);
		if (fmts[f] == PLIST_NextStep && i == 2) snprintf(want, sizeof want, "{\"a\":[{\"CF$Date\":\"5\"}],\"b\":{\"CF$Date\":\"5\"}}");   /* every word there is a string */
		cleanO Obj o = L(t, PLIST_Json);  CHECK(o);  CHECK(!OError());
		cleanO FileMem fm = FileMem_Open(NULL);  CHECK(CodaAny_toStream(fm, o, fmts[f] | PLIST_ObjectStream));
		cleanO Data d = FileMem_ToData(fm);
		cleanO Obj r = CodaAny_FromBlock((int)sizeO(d), d, fmts[f]);  CHECK(r);
		CHECK_STR(J(r), want);
		}
	}

int main(void) {
	RUN(apple_xml); RUN(coda_c_xml); RUN(binary); RUN(binary_no_compression); RUN(binary_max_compression);
	RUN(json); RUN(json_pretty); RUN(xml_chunked);
	RUN(cf_keys_with_ordinary_text);
	SUMMARY();
	}
