/* www.coda-c.com  coda-p.c

Copyright (C) 2026 Stephen M. Jones

This file is part of Coda-P.

Coda-P is free software: you can redistribute it and/or modify it
under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at
your option) any later version.

Coda-P is distributed in the hope that it will be useful, but
WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License
along with Coda-P. If not, see <https://www.gnu.org/licenses/>.

*/
	#define QWebsite "www.coda-c.com"
	#define QCopyYears	"2026"
	#define QVersion	"4.5"

	#define _GNU_SOURCE 1

	#define CODA_C_RAW 1
	#include "./coda-p.h"

	typedef unsigned char      uchar;
	typedef unsigned short     ushort;
	typedef unsigned int       uint;

	#define BOMx3 "\xEF\xBB\xBF"

	#define PList_fmtBad(flags,allowed)       ( ((flags)&PLIST_FORMATS&~(allowed))!=0 )
	#define PList_knownFmtBad(flags,allowed)  ( ((flags)&~PLIST_KNOWN) || PList_fmtBad(flags,allowed))

	#define PLIST_MAX_NODES (1<<20)
	#define PLIST_MAX_TEXT  (1<<28)

	#define hasFlag(bitflag) (self->flags & (bitflag))
	#define hasFlag2(bitflag) (     flags & (bitflag))

	#define PLIST_MAX_SHARE 60000

	enum { UTF8max=0x10FFFF, };

	enum { MAX_PLEVEL=100 };

pointer FileMem_streamError(FileMem self,uhuge flags);
Obj CLIst_leafToClass(char *xmltag);
bool CList_leafClass(Obj obj);
bool isUtf16(int count,pointer block);
Char utf16_ToText(int count,pointer block);
int PList_cdata_move(char *dest,char *sour,int remain,int *bytes);
Obj PLIst_leafToClass(char *xmlkind,bool apple);
bool PList_leafClass(Obj obj,bool apple);
bool PList_stringDecode(char *string,int *errPos);
char* PList_stringEncode(int bufsize,char *buffer,char *a,Char *extra,bool amp38);
int $FORMAT23 FILE_printf(FILE *os,const char *format,...);
Obj Unique_obj(Obj uniquer,Obj obj,bool *isadup,uhuge flags);
bool Json_data2os(oPrintf jprintf,pointer stream,char *str,uhuge flags);
Huge negativeHex(char *digits);
int json5Space(const uchar *s,int room);
Obj cfDateData(Keyword key);
char* Json_stringEncode(int bufsize,char *buffer,char *a,Char *extra,uhuge flags);
int white_comm_skip(int pos,int count,pointer block,bool skipcomm);

#if !_WIN32
	#define FILE_printf fprintf
#endif

char Data_base64s[]=
	"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	#define base64s	Data_base64s

int Data_base64decode(char *dp,int dlen,char *sp,int slen) {
	int j,px=0,nel=0,out=0;
	for(j=0;j<slen;++j) { int cc=sp[j];
		if (cc_isWhite(cc)) continue;
		int ix=cc_pos(cc,base64s); if (ix==EOF) continue;
		if (out>=dlen)							return(-2);
		switch(nel%4) {
			case 0:  break;
			case 1:  dp[out++]= ((px<<2)&0xfc)|((ix>>4)&0x03); break;
			case 2:  dp[out++]= ((px<<4)&0xf0)|((ix>>2)&0x0f); break;
			case 3:  dp[out++]= ((px<<6)&0xc0)|( ix    &0x3f); break;
			}
		px=ix; ++nel;
		}
	return(out);
	}

int Data_base64encode(char *dp,int dlen,char *sp,int slen,int addpad) {
	int j,ix,px=0,out=0;
	for(j=0;j<slen;++j) { ix=(uchar)sp[j];
		if (out+1>=dlen)						return(-2);
		switch(j%3) {
			case 0:  dp[out++]=base64s[                (ix>>2)&0x3f ]; break;
			case 1:  dp[out++]=base64s[((px<<4)&0x30)|((ix>>4)&0x0f)]; break;
			case 2:  dp[out++]=base64s[((px<<2)&0x3c)|((ix>>6)&0x03)];
					 dp[out++]=base64s[(                ix    &0x3f)]; break;
			}
		px=ix;
		}
	ix=0;
		if (j%3 && out+(addpad?2:0)>=dlen)		return(-2);
		switch(j%3) {
			case 1:  dp[out++]=base64s[((px<<4)&0x30)|((ix>>4)&0x0f)];
					 if (addpad) dp[out++]='=';
					 if (addpad) dp[out++]='=';
					 break;
			case 2:  dp[out++]=base64s[((px<<2)&0x3c)|((ix>>6)&0x03)];
					 if (addpad) dp[out++]='=';
					 break;
			}
	return(out);
	}

	#undef base64s
#define class Bool
CodaClassZerosC();
CodaClass(Bool,_Bool,Root);
class Bool_Value(bool value) {
	class self=newO(class); *self=value; return(self);
	}

method$(Char,Info) { return Char_F("%s[%d]=(%d,...) aka _Bool",kindO(self),sizeO(self),*self); }

class $(FromString,char *string) { (void)self;
	char *str=string;
	while(cc_isWhite(*str)) ++str;
	if (!*str) OAbort("empty <bool> value ''");
	int ival=(coda_strtoull(str,0,10)!=0);
	if (cc_inString(cc_toCap(*str),"TY1")) ival=1;
	return Bool_Value(ival);
	}

Char $(ToString) { return ( *self ? Os("true"):Os("false")); }

method$(Char,xmlTag) { return Os("bool"); (void)self; }

method$(Char,ToDelimiter,int index) { (void)self;
	static Char da[]={ Os(", "), Os("<bool>["), Os("]"), Os("?") }; return da[index&3];
	}

method$(Char,ToStringSub,$UNUSED int index) { return Bool_ToString(self); }

$boot(StephenMJones) { CodaSig(FromString); CodaSig(ToString); }
#undef class
#define class Data
CodaClassZeros(dtor,itor,kize,etor,ekeep); CodaClass_Zerok();
CodaClass(Data,void,Root);
class $(NewBlock,int count,pointer address) {
	if (count<0) return(0);
	if (count>Memory_alocO_max()) return(0);
	self=newOC(class,count); cs_blockCopy(self,address,count); return(self);
	}

method$(Char,Info) { return Char_F("%s[%d] aka void*",kindO(self),Data_count(self)); }

class $(FromString,char *string) { (void)self;
	int max=Memory_alocO_max();
	int len=strnlen(string,2*max);
	if (len>=2*max) OAbort("base64 data input too large: %d",len);

	int digits=0,pads=0;
	for(int j=0;j<len;++j) {
		int cc=(uchar)string[j]; if (cc_isWhite(cc)) continue;
		if (cc=='=') { ++pads; continue; }
		if (cc_pos(cc,Data_base64s)==EOF) OAbort("bad base64 character 0x%02x.",cc);
		if (pads) OAbort("base64 data after the '=' padding.");
		++digits;
		}
	if (digits%4==1) OAbort("base64 data is cut short.");

	cleanC Char temp=allocC(len+16);
	huge hval=Data_base64decode(temp,len+8,string,len);
	if (hval<0)   OAbort("base64 data decode error.");
	if (hval>max) OAbort("base64 data decode too large for object.");
	return Data_NewBlock(0,hval,temp);
	}

Char $(ToString) {
	int len=Data_count(self);
	huge maxstr64=((huge)(len+2)/3)*4+1024;
	if (maxstr64>Memory_alocO_max())
		OAbort("%s; %d bytes of data is too much to write as one base64 string.",__func__,len);
	int maxstr=(int)maxstr64;

	Char str=newOC(Char,maxstr);
	int nullat=Data_base64encode(str,maxstr-6,self,len,1);
	if (nullat<0) { freeO(str); OAbort("%s; base64 encode overflow.",__func__); }
	str[nullat]=0;
	return(str);
	}

method$(Char,xmlTag) { return Os("data"); (void)self; }

$boot(StephenMJones) { CodaSig(NewBlock); CodaSig(FromString); CodaSig(ToString); }
#undef class

#define class DateString
CodaClassTransC();
CodaClass(DateString,char,Char);
DateString DateString_Value(char *string) {
	int len=cs_length(string)+1; if (len<32) len=32;
	DateString self=newOC(DateString,len); cs_strcopy(self,string); return(self);
	}

method$(Char,Info) { return Char_F("DateString[%d]=%s aka char*",sizeO(self),(char *)self); }

DateString $(FromString,char *str) { (void)self;
	if (!DateString_toGmtime(str)) return(0);
	return DateString_Value(str);
	}

Char $(ToString) { return Char_Value(self); }

method$(Char,xmlTag) { return Os("date"); (void)self; }

$boot(StephenMJones) { CodaSig(FromString); CodaSig(ToString); }
#undef class

	#include <time.h>

DateString DateString_FromGmtime(struct_tm *when) {
	char bb[128];
	snprintf(bb,sizeof(bb),"%04d-%02d-%02dT%02d:%02d:%02dZ",
		when->tm_year+1900, when->tm_mon+1, when->tm_mday,
		when->tm_hour, when->tm_min, when->tm_sec);
	return DateString_Value(bb);
	}

struct_tm* DateString_toGmtime(DateString self) {
	int len=cs_length(self);
	if (len!=20) OAbort("%s; string length %d, must be %d ?",__func__,len,20);
	char a[32]; cs_copy(a,self);
	static __thread struct_tm when; cs_blockZero(&when,sizeof(when));

	if (a[ 4]!='-' || a[ 7]!='-' || a[10]!='T') OAbort("%s; bad date seperators",__func__);
	if (a[13]!=':' || a[16]!=':' || a[19]!='Z') OAbort("%s; bad time seperators",__func__);
	for(int j=0;j<19;++j)
		if (j!=4 && j!=7 && j!=10 && j!=13 && j!=16 && !cc_is09(a[j]))
			OAbort("%s; non-digit in date at %d",__func__,j);
	a[ 4]=0; when.tm_year=cs_toInt4(a+ 0)-1900;
	a[ 7]=0; when.tm_mon =cs_toInt4(a+ 5)-1;
	a[10]=0; when.tm_mday=cs_toInt4(a+ 8);
	a[13]=0; when.tm_hour=cs_toInt4(a+11);
	a[16]=0; when.tm_min =cs_toInt4(a+14);
	a[19]=0; when.tm_sec =cs_toInt4(a+17);
	if (!Gmtime_check(&when)) return(0);
	return(&when);
	}

pointer Gmtime_check(struct_tm *self) {
	if (_ tm_mon <0 || _ tm_mon >11) OAbort("bad date: month=%d", _ tm_mon );
	int dpm[12]={31,29,31,30,31,30,31,31,30,31,30,31};
	int days=dpm[_ tm_mon];
	int yy=_ tm_year+1900;
		bool leap=((yy%4)==0 && ((yy%100)!=0 || (yy%400)==0));
		if (_ tm_mon==1 && !leap) days=28;

	if (_ tm_mday<1 || _ tm_mday>days) OAbort("bad date: day=%d",_ tm_mday);

	if (_ tm_hour<0 || _ tm_hour>23) OAbort("bad time: hour=%d",_ tm_hour);
	if (_ tm_min <0 || _ tm_min >59) OAbort("bad time: min=%d", _ tm_min );
	if (_ tm_sec <0 || _ tm_sec >60) OAbort("bad time: sec=%d", _ tm_sec );
	return(self);
	}

	#include <errno.h>

#define class Float
CodaClassZerosC();
CodaClass(Float,float,Root);
class Float_Value(float value) {
	class self=newO(class); *self=value; return(self);
	}
class $(NewBlock,int count,pointer address) {
	if (count<=0) return(0);
	self=newOC(class,count); cs_blockCopy(self,address,count*sizeat(class)); return(self);
	}

method$(Char,Info) { return Char_F("%s[%d]=(%3.2f,...) aka float*",kindO(self),Float_count(self),*self); }

class $(FromString,char *string) { (void)self;
	char *str=string;
	while(cc_isWhite(*str)) ++str;
	if (!*str) OAbort("empty <float> value ''");

	char *end=0; errno=0;
	float fval=coda_strtof(str,&end);
	if (errno==ERANGE && fval>-1.0f && fval<1.0f) errno=0;
	if (errno) OAbort("BAD Value or Range for <float>");
	if (end) {
		while(cc_isWhite(*end)) ++end;
		int cc=(*end);
		if (cc) OAbort("Extra chars after <float> 0x%02x",cc);
		}
	return Float_Value(fval);
	}

method$(Char,ToDelimiter,int index) { (void)self;
	static Char da[]={ Os(", "), Os("<float>["), Os("]"), Os("?") }; return da[index&3];
	}

method$(Char,ToStringSub,int index) { return Char_F("%4.3f",self[index]); }

Char $(ToString) {
	char buf[64]; coda_snprintf(buf,sizeof(buf),"%.8e",*self);
	return Char_Value(buf);
	}

$boot(StephenMJones) { CodaSig(NewBlock); CodaSig(ToString); CodaSig(FromString); }
#undef class

#define class Huge
CodaClassZerosC();
CodaClass(Huge,huge,Root);
class Huge_Value(huge value) {
	class self=newO(class); *self=value; return(self);
	}
class $(NewBlock,int count,pointer address) {
	if (count<=0) return(0);
	self=newOC(class,count); cs_blockCopy(self,address,count*sizeat(class)); return(self);
	}

method$(Char,Info) { return Char_F("%s[%d]=(%lld,...) aka huge*",kindO(self),Huge_count(self),*self); }

class $(FromString,char *string) { (void)self;
	return Huge2_FromString(string);
	}

method$(Char,xmlTag) { return Os("integer"); (void)self; }

Char $(ToString) { return Huge2_ToString(self); }

method$(Char,ToDelimiter,int index) { (void)self;
	static Char da[]={ Os(", "), Os("<huge>["), Os("]"), Os("?") }; return da[index&3];
	}

method$(Char,ToStringSub,int index) { return Char_F("%lld",self[index]); }

$boot(StephenMJones) { CodaSig(NewBlock); CodaSig(FromString); CodaSig(ToString); }
#undef class

	#include <errno.h>

Char Huge2_ToString(Huge self) {
	if (Huge_count(self)!=2) return Char_F("%lld",*self);

	if (self[1]==  0 ) return Char_F("%llu",*self);
 	if (self[1]==(-1) && *self) return Char_F("-%llu",(uhuge)0 - (uhuge)*self);

	return Char_F("0x%llX%.16llX",self[1],self[0]);
	}

	static_assert(sizeof(uhuge)==8,"ULL ERROR");

static bool isahex(int cc) {
	if (cc>='0' && cc<='9') return(1);
	if (cc>='A' && cc<='F') return(1);
	if (cc>='a' && cc<='f') return(1);
	return(0);
	}

Huge Huge2_FromHex(char *str) {
	for(;*str=='0';++str) if (!str[1]) break;
	int len=0;
	for(;str[len];++len) if (!isahex(str[len])) OAbort("Bad HEX string.");
	if (!len)   OAbort("empty <hex> value");
	if (len>32) OAbort("<hex> max is 32 bytes");
	uhuge low=coda_strtoull(str+(len>16 ? len-16 : 0),0,16);
	if (len<=16 && !(low>>63)) return Huge_Value((huge)low);

	char hihex[20]; int hilen=(len>16 ? len-16 : 0);
	cs_blockCopy(hihex,str,hilen); hihex[hilen]=0;

	Huge self=newOC(Huge,2);
	self[1]=(huge)coda_strtoull(hihex,0,16);
	self[0]=(huge)low;
	return(self);
	}

Huge Huge2_FromString(char *string) {
	char *str=string;
	while(cc_isWhite(*str)) ++str;
	bool neg=0; int cc=(*str);
	if (cc=='+') { ++str;        }
	ei (cc=='-') { ++str; neg=1; }
	while(cc_isWhite(*str)) ++str;
	cc=(*str);     if (!cc) OAbort("empty <integer> value");
	if (cc=='+' || cc=='-') OAbort("Multiple signs for <integer>");
	if (!cc_is09(cc)) OAbort("<integer> must start with a digit");
	if (cc=='0' && (str[1]=='x' || str[1]=='X')) {
		return (neg ? negativeHex(str+2) : Huge2_FromHex(str+2));
		}
	char *end=0; errno=0;
	uhuge uval=coda_strtoull(str,&end,10);
	if (errno) OAbort("Bad Value or Range for <integer>");
	if (end) {
		while(cc_isWhite(*end)) ++end;
		cc=(*end);
		if (cc) OAbort("Extra chars after <integer> 0x%02x",cc);
		}
	if ((uval & (1ULL<<63)) && !(neg && uval==(1ULL<<63))) {
		Huge self=newOC(Huge,2);
		self[1]=(neg ? -1 : 0);
		self[0]=(huge)(neg ? (-uval) : uval);
		return(self);
		}
	Huge self=newO(Huge);
	*self=(huge)(neg ? -uval : uval);
	return(self);
	}

#define class HugeUID
CodaClassTransC();
CodaClass(HugeUID,huge,Huge);
class HugeUID_Value(huge value) {
	huge *hp=newO(class); *hp=value; return(hp);
	}

method$(Char,Info) { return Char_F("HugeUID[%d]=(%lld,...) aka UID", Root_count(self), *self); }

	Huge Huge_FromString(Huge self,char *string);

class $(FromString,char *string) {
	self=Huge_FromString(0,string); if (!self) return(0);
	Memory_reclass(self,&Isa_HugeUID);
	return(self);
	}

method$(Char,xmlTag) { return Os("uid"); (void)self; }

method$(Char,ToDelimiter,int index) { (void)self;
	static Char da[]={ Os(", "), Os("<uid>["), Os("]"), Os("?") }; return da[index&3];
	}

method$(Char,ToStringSub,int index) { return Char_F("%lld<uid>",self[index]); }

$boot(StephenMJones) { CodaSig(FromString); }
#undef class
#define class Int4
CodaClassZerosC();
CodaClass(Int4,int4,Root);
class Int4_Value(int4 value) {
	class self=newO(class); *self=value; return(self);
	}
class $(NewBlock,int count,pointer address) {
	if (count<=0) return(0);
	self=newOC(class,count); cs_blockCopy(self,address,count*sizeat(class)); return(self);
	}

method$(Char,Info) { return Char_F("%s[%d]=(%d,...), aka int4*",kindO(self),Int4_count(self),*self); }

method$(Char,ToDelimiter,int index) { (void)self;
	static Char da[]={ Os(", "), Os("<int4>["), Os("]"), Os("?") }; return da[index&3];
	}

method$(Char,ToStringSub,int index) { return Char_F("%d",self[index]); }

Char $(ToString) { return Char_F("%d",*self); }

$boot(StephenMJones) { CodaSig(NewBlock); CodaSig(ToString); }

int $(length) {
	if (!self) return(0);
	int len=0; for(;self[len];++len) ;
	return(len);
	}
#undef class

Void JsonNull_Value() { return alocO(0); }

bool isa_JsonNull(Obj obj) { return( isa_(obj,Void) && sizeO(obj)==0 );  }

$boot() {
	Version_register( "Coda-P",
	Os(QVersion ", " QWebsite ", Copyright (c) " QCopyYears "  Stephen M. Jones, Affero GPL 3."
	"\000"));
	}

	static __thread Obj lastError=0;

Obj OErrorSet(Obj $CONSUMED obj) {
	freeO(lastError);
	lastError=obj;
	return(0);
	}

Obj OErrorObject() {
	return(lastError);
	}

Char OError() {
	if (!lastError) return(0);
	if (isa_(lastError,Char)) return(lastError);
	if (isa_(lastError,Dictionary)) {
		Char desc=Dict_sub(lastError,"description");
		if (isa_(desc,Char)) return(desc);
		return(Os("Error Object--Dictionary w/o 'description'"));
		}
	return Os("Error Object--unknown.");
	}

	#include <errno.h>

#define class Real
CodaClassZerosC();
CodaClass(Real,double,Root);
class Real_Value(double value) {
	class self=newO(class); *self=value; return(self);
	}
class $(NewBlock,int count,pointer address) {
	if (count<=0) return(0);
	self=newOC(class,count); cs_blockCopy(self,address,count*sizeat(class)); return(self);
	}

method$(Char,Info) { return Char_F("%s[%d]=(%3.2f,...) aka double*",kindO(self),Real_count(self),*self); }

class $(FromString,char *string) { (void)self;
	char *str=string;
	while(cc_isWhite(*str)) ++str;
	if (!*str) OAbort("empty <real> value ''");

	char *end=0; errno=0;
	double dval=coda_strtod(str,&end);
	if (errno==ERANGE && dval>-1.0 && dval<1.0) errno=0;
	if (errno) OAbort("BAD Value or Range for <double>");
	if (end) {
		while(cc_isWhite(*end)) ++end;
		int cc=(*end);
		if (cc) OAbort("Extra chars after <real> 0x%02x",cc);
		}
	return Real_Value(dval);
	}

Char $(ToString) {
	char buf[64]; coda_snprintf(buf,sizeof(buf),"%.16e",*self);
	return Char_Value(buf);
	}

method$(Char,xmlTag) { return Os("real"); (void)self; }

method$(Char,ToDelimiter,int index) { (void)self;
	static Char da[]={ Os(", "), Os("<real>["), Os("]"), Os("?") }; return da[index&3];
	}

method$(Char,ToStringSub,int index) { return Char_F("%4.3f",self[index]); }

$boot(StephenMJones) { CodaSig(NewBlock); CodaSig(FromString); CodaSig(ToString); }
#undef class
#define class Short
CodaClassZerosC(); CodaClass(Short,short,Root);
class Short_Value(short value) {
	class self=newO(class); *self=value; return(self);
	}
class $(NewBlock,int count,pointer address) {
	if (count<=0) return(0);
	self=newOC(class,count); cs_blockCopy(self,address,count*sizeat(class)); return(self);
	}

method$(Char,Info) { return Char_F("%s[%d]=(%d,...) aka short*",kindO(self),Short_count(self),*self); }

method$(Char,ToDelimiter,int index) { (void)self;
	static Char da[]={ Os(", "), Os("<short>["), Os("]"), Os("?") }; return da[index&3];
	}

method$(Char,ToStringSub,int index) { return Char_F("%d",self[index]); }

Char $(ToString) { return Char_F("%d",*self); }

$boot(StephenMJones) { CodaSig(NewBlock); CodaSig(ToString); }

int $(length) {
	if (!self) return(0);
	int len=0; for(;self[len];++len) ;
	return(len);
	}
#undef class

int u2_codes(pointer u2str) {
	return u2_scan(u2str,-1,-1,NULL,NULL);
	}

int u2_count(pointer u2str,int codes) {
	int shorts=0;
	u2_scan(u2str,-1,codes,&shorts,NULL);
	return(shorts);
	}

int u2_scan(pointer u2str,int countOrNeg1,int codes,int *counter,int *faults) {
	unsigned short *str=u2str;
	int haslimit=(codes>=0);
	codes&=0x7FFFFFFF;
	int len,extra=0,utfch=0,fault=0;
	for(len=0;1;++len) {
		if (countOrNeg1>=0 && len>=countOrNeg1) break;
		int cc=str[len]; if (countOrNeg1<0 && !cc) break;
		int oldutflen=utfch;
		if (0xDC00==(cc&0xFC00)) {
			if (extra==1) { extra=0; ++utfch; }
			else       	  ++fault;
			}
		else {
			if (extra)  { extra=0; ++fault;
				if (utfch+fault>codes) { --fault; break; }
				}
			if (0xD800==(cc&0xFC00)) extra=1;
			else					 ++utfch;
			}
		if (haslimit) {
			if (utfch+fault+extra>codes) {
				if (oldutflen!=utfch) --utfch; else --fault;
				break;
				}
			}
		}
	if (extra) ++fault;
	if (counter) *counter=len;
	if (faults) *faults=(fault);
	return(utfch+fault);
	}

pointer u2_encode(pointer ptr,int4 value,pointer context) {
	if (!ptr) {
		if (!value) return Class_Short;
		return(context);
		}
	value&=0x1FFFFF;
	short* sp=ptr;
	if (value<0x10000) { *sp++ =value; }
	else {
		value-=0x10000;
		*sp++ = 0xD800|((value>>10)&0x3FF);
		*sp++ = 0xDC00|( value     &0x3FF);
		}
	return(sp);
	}

pointer u4_encode(pointer ptr,int4 value,pointer context) {
	if (!ptr) {
		if (!value) return Class_Int4;
		return(context);
		}
	value&=0x1FFFFF;
	int4* ip=ptr;
	*ip++ =value;
	return(ip);
	}

int uc_codes(char* ustr) {
	return uc_scan(ustr,-1,-1,NULL,NULL);
	}

int uc_count(char *ustr,int codes) {
	int bytes=0;
	uc_scan(ustr,-1,codes,&bytes,NULL);
	return(bytes);
	}

int uc_scan(char *ustr,int lenOrNeg1,int codes,int *counter,int *faults) {
	unsigned char *str=(unsigned char *)ustr;
	int haslimit=(codes>=0);
	codes&=0x7FFFFFFF;
	int len,extra=0,utfch=0,fault=0;
	int lo=0x80,hi=0xBF,first=0;
	for(len=0;1;++len) {
		if (lenOrNeg1>=0 && len>=lenOrNeg1) break;
		int cc=str[len]; if (lenOrNeg1<0 && !cc) break;
		int oldutflen=utfch;
		if (0x80==(cc&0xC0)) {
			if (first) {
				first=0;
				if (cc<lo || cc>hi) { extra=0; ++fault; }
				}
			if (extra==1) { extra=0; ++utfch; }
			ei (extra>0)  --extra;
			else       	  ++fault;
			}
		else {
			if (extra)  { extra=0; ++fault;
				if (utfch+fault>codes) { --fault; break; }
				}
			lo=0x80; hi=0xBF; first=0;
			if (0x00==(cc&0x80)) { ++utfch; }
			ei (cc<0xC2)         { ++fault; }
			ei (cc<0xE0)         { extra=1; first=1; }
			ei (cc<0xF0)         { extra=2; first=1; if (cc==0xE0) lo=0xA0; ei (cc==0xED) hi=0x9F; }
			ei (cc<0xF5)         { extra=3; first=1; if (cc==0xF0) lo=0x90; ei (cc==0xF4) hi=0x8F; }
			else 				 { ++fault; }
			}
		if (haslimit) {
			int parto=(extra ? 1:0);
			if (utfch+fault+parto>codes) {
				if (oldutflen!=utfch) --utfch; else --fault;
				break;
				}
			}
		}
	if (extra) ++fault;
	if (counter) *counter=len;
	if (faults) *faults=(fault);
	return(utfch+fault);
	}

pointer uc_encode(pointer ptr,int4 value,pointer context) {
	if (!ptr) {
		if (!value) return Class_Char;
		return(context);
		}
	unsigned char* cp=ptr;
	value&=0x1FFFFF;
	if (value<0x80)    { *cp++ = value; }
	ei (value<0x800)   { *cp++ = 0xC0|((value>> 6)&0x1F);
		*cp++ = 0x80|(value&0x3F);
		}
	ei (value<0x10000)  { *cp++ = 0xE0|((value>>12)&0x0F);
		*cp++ = 0x80|((value>>6)&0x3F); *cp++ = 0x80|(value&0x3F);
		}
	else 			   { *cp++ = 0xF0|((value>>18)&0x07);
		*cp++ = 0x80|((value>>12)&0x3F); *cp++ = 0x80|((value>>6)&0x3F); *cp++ = 0x80|(value&0x3F);
		}
	return(cp);
	}

int uc_faults(char *ustr) {
	int faults=0;
	uc_scan(ustr,-1,-1,NULL,&faults);
	return(faults);
	}

Obj uN_Convert(int isizeN,UcEncoder encoder,pointer context,pointer uNstr, int countOrNeg1,int *faults) {

	if (countOrNeg1<0) {
		if (isizeN==1) countOrNeg1=cs_length(uNstr);
		ei (isizeN==2) countOrNeg1=Short_length(uNstr);
		else		   countOrNeg1=Int4_length(uNstr);
		}
	int maxBytes=4*countOrNeg1+4;
	Char buffer=encoder(0,maxBytes,context);
	cleanO Char temp=(buffer?0:newOC(Char,maxBytes));
	if (!buffer) buffer=temp;
	char* cp=buffer; int fault=0,value=0;
	const int REPL=0xFFFD;
	if (isizeN==1) {
		int extra=0,total=0;
		for(int len=0;len<countOrNeg1;++len) {
			int cc=((unsigned char*)uNstr)[len];
			if (0x80==(cc&0xC0)) {
				if (extra) { --extra;
					value=(value<<6)|(cc&0x3F);
					if (extra==0) {
						int minv= total==2 ? 0x80 : total==3 ? 0x800 : 0x10000;
						if (value<minv || value>UTF8max || (value>=0xD800 && value<=0xDFFF)) {
							++fault; value=REPL; }
						cp=encoder(cp,value,context);
						}
					}
				else { ++fault; cp=encoder(cp,REPL,context); }
				}
			else {
				if (extra) { ++fault; cp=encoder(cp,REPL,context); extra=0; }
				if (0x00==(cc&0x80)) { cp=encoder(cp,cc,context); }
				ei (cc<0xC2) { ++fault; cp=encoder(cp,REPL,context); }
				ei (cc<0xE0) { extra=1; total=2; value=cc&0x1F; }
				ei (cc<0xF0) { extra=2; total=3; value=cc&0x0F; }
				ei (cc<0xF5) { extra=3; total=4; value=cc&0x07; }
				else 		{ ++fault; cp=encoder(cp,REPL,context); }
				}
			}
		if (extra)  { ++fault; cp=encoder(cp,REPL,context); };
		}
	ei (isizeN==2) {
		int extra=0;
		for(int len=0;len<countOrNeg1;++len) {
			int cc=((unsigned short*)uNstr)[len];
			if (0xDC00==(cc&0xFC00)) {
				if (extra) { cp=encoder(cp,((extra&0x3FF)<<10|(cc&0x3FF))+0x10000,context); extra=0; }
				else       { ++fault; cp=encoder(cp,REPL,context); }
				}
			else {
				if (extra)  { ++fault; cp=encoder(cp,REPL,context); extra=0; }
				if (0xD800==(cc&0xFC00)) { extra=cc; }
				else		{ cp=encoder(cp,cc,context); }
				}
			}
		if (extra)  { ++fault; cp=encoder(cp,REPL,context); }
		}
	else {
		for(int len=0;len<countOrNeg1;++len) {
			int4 v=((int4*)uNstr)[len];
			if (v<0 || v>UTF8max || (v>=0xD800 && v<=0xDFFF)) { ++fault; v=REPL; }
			cp=encoder(cp,v,context);
			}
		}
	if (faults) *faults=(fault);
	cp=encoder(cp,0,context);
	Obj proto=encoder(0,0,context);
	if (proto) { int4 size=(cp-buffer); CodaCLASS *clas=classO(proto);
		int nel=(size/clas->size);
		return obj_(NewBlock,proto,nel,buffer);
		}
	return(NULL);
	}

Short uc_ToU2(char *u1str,int countOrNeg1,int *faults) {
	return uN_Convert(1,u2_encode,NULL,u1str,countOrNeg1,faults);
	}

Int4 uc_ToU4(char *u1str,int countOrNeg1,int *faults) {
	return uN_Convert(1,u4_encode,NULL,u1str,countOrNeg1,faults);
	}

Char u2_ToUc(pointer u2str,int countOrNeg1,int *faults) {
	return uN_Convert(2,uc_encode,NULL,u2str,countOrNeg1,faults);
	}

Int4 u2_ToU4(pointer u2fstr,int countOrNeg1,int *faults) {
	return uN_Convert(2,u4_encode,NULL,u2fstr,countOrNeg1,faults);
	}

Char u4_ToUc(pointer u4str,int countOrNeg1,int *faults) {
	return uN_Convert(4,uc_encode,NULL,u4str,countOrNeg1,faults);
	}

Short u4_ToU2(pointer u4str,int countOrNeg1,int *faults) {
	return uN_Convert(4,u2_encode,NULL,u4str,countOrNeg1,faults);
	}

Data Array_ToData(Array array) {
	if (!array) OAbort("null array?");
	huge total=0; int4 nel=Array_count(array);
	for(int j=0;j<nel;++j) total+=sizeO(Array_sub(array,j));
	if (total>Memory_alocO_max()) OAbort("too large");
	Data data=newOC(Data,total);
	char *at=data;
	for(int j=0;j<nel;++j) {
		Obj obj=Array_sub(array,j);
		int4 size=sizeO(obj);
		if (size) { cs_blockCopy(at,obj,size); at+=size; }
		}
	return(data);
	}

Data Data_FromFile(char *path) {
	int type=file_type(path);
	if (type=='?') OAbort("file does not exist.");
	ei (type!='-') OAbort("file is not regular.");
	huge size=file_size(path);
		if (size<0) OAbort("file size is bad.");
		if (size>Memory_alocO_max()) OAbort("file size is too big.");
	cleanO Data data=newOC(Data,size);
	FILE *is=fopen(path,"rb"); if (!is) OAbort("can't open/read file.");
	huge got=file_read(is,data,size);
	fclose(is);
	if (got!=size) OAbort("did not read entire file?");
	return(keepO(data));
	}

typedef int  $FORMAT23 OSig(oPrintf)(Obj obj,char *format,...) ; sig_(oPrintf);
typedef int  OSig(oWrite)(Obj obj,pointer buffer,int length) ;   sig_(oWrite);
typedef int  OSig(oPutc)(Obj obj,int cc) ;                       sig_(oPutc);
typedef int  OSig(oGetc)(Obj obj) ;                              sig_(oGetc);
typedef int  OSig(oRead)(Obj obj,pointer buffer,int length) ;    sig_(oRead);
typedef huge OSig(oTell)(Obj obj) ;                              sig_(oTell);

bool File_protocol(Obj obj) {
	Char sigs[]={sig_oPrintf,sig_oWrite,sig_oPutc,sig_oGetc,sig_oRead,sig_oTell,0};
	for(int j=0;sigs[j];++j) {
		Char sig=sigs[j];
		if (!O_Responds(obj,sig)) {
			Error_F("%s; obj(type=%s) does not respond to(%s).",__func__,kindO(obj),sig);
			return(0);
			}
		}
	return(1);
	}

	enum { ofile_Buf_Size = 4096 };

	struct FileMem_ {
		Array array;
		int4 readIndex,readPos;
		int4 bufPos;
		huge tellsize;
		bool full;
		char buffer[ofile_Buf_Size];
		};

#define class FileMem

static void $(dtor) { freeO(_ array); }
static void $(itor) { _ array=newO(Array); }

	CodaClassZeros(etor,bits,kize,ekeep);
CodaClass(FileMem,struct FileMem_,Root);

method$(Char,Info) { return Char_F("FileMem[Array:%d]",Array_count(_ array)); }

class FileMem_Open(Data optional) {
	class self=newO(class);
	if (optional) { Array_addObject(_ array,optional); _ tellsize+=sizeO(optional); }
	return(self);
	}

Array $(array) { _$(flush); return(_ array); }

void $(flush) {
	if ( _ bufPos<1) return;
	Array_takeObject(_ array,Data_NewBlock(0,_ bufPos,_ buffer));
	_ bufPos=0;
	}

method$(huge,oTell) { return(_ tellsize); }

static int fm_tooLarge() {
	Error_F("output is over the limit of %lld bytes",(huge)Memory_alocO_max());
	return(-1);
	}

method$(int,oWrite,pointer buf,int len) {
	if (len<0 || (len>0 && !buf)) {
		Error_F("%s; bad length %d (buf %p)",__func__,len,buf);
		return(-1);
		}
	if (len==0) return(0);
	if (_ full || _ tellsize+len > Memory_alocO_max()) { _ full=1; return(fm_tooLarge()); }
	if ((huge)_ bufPos + len >  ofile_Buf_Size) _$(flush);
	if ((huge)_ bufPos + len <= ofile_Buf_Size) { cs_blockCopy(_ buffer + _ bufPos,buf,len); _ bufPos+=len; }
	else {
		Data data=Data_NewBlock(0,len,buf); if (!data) return(-1);
		Array_takeObject(_ array,data);
		}
 	_ tellsize+=len;
 	return(len);
 	}

method$(int,oPutc,int cc) { char aa[]={cc,0}; return _$(oWrite,aa,1); }

method$(int $FORMAT23, oPrintf,char *format,...) {
 	va_list ap; va_start(ap,format);
		char buf[4096]; int len=vsnprintf(buf,sizeof(buf),format,ap);
		char *cp=0;
		if (len>=(int)sizeof(buf)) {
			va_end(ap);
			va_start(ap,format);
			len=vasprintf(&cp,format,ap);
			if (len<0) cp=0;
			}
	va_end(ap);
	if (len<0) { Error_F("%s; formatting failed",__func__); return(-1); }
	int wrote=_$(oWrite,(cp ? cp : buf),len);
	free(cp);
	return(wrote);
 	}

Data $(ToData) {
	if (_ full) { fm_tooLarge(); return(0); }
	_$(flush);
	return Array_ToData(_ array);
	}

static Data fm_chunk(FileMem self,int *size) {
	int nel=Array_count(_ array);
	while(_ readIndex>=0 && _ readIndex<nel && _ readPos>=0) {
		Data data=Array_sub(_ array,_ readIndex);
		int sz=(data ? sizeO(data) : 0);
		if (_ readPos<sz) { *size=sz; return(data); }
		_ readPos=0; ++ _ readIndex;
		}
	return(0);
	}

method$(int,oGetc) {
	_$(flush);
	int size; Data data=fm_chunk(self,&size); if (!data) return(EOF);
	uchar *buf=data; int cc=buf[_ readPos];
	++ _ readPos;
	if (_ readPos>=size) { _ readPos=0; ++ _ readIndex; }
	return(cc);
	}

method$(int,oRead,char *buffer,int length) {
 	if (length<1) return(0);
	if (!buffer) { Error_F("%s; null buffer",__func__); return(EOF); }
 	_$(flush);
 	int out=0;
 	while(out<length) {
		int size; Data data=fm_chunk(self,&size); if (!data) break;
 		int avail=size - _ readPos;
 		int want=length - out;
 		int xfer=(want<avail ? want : avail);
		cs_blockCopy(buffer+out,(char*)data + _ readPos,xfer);
 		out += xfer; _ readPos += xfer;
 		if (_ readPos>=size) { _ readPos=0; ++ _ readIndex; }
		}
	return(out ? out : EOF);
	}

pointer function$(streamError,uhuge flags) {
	if ((flags&PLIST_ObjectStream) && isa_(self,FileMem) && self->full) fm_tooLarge();
	  else Error_F("stream write error?");
	return(0);
	}

#undef class

	static CDictionary CListClassDict=0;

static CDictionary CList_leafs() {
	if (!CListClassDict) {
		static bool once=1;
		if (once) { once=0; Global_objectAddress(&CListClassDict); }

		CListClassDict=newO(CDictionary);
		}
	return CListClassDict;
	}

void CList_addLeaf(char *xmltag,Obj cobj) {
	Dict_set(CList_leafs(),xmltag,cobj);
	}

Obj CLIst_leafToClass(char *xmltag) {
	return Dict_sub(CList_leafs(),xmltag);
	}

bool CList_leafClass(Obj obj) {
	CodaCLASS *clas=classO(obj);
	for(Keyword key=Dictionary_scan(CList_leafs());key;key=Dictionary_next(key)) {
		if (clas==classO(key->item)) return(1);
		}
	return(0);
	}

$boot(CList) {
	CList_leafs();
	CList_addLeaf("uid",Class_HugeUID);
	}

	#define ALEN 4096

	typedef struct PLPTR1_ {
		unsigned char* blob;
		int lno,pos,blobNel,iLevel,nodes;
		char a[ALEN+16];
		bool apple,wide;
		uhuge flags;
		} *PLPTR1;
	#undef  Self
	#define Self PLPTR1

	static pointer ptrAbort(Self self,Char msg) {
		Error_F("line %d: %s",_ lno+1,msg);
		freeO(msg); msg=0;
		return(0);
		}

  	#define abortP(...)	return(ptrAbort(self,Char_F(__VA_ARGS__)))

	static int ptr_getCc(Self self) {
		if (_ pos >= _ blobNel) return(EOF);
		int cc=_ blob[_ pos++];
		if (cc=='\n') ++_ lno;
		return(cc);
		}
	static void ptr_ungetCc(Self self,int count) {
		_ pos-=count;
		if (_ pos<0) _ pos=0;
		}
	static pointer slurpComment(Self self) {
		if ('-' != ptr_getCc(self)) abortP("Bad comment starting '-'");
		ei ('-' != ptr_getCc(self)) abortP("Bad comment starting '--'");
		else for(int dashes=0;1;) {
			int cc=ptr_getCc(self); if (cc==EOF) abortP("EOF in comment?");
			if (cc=='-') ++dashes;
			ei (cc=='>') {
				if (dashes>=2) return(self);
				}
			else dashes=0;
			}
		}

static pointer ptrToken(Self self,int Flags) {
	int cc,started=Flags&1,killspace= !(Flags&2);
	while(1) {
		if (!started) while(1)	{
			cc=ptr_getCc(self); if (cc==EOF) abortP("EOF starting Token.");
			if (cc=='<') break;
			if (cc=='/') {
				int ncc=ptr_getCc(self);
				if (ncc=='/') {
					while(1) { ncc=ptr_getCc(self); if (ncc=='\n' || ncc=='\r' || ncc==EOF) break; }
					cc='\n';
					}
				}
			if (!cc_isWhite(cc)) abortP("Token start bad cc %d.",cc);
			}
		int p=0; bool restart=0,gap=0;
		while(1) {
			cc=ptr_getCc(self); if (cc==EOF) abortP("EOF reading Token.");
			if (cc=='>') break;
			if (killspace) {
				bool white=(cc==' ' || cc=='\t' || cc=='\n' || cc=='\r');
				if (white && p>0 && _ a[p-1]!='/') { gap=1; continue; }
				if (white || (gap && cc!='/')) {
					_ a[p]=0;
					abortP("white space in the wrong place in tag <%.40s",_ a);
					}
				}
			if (p>=ALEN)					abortP("Token too large. %d",p);
			if (p==0 && cc=='!') {
				int c1=ptr_getCc(self);
				int c2=ptr_getCc(self);
				ptr_ungetCc(self,2);
				if (c1=='-' && c2=='-') {
					if (!slurpComment(self)) return(0);
					restart=1; started=0; break;
					}
				}
			_ a[p++]=cc;
			}
		if (restart) continue;
		_ a[p]=0;
		return(self);
		}
	}
	static char *plistParts4[]={
		"!DOCTYPE plist PUBLIC",
		"!DOCTYPE plist SYSTEM",
		"!DOCTYPE codalist SYSTEM",
		NULL};

	static char *xmlHeaders[]={
		" version='1.0'",
		" version='1.0' encoding='^utf-8'",
		" version='1.0' standalone='$'",
		" version='1.0' encoding='^utf-8' standalone='$'",
		NULL};

	static char *xmlHeaders16[]={
		" version='1.0' encoding='^utf-16'",
		" version='1.0' encoding='^utf-16' standalone='$'",
		NULL};

	static char *skipWhite(char *str) { while(cc_isWhite(*str)) ++str; return(str); }

	static bool xmlHeaderIs(char *pat,char *str) {
		int quote=0; bool anyCase=0;
		for(;*pat;++pat) {
			if (*pat==' ')  { if (!cc_isWhite(*str)) return(0); str=skipWhite(str); }
			ei (*pat=='=')  { str=skipWhite(str); if (*str++!='=') return(0); str=skipWhite(str); }
			ei (*pat=='^')  anyCase=1;
			ei (*pat=='$')  { if (cs_prefix("yes",str)) str+=3;
							  ei (cs_prefix("no",str)) str+=2; else return(0); }
			ei (*pat!='\'') { if ((anyCase?cc_toLow(*str):*str)!=*pat) return(0); ++str; }
			ei (quote)      { if (*str++!=quote) return(0); quote=0; anyCase=0; }
			else            { quote=*str++; if (quote!='"' && quote!='\'') return(0); }
 			}
		return(cs_exact(skipWhite(str),"?"));
		}

	static bool xmlHeaderOk(char *str,bool wide) {
		for(char **pat=xmlHeaders;*pat;++pat) if (xmlHeaderIs(*pat,str)) return(1);
		if (wide) for(char **pat=xmlHeaders16;*pat;++pat) if (xmlHeaderIs(*pat,str)) return(1);
 		return(0);
 		}

	static pointer ptrLoadTop(Self self) {
		if (!ptrToken(self,2)) return(0);
		if (cs_prefix("?xml",_ a)) {
			if (!xmlHeaderOk(_ a+4,_ wide))
				abortP("wrong 1st token: <?xml?> must have version 1.0, "
					   "then if present encoding UTF-8, then standalone yes or no.");
			if (!ptrToken(self,2)) return(0);
			}
		if (cs_prefix("!DOC",_ a)) {
			if (cs_prefix(plistParts4[0],_ a)) 	;
			ei (cs_prefix(plistParts4[1],_ a)) 	;
			ei (cs_prefix(plistParts4[2],_ a)) 	;
			else abortP("wrong 2nd token lhs: DOCTYPE plist | DOCTYPE codalist.");
			if (!ptrToken(self,2)) return(0);
			}
		int len=cs_length(_ a),nel=strcspn(_ a," \t\r\n");
		bool bare=(nel+(int)strspn(_ a+nel," \t\r\n")==len);
		if (nel==5 && cs_prefix("plist",_ a) && _ a[len-1]!='/')  { _ apple=1; }
		ei (nel==8 && cs_prefix("codalist",_ a) && bare)          { _ apple=0; }
		else abortP("wrong 3rd token: plist | codalist.(%s)",_ a);

		return(self);
		}

	static pointer ptrStringDecode(Self self,char *buffer) {
		int errpos=0;
		if (!PList_stringDecode(buffer,&errpos)) {
			abortP("StringDecode(%-8.8s) error.",buffer+errpos);
			}
		return(self);
		}
	static int ptr_cdata(Self self,int ix,int *lines) ;
	static int ptr_ltSize(Self self) {
		for(int j=_ pos; j< _ blobNel;++j) {
			if (_ blob[j]=='<') {
				int size=ptr_cdata(self,j,0);
				if (!size) return(j - _ pos);
				j+=size-1;
				}
			}
		return(EOF);
		}
	static pointer ptrLoadKey(Self self,Char *extra) {
		int cc,p=0;
		int size=ptr_ltSize(self); if (size==EOF) abortP("EOF loading KEY.");

		if (size>ALEN && !extra) abortP("Item too large: %d w/o extra",size);
		if ((huge)size+8 > Memory_alocO_max())
			abortP("text of %d bytes is too large, the limit is %lld.",size,(long long)Memory_alocO_max()-8);

		cleanO Char temp=(size<=ALEN ? 0 : newOC(Char,size+8));
		char *buffer=(temp ? temp : _ a);
		while(1)	{
			cc=ptr_getCc(self); if (cc==EOF) abortP("EOF in LoadKey.(NEVER)");
			if (cc=='<') {
				int lines=0;
				int size=ptr_cdata(self,_ pos - 1,&lines);
				if (size==0) break;
				memcpy(buffer+p,_ blob+ _ pos -1,size);
				p+=size; _ pos +=size-1;
				_ lno +=lines;
				continue;
				}
			if (p>=size) abortP("Key|Item too large. %d (extra %p) NEVER",p,extra);
			buffer[p++]=cc;
			}
		buffer[p]=0;
		if (!ptrStringDecode(self,buffer)) return(0);
		if (temp) *extra=keepO(temp);
		return(self);
		}
	static Char aNull=Os("<null>");
				static pointer ptrLoadItem(Self self,char *ender) ;

	static pointer ptrCount(Self self) {
		if (++_ nodes>PLIST_MAX_NODES) abortP("more than %d nodes",(int)PLIST_MAX_NODES);
		return(self);
		}

	static pointer ptrLoadDict(Self self,Dictionary dict) {
		while(1)	{
			if (!ptrToken(self,0)) return(0);
			if (cs_exact(_ a,"/dict")) break;
			bool nokey=cs_exact(_ a,"key/");
			if (!nokey && !cs_exact(_ a,"key")) abortP("DictLoad: entries must start with <key> got <%s>",_ a);
			Char extra=0;
			if (nokey) *_ a=0;
			ei (!ptrLoadKey(self,&extra)) return(0);
			cleanO Char key=(extra ? extra : Char_Value(_ a));
				if (_ apple && uc_faults(key)) abortP("Non-UTF8 dict:key(%s)",key);
				if (hasFlag(PLIST_Strict) && Dict_sub(dict,key)) abortP("Strict: duplicate key '%.40s'",key);

			if (!nokey && !ptrToken(self,1)) return(0);
			if (!nokey && !cs_exact(_ a,"/key")) abortP("DictLoad: key ending token error </key> got <%s>",_ a);
			Obj obj=ptrLoadItem(self,0); if (!obj) return(0);
			if (obj==aNull) obj=JsonNull_Value();
			Dict_take(dict,key,obj);
			if (!ptrCount(self)) return(0);
			}
		return("OK");
		}
	#undef ALEN

	static pointer ptrLoadArray(Self self,Array array) {
		while(1) {
			static Char ender=Os("/array");
			Obj obj=ptrLoadItem(self,ender); if (!obj) return(0);
			if (obj==ender) break;
			if (obj==aNull) obj=0;
			Array_take(array,obj);
			if (!ptrCount(self)) return(0);
			}
		return("OK");
		}
	static void decLevel(const void *vp) {
		Self self=(*(Self*)vp);
		--_ iLevel;
		}
	static void SelfNOP(Self junk) { (void)junk; }

	static Obj ptrLoadItem(Self self,char *ender) {
		if (++_ iLevel>MAX_PLEVEL) abortP("too many levels(%d)",_ iLevel);
		const $CLEANUP(decLevel) Self selfcopy= self;
			SelfNOP(selfcopy);

		if (!ptrToken(self,0)) return(0);
		char *kind=_ a;
		if (ender && cs_exact(kind,ender)) return(ender);
		if (cs_exact("dict",kind)) {
			Dictionary dict=newO(Dictionary);
			if (!ptrLoadDict(self,dict)) { freeO(dict); return(0); }
			if (Dictionary_count(dict)==1) {
				Keyword key=Dictionary_scan(dict);
				if (cs_exact("CF$UID",key->word) && isa_(key->item,Huge)) {
					Huge hhh=key->item;
					HugeUID uuu=HugeUID_Value(*hhh);
					freeO(dict);
					--_ nodes;
					return(uuu);
					}
				ei (cs_exact("CF$Null",key->word) && isa_(key->item,Bool) && *(Bool)key->item) {
					freeO(dict);
					--_ nodes;
					return aNull;
					}
				}
			return dict;
			}
		if (cs_exact("array",kind)) {
			Array array=newO(Array);
			if (!ptrLoadArray(self,array)) { freeO(array); return(0); }
			return array;
			}
		if (cs_exact("keyword",kind)) {
			Char extra=0;
			if (!ptrLoadKey(self,&extra)) return(0);
			cleanO Char temp=extra;
			cleanO Keyword kkk=Keyword_Value((temp?temp:_ a),0);

			if (!ptrToken(self,1)) return(0);
			if (*_ a!='/' || !cs_exact(_ a+1,"keyword"))
				abortP("Keyword: end token </%s> got <%s>","keyword",_ a);
			Obj obj=ptrLoadItem(self,0); if (!obj) return(0);
			if (*kkk->word!='!' && OResponds(obj,set_name)) {
				obj_(set_name,obj,kkk->word);
				if (isa_(obj,Array) && cs_exact(kkk->word,Os_Set)) Array_toaSet(obj);
				return(obj);
				}
			kkk->item=(obj==aNull ? (Obj)JsonNull_Value() : obj);
			if (!ptrCount(self)) return(0);
			return keepO(kkk);
			}
		int endslash=(*kind && kind[cs_length(kind)-1]=='/');
		if (endslash) {
			if (cs_exact("dict/", kind)) return newO(Dictionary);
			if (cs_exact("array/",kind)) return newO(Array);
			if (cs_exact("true/", kind)) return Bool_Value(1);
			if (cs_exact("false/",kind)) return Bool_Value(0);
			if (cs_exact("string/",kind)) return Char_Value("");
			if (cs_exact("null/",kind))  return aNull;
			if (cs_exact("data/",kind))  return newOC(Data,0);
			}
			int toklen=cs_length(kind); if (toklen>60) abortP("token too large(%-20.20s...)",kind);
			char token[toklen+1]; cs_strcopy(token,kind);
			kind=token;
		Char extra=0;
		if (!ptrLoadKey(self,&extra)) return(0);
		cleanO Char temp=extra;
		char *input=(temp?temp:_ a);

		Obj cobj=PLIst_leafToClass(kind,_ apple);
		if (!cobj) abortP("unknown xml token: <%s>",kind);
		cleanO Obj obj=obj_(FromString,cobj,input); if (!obj) abortP("<%s> %s",kind,OError());

		if (cobj==OClass(Char)) {
			if (_ apple && uc_faults(obj))
				abortP("Non-UTF8 string(%s)",(char*)obj);
			}

		if (!ptrToken(self,1)) return(0);
		if (*_ a!='/' || !cs_exact(_ a+1,token)) abortP("Item: end token </%s> got <%s>",token,_ a);

		return keepO(obj);
		}

	static bool xmlTrailingOk(Self self) {
		_ pos=white_comm_skip(_ pos,_ blobNel,_ blob,!hasFlag(PLIST_Strict) );
		if (_ pos < _ blobNel) abortP("characters after the XML value");
		return(true);
		}

	static __thread huge PList_lastLoadTypeThread=0;
huge PList_lastLoadType() { return(PList_lastLoadTypeThread); }
void PList_set_lastLoadType(huge flag) { PList_lastLoadTypeThread=flag; }

bool isUtf16(int count,pointer block) {
	unsigned char *cp=block;
	if (count<2) return(0);
	if (cp[0]==0xFE && cp[1]==0xFF) return(1);
	return(cp[0]==0xFF && cp[1]==0xFE && !(count>=4 && !cp[2] && !cp[3]));
	}

Char utf16_ToText(int count,pointer block) {
	unsigned char *cp=block; int lo=(cp[0]==0xFE); int nel=count/2-1;
	if (count&1) OAbort("UTF-16 text with an odd number of bytes.");
	if (nel>(Memory_alocO_max()-4)/4) OAbort("UTF-16 text of %d characters is too large.",nel);
	cp+=2;

	cleanC Char raw=allocC(((size_t)nel+1)*2);
	unsigned short *u16=(unsigned short*)raw;
	for(int j=0;j<nel;++j) u16[j]=(unsigned short)((cp[2*j+1-lo]<<8)|cp[2*j+lo]);
	while(nel && !u16[nel-1]) --nel;
	for(int j=0;j<nel;++j) if (!u16[j]) OAbort("NUL inside the UTF-16 text (offset %d).",2*j+2);

	int faults=0; Char text=u2_ToUc(u16,nel,&faults);
	if (faults) { freeO(text); OAbort("UTF-16 text with %d unpaired surrogates.",faults); }
	return(text);
	}

Obj PList_FromBlock(int count,pointer block,uhuge flags) {

	if (flags&~PLIST_KNOWN) OAbort("bad flags 0x%llx for XML.",flags);

	if (!block) OAbort("Null data!");

	bool wide=isUtf16(count,block);
	cleanO Char text=(wide ? utf16_ToText(count,block) : 0);
	if (wide) { if (!text) return(0); block=text; count=cs_length(text); }
	ei (count>=3 && 0==cs_blockCmp(block,BOMx3,3)) { block=(char *)block+3; count-=3; }

	for(int j=0;j<count;++j) {
		int cc= *(Char)(block+j);
		if (!cc) {
			for(int k=j+1;k<count;++k)
				if (*(Char)(block+k)) OAbort("NUL byte inside the XML text (offset %d).",j);
			count=j; break;
			}
		}

	Self self=alocS(sizeat(Self));
		_ blob=block;
		_ blobNel=count;
		_ wide=wide;
		_ flags=flags;
	if (_ blobNel<16) abortP("Not enough data!");

	if (!ptrLoadTop(self)) return(0);

 	huge formats=hasFlag2(PLIST_FORMATS);
	if (_ apple==1) {
		if (formats!=0 && !hasFlag2(PLIST_Apple)) abortP("APPLE XML was not allowed");
		}
	if (_ apple==0) {
		if (formats!=0 && !hasFlag2(PLIST_Coda_C)) abortP("Coda_C XML was not allowed");
		}

	cleanO Obj obj=ptrLoadItem(self,0); if (!obj) return(0);
		if (!ptrCount(self)) return(0);
		if (!ptrToken(self,0)) return(0);
		if (_ apple==1 && cs_exact(_ a,"/plist"))    ;
		ei (_ apple==0 && cs_exact(_ a,"/codalist")) ;
		else abortP("last token must be </plist|codalist> got <%s>",_ a);

	if (hasFlag(PLIST_NoTrailing) && !xmlTrailingOk(self)) return(0);
	PList_set_lastLoadType(_ apple ? PLIST_Apple : PLIST_Coda_C);

 	if (obj==aNull) return JsonNull_Value();

	return(keepO(obj));
	}

	static char cdkeysta[]="<![CDATA["; static_assert(sizeof(cdkeysta)-1==9,"sklen?");
	static char cdkeyend[]="]]>";       static_assert(sizeof(cdkeyend)-1==3,"eklen?");
	static int ptr_cdata(Self self,int ix,int *lines) {
		   static int sklen=sizeof(cdkeysta)-1;
		   static int tklen=sizeof(cdkeysta)-1+sizeof(cdkeyend)-1;
		int remain=_ blobNel - ix;
		if (remain<tklen || !cs_prefix(cdkeysta,(Char)_ blob+ix)) return(0);
		int nel=remain-tklen+1;
		char* cp=(Char)_ blob+ix+sklen;
		int nlf=0;
		for(int j=0;j<nel;++j) {
			if (cp[j]=='\n') ++nlf;
			if (cs_prefix(cdkeyend,cp+j)) {
				if (lines) *lines=nlf;
				return(tklen+j);
				}
			}
		return(0);
		}

int PList_cdata_move(char *dest,char *sour,int remain,int *bytes) {
	   static int sklen=sizeof(cdkeysta)-1;
	   static int tklen=sizeof(cdkeysta)-1+sizeof(cdkeyend)-1;
	if (remain<tklen || !cs_prefix(cdkeysta,sour)) return(0);
	int nel=remain-tklen+1;
	char* cp=sour+sklen;
	for(int j=0;j<nel;++j) {
		if (cs_prefix(cdkeyend,cp+j)) {
			*bytes=j;
			for(int k=0;k<j;++k) dest[k]=cp[k];
			return(tklen+j);
			}
		}
	return(0);
	}

	static pointer table[]={
		&OClass(Char), &OClass(Huge), &OClass(Bool),
		&OClass(Real), &OClass(Data), &OClass(DateString),
		0};

Obj PLIst_leafToClass(char *xmlkind,bool apple) {
	void **vpp=0;
	for(int j=0;0!=(vpp=table[j]);++j) {
		Obj cobj=(*vpp);
		Char str=obj_(xmlTag,cobj);
		if (cs_exact(str,xmlkind)) return(cobj);
		}
	if (apple) return(0);
 	return CLIst_leafToClass(xmlkind);
 	}

bool PList_leafClass(Obj obj,bool apple) {
	CodaCLASS *clas=classO(obj);
	void **vpp=0;
	for(int j=0;0!=(vpp=table[j]);++j) {
		Obj cobj=(*vpp);
		if (clas==classO(cobj)) return(1);
		}
	if (clas== &Isa_ConstChar) return(1);
	if (apple) return(0);
	return CList_leafClass(obj);
	}

	static char *xmlkeya[]={"amp;","lt;","gt;","quot;","apos;",NULL};
	static char  xmlchra[]="&<>\"\'";

	static int decode1amp(char *string,int j,int *kp) {
		char *str=string+j+1;
		int x=0; for(x=0;xmlkeya[x];++x) {
			if (cs_prefix(xmlkeya[x],str)) break;
			}
		if (xmlkeya[x]) {
			string[(*kp)++]=xmlchra[x];
			return cs_length(xmlkeya[x]);
			}
		if (*str=='#') {
			++str;
			int pos=cc_pos(';',str);
			if (pos!=EOF) {

				int utf=0,hex=(*str=='x'),digits=0;
				for(const char *dp=str+hex;dp<str+pos;++dp,++digits) {
					int dv=(*dp>='0' && *dp<='9') ? *dp-'0' :
						(hex && *dp>='a' && *dp<='f') ? *dp-'a'+10 :
						(hex && *dp>='A' && *dp<='F') ? *dp-'A'+10 : -1;
					if (dv<0 || digits>=8) return(0);
					utf=utf*(hex?16:10)+dv; if (utf>UTF8max) return(0);
					}
				if (utf<=0 || !digits || (utf>=0xD800 && utf<=0xDFFF)) return(0);

				char *buff=string+(*kp);
				char *endcp=uc_encode(buff,utf,0);
				int len=endcp-buff; if (len<1 || len>4) return(0);
				(*kp)+=len;
				return(pos+2);
				}
			}
		return(0);
		}

bool PList_stringDecode(char *string,int *errPos) {
	int j,k,len=cs_length(string);
	for(j=0,k=0;j<len;++j) {
		int cc=string[j];
		if (cc=='&') {
			int len=decode1amp(string,j,&k);
			if (!len) {
				if (errPos) *errPos=j;
				return(0);
				}
			j+=len;
			}
		ei (cc=='<') {
			int bytes=0,size=PList_cdata_move(string+k,string+j,len-j,&bytes);
			if (!size) { string[k++]=cc; continue; }
			j+=size-1;
			k+=bytes;
			}
		else { string[k++]=cc; }
		}
	string[k]=0;
	return(1);
	}

	#define isXmlCtl(c) (((unsigned char)(c))<0x20 && (c)!='\t' && (c)!='\n')

static int encodedLength(char *a) {
	int len=0;
	for(int j=0;a[j];++j) {
		int cc=a[j];
		if (cc=='&') len+=5;
		ei (cc=='<' || cc=='>') len+=4;
		ei (isXmlCtl(cc)) len+=(cc>=10 ? 5 : 4) ;
		else ++len;
		}
	return(len);
	}

	static char *enckeya[]={"amp;","lt;","gt;","#38;"};
	static char  encchra[]="&<>&";
	static char *ituneka[]={"#38;","lt;","gt;","amp;"};

char* PList_stringEncode(int bufsize,char *buffer,char *a,Char *extra,bool amp38) {
	bufsize-=6;
	if (extra) {
		int size=encodedLength(a)+1;
		if (size>bufsize) {
			if ((huge)size > Memory_alocO_max())
				OAbort("%s; text is %d bytes encoded, the limit is %lld.",
					__func__,size,(long long)Memory_alocO_max());
			bufsize=size; buffer=alocO(size); *extra=buffer;
			}
		}
	int k=0;
	for(int j=0;a[j];++j) {
		int cc=a[j];
		if (k>=bufsize) OAbort("%s; overflow %d.",__func__,k);
		if (isXmlCtl(cc)) { snprintf(buffer+k,8,"&#%d;",cc); k+=cs_length(buffer+k); continue; }
		int p=cc_pos(cc,encchra);
		if (p==EOF)	{ buffer[k++]=cc; }
		  else	{
			char *key=(!amp38 ? enckeya[p] : ituneka[p]);
			snprintf(buffer+k,8,"&%s",key);
			k+=cs_length(key)+1;
			}
		}
	buffer[k]=0;
	return(buffer);
	}

	#define BLEN (4096+4096)
	typedef struct PLPTR2_ {
		int  iLevel;
		bool failed;
		uhuge flags;
		huge nodes;
		char b[BLEN+16];
		oPrintf oprintf;
		Obj stream;
		} *PLPTR2;
	#undef  Self
	#define Self PLPTR2

	#define ePrintf(...) ((void)( self->oprintf(self->stream,__VA_ARGS__)<0 && (self->failed=1) ))

#if _WIN32
int $FORMAT23 FILE_printf(FILE *os,const char *format,...) {
	va_list ap; va_start(ap,format); int len=vfprintf(os,format,ap); va_end(ap);
	return(ferror(os) ? EOF : len);
	}
#endif

	static pointer saveItem(Self self,Obj obj,int isArray,int indent) ;

Obj PList_toStream(Obj stream,Obj container,uhuge flags) {

	if ((flags&~PLIST_KNOWN) || PList_fmtBad(flags,PLIST_Apple|PLIST_Coda_C)
		|| (flags&(PLIST_Apple|PLIST_Coda_C))==(PLIST_Apple|PLIST_Coda_C))
			OAbort("bad flags 0x%llx for XML.",(uhuge)flags);

	oPrintf oprintf=(pointer)FILE_printf;
	if (hasFlag2(PLIST_ObjectStream)) {
		oprintf=OResponds(stream,oPrintf);
		if (!oprintf) OAbort("stream does not respond to: %s",sig_oPrintf);
		}
	if (!stream)    OAbort("Void stream?");
	if (!container) OAbort("Void container?");
	Self self=alocS(sizeat(Self));
		_ flags=flags;
		_ oprintf=oprintf;
		_ stream=stream;

	if (hasFlag(PLIST_Apple) && !hasFlag(PLIST_NoEncoding))
		ePrintf("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");

	if (hasFlag(PLIST_Apple)) {

		if (!hasFlag(PLIST_NoDoctype))
			ePrintf("<!DOCTYPE plist PUBLIC \"-/" "/Apple%s/" "/DTD PLIST 1.0/" "/EN\" "
				"\"http:/" "/www.apple.com/DTDs/PropertyList-1.0.dtd\">\n",
				(hasFlag(PLIST_AddComputer)?" Computer":""));
		if (!hasFlag(PLIST_NoPVersion)) ePrintf("<plist version=\"1.0\">\n");
		  else						   ePrintf("<plist>\n");
		if (!saveItem(self,container,2,-1)) return(0);
		ePrintf("</plist>\n");
		}
	  else	{

		if (!hasFlag(PLIST_NoDoctype))
		ePrintf("<!DOCTYPE codalist SYSTEM \"http:/" "/www.coda-c.com/dtds/codalist.dtd\">\n");
		ePrintf("<codalist>\n");
		if (!saveItem(self,container,2,-1)) return(0);
		ePrintf("</codalist>\n");
	  	}
	if (_ failed) return FileMem_streamError(_ stream,_ flags);
	return(container);
	}

	static void indentEqn(Self self,int indent) {
		char a[32];
		int j; for(j=0;j<indent && j<20;++j) a[j]='\t';
		a[j]=0;
		if (j>0) ePrintf("%s",a);
		}

	static void Data2_PLData2os(Self self,int chunk,int indent,Char str) ;

	static pointer saveLeaf(Self self,Obj obj,int isArray,int indent) {
		if (!PList_leafClass(obj, hasFlag(PLIST_Apple)) ) {
			if (isa_(obj,HugeUID)) {
				HugeUID hhh=obj;
				cleanO Dictionary cfuid=newO(Dictionary);
				Dict_take(cfuid,"CF$UID",Huge_Value(*hhh));
				return saveItem(self,cfuid,isArray,indent);
				}
			if (obj==0 || isa_JsonNull(obj)) {
				if(hasFlag(PLIST_Apple)) {
					if (hasFlag(PLIST_Strict))
						OAbort("Strict: <null> is not allowed in Apple XML.");
					cleanO Dictionary cfnull=newO(Dictionary);
					Dict_take(cfnull,"CF$Null",Bool_Value(1));
					return saveItem(self,cfnull,isArray,indent);
					}
				  else {
					int leaf=(isArray==2);
					int dent=(isArray &1);
					if (dent && !leaf) { indentEqn(self,indent); ePrintf("\t"); }

					ePrintf("<null/>\n");
					return(self);
					}
				}
			OAbort("class[%s] is not a supported leaf type.",kindO(obj));
			}
		Char kind=obj_(xmlTag,obj); if (!kind) OAbort("[%s] not is supported a leaf type?",kindO(obj));
		cleanO Char aa=obj_(ToString,obj);
		if (!aa) OAbort("class[%s] did not produce a string with 'ToString'.",kindO(obj));

		Char extra=0;
		if (!isa_(obj,Data)) {
			if (!PList_stringEncode(BLEN,_ b,aa,&extra,hasFlag(PLIST_Amp38))) return(0);
			}
		cleanO Char temp=extra;
		char *buffer=(temp?temp:_ b);

		int leaf=(isArray==2);
		int dent=(isArray &1);
		if (!isArray && (hasFlag(PLIST_NL4Leafs) || isa_(obj,Data))) {
			ePrintf("\n");
			dent=1;
			}
		if (dent && !leaf) { indentEqn(self,indent); ePrintf("\t"); }

		if (isa_(obj,Bool)) ePrintf("<%s/>\n",buffer);
		ei (isa_(obj,Data)) {
			Data2_PLData2os(self,PList_chunk(_ flags),indent+1-leaf,aa);
			}
		else ePrintf("<%s>%s</%s>\n",kind,buffer,kind);

		if (hasFlag(PLIST_Apple) && isa_(obj,Char) && uc_faults(buffer))
			OAbort("Non-UTF8 string(%s)",buffer);

		if (isa_(obj,DateString)) {
			if (!DateString_toGmtime(buffer)) return(0);
			}

		return(self);
		}

	static pointer saveKey(Self self,char *tag,char *word) {
		Char extra=0;
		if (!PList_stringEncode(BLEN,_ b,word,&extra,hasFlag(PLIST_Amp38))) return(0);
		cleanO Char temp=extra;
		char *buffer=(temp?temp:_ b);
		ePrintf("<%s>%s</%s>",tag,buffer,tag);
		if (hasFlag(PLIST_Apple) && uc_faults(buffer))
			OAbort("Non-UTF8 Dict Key(%s)",buffer);
		return(self);
		}

	static pointer autoName(Self self,Obj container) {
		if (!hasFlag(PLIST_Apple) && OResponds(container,get_name)) {
			Char name=obj_(get_name,container);
			if (name && *name) return saveKey(self,"keyword",name);
			}
		return(self);
		}

	static pointer plist3Array(Self self,Array container,int indent) {
		if (Array_isaSet(container) && hasFlag(PLIST_Strict) && hasFlag(PLIST_Apple)) {
			OAbort("Strict: <Set> not allowed in Apple PList as <array>.");
			}
		indentEqn(self,indent);
		if (!autoName(self,container)) return(0);
		int j,nel=Array_get_count(container);
		if (nel==0) { ePrintf("<%s/>\n","array"); return(self); }
		ePrintf("<%s>\n","array");
		for(j=0;j<nel;++j) {
			Obj obj=Array_subInt(container,j);
			if (!saveItem(self,obj,1,indent)) return(0);
			}
		indentEqn(self,indent);
		ePrintf("</%s>\n","array");
		return(self);
		}

	static pointer plist3Dict(Self self,Dictionary container,int indent) {
		indentEqn(self,indent);
		if (!autoName(self,container)) return(0);
		int j,nel=Dictionary_get_count(container);
		if (nel==0) { ePrintf("<%s/>\n","dict"); return(self); }
		ePrintf("<%s>\n","dict");
		cleanC Pointer vector=Dictionary_AllKeysC(container);
		if (hasFlag(PLIST_SortKeys)) pointer_sort2(vector,nel,strcmp);
		for(j=0;j<nel;++j) {
			char *cp=vector[j];
			Obj obj=Dictionary_keywordFromWord(cp)->item;
			indentEqn(self,indent);
			ePrintf("\t");
			if (!saveKey(self,"key",cp)) return(0);
			if (!saveItem(self,obj,0,indent)) return(0);
			}
		indentEqn(self,indent);
		ePrintf("</%s>\n","dict");
		return(self);
		}

	static pointer saveItem(Self self,Obj obj,int isArray,int indent) {
		if (++_ iLevel>MAX_PLEVEL) OAbort("too many levels(%d). Circular?",_ iLevel);
		if (++_ nodes>PLIST_MAX_NODES)
			OAbort("more than %d nodes; shared containers expanding?",(int)PLIST_MAX_NODES);
		if (_ failed) return FileMem_streamError(_ stream,_ flags);

		if (isa_(obj,Dictionary)) {
			if (!isArray) ePrintf("\n");
			if (!plist3Dict(self,obj,indent+1)) return(0);
			}
		ei (isa_(obj,Array)) {
			if (!isArray) ePrintf("\n");
			if (!plist3Array(self,obj,indent+1)) return(0);
			}
		ei (isa_(obj,Keyword)) {
			if (hasFlag(PLIST_Apple)) OAbort("Keyword is not supported for Apple PLists");
			Keyword kkk=obj;
			ePrintf("\t");
			if (!saveKey(self,"keyword",kkk->word)) return(0);
			if (!saveItem(self,kkk->item,0,indent)) return(0);
			}
		else {
			if (!saveLeaf(self,obj,isArray,indent)) return(0);
			}
		--_ iLevel;
		return(self);
		}

	static char* data2White(int ix,int chunk,int indent,int atend) {
		if (chunk<=0) return(0);
		if (ix%chunk && !atend) return(0);
		static __thread char buf[32]="";
		char *cp=buf; *cp++ ='\n';
		int j; for(j=0;j<indent && j<20;++j) *cp++ = '\t';
		*cp=0;
		return(buf);
		}

	static void Data2_PLData2os(Self self,int chunk,int indent,Char str) {
		if (chunk && (chunk<4 || chunk>4095)) chunk=72;
		ePrintf("<%s>","data");

		char work[2048]; int pos=0;
		int j,cc;
 		for(j=0;0!=(cc=str[j]);++j) {
 			char *temp=data2White(j,chunk,indent,0);
			if (temp) {
				int lll=cs_length(temp);
				if (pos+lll+2>(int)sizeof(work)) { work[pos]=0; ePrintf("%s",work); pos=0; }
				cs_strcopy(work+pos,temp); pos+=lll;
				}
			if (pos+2>(int)sizeof(work)) { work[pos]=0; ePrintf("%s",work); pos=0; }
			work[pos++]=cc;
 			}
		char *temp=data2White(j,chunk,indent,1);
		if (temp) {
			int lll=cs_length(temp);
			if (pos+lll+2>(int)sizeof(work)) { work[pos]=0; ePrintf("%s",work); pos=0; }
			cs_strcopy(work+pos,temp); pos+=lll;
			}
		work[pos]=0;
		if (pos) ePrintf("%s",work);
 		ePrintf("</%s>\n","data");
 		}

	typedef struct { void *context; int (*fun)(const void *aa, const void *bb, void *context); } ZsortData;

#if __linux__
	static int zsortSwap(const void *aa, const void *bb,void *context) {
		ZsortData *data=(ZsortData*)context;
		return data->fun(*((void **)aa),*((void **)bb),data->context);
		}
#else
	static int zsortSwap(void *context, const void *aa, const void *bb) {
		ZsortData *data=(ZsortData*)context;
		return data->fun(*((void **)aa),*((void **)bb),data->context);
		}
#endif

void pointer_sort(pointer base,int nel,void *IfunVVC,void *context) {
	if (nel<2 || !base) return;
	ZsortData tmp; tmp.context=context; tmp.fun=IfunVVC;
	#if __linux__
		qsort_r(base, nel, sizeof(void *), zsortSwap, &tmp);
	#elif _WIN32
		qsort_s(base, nel, sizeof(void *), zsortSwap, &tmp);
	#elif __APPLE__
		qsort_r(base, nel, sizeof(void *), &tmp, zsortSwap);
	#else
		#error "pointer_sort: unknown operating system";
	#endif
	}

	typedef int (*cmpReff)(const void *, const void *);

#if __linux__
	static int zsortReff(const void *aa, const void *bb,void *fun) {
		return ((cmpReff)fun)(*((void **)aa),*((void **)bb));
		}
#else
	static int zsortReff(void *fun, const void *aa, const void *bb) {
		return ((cmpReff)fun)(*((void **)aa),*((void **)bb));
		}
#endif

void pointer_sort2(pointer base,int nel,void *IfunVV) {
	if (nel<2 || !base) return;
	#if __linux__
		qsort_r(base, nel, sizeof(void *), zsortReff, IfunVV);
	#elif _WIN32
		qsort_s(base, nel, sizeof(void *), zsortReff, IfunVV);
	#elif __APPLE__
		qsort_r(base, nel, sizeof(void *), IfunVV, zsortReff);
	#else
		#error "pointer_sort2: unknown operating system";
	#endif
	}

	#include <math.h>
	#include <time.h>

	#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
		#define bswap32host(x) (x)=__builtin_bswap32(x)
		#define bswap64host(x) (x)=__builtin_bswap64(x)
	#else
		#define bswap32host(x)
		#define bswap64host(x)
	#endif

enum {  MarkerNull=0x00, MarkerFalse=0x08, MarkerTrue=0x09, MarkerFill=0x0F, MarkerInt=0x10,
        MarkerReal=0x20, MarkerDate =0x33, MarkerData=0x40, MarkerASCII=0x50,
		MarkerUnicode16=0x60, MarkerUID=0x80, MarkerArray=0xA0, MarkerSet=0xC0, MarkerDict=0xD0 };

	#define delta_1970_2001 978307200

	typedef unsigned long long uhuge;
	typedef unsigned char      uchar;

	typedef struct {
		uchar unused[6],offsWid,refSize;
		uhuge nObj,topZero,offsAt;
		} Trailer;

	static_assert(sizeof(Trailer)==32,"Wrong Trailer/end-block size?");

	static Char ANull=Os("<0?>");

	typedef struct { uchar magicXXX[6],versionXXX[2]; } Header;

	typedef struct PLPTR3_ { uchar* blob; int blobNel; Trailer ender; Obj *cache; unsigned int *uses;
		huge nodes,text; uhuge flags; } *PLPTR3;
	#undef  Self
	#define Self PLPTR3

	#define numObjects	self->ender.nObj
	#define topObject	self->ender.topZero
	#define offsetsAt	self->ender.offsAt
	#define offWidth	self->ender.offsWid
	#define refWidth	self->ender.refSize

	static uhuge getint(uchar *data,int size) {
		uhuge ival=0; Assert_(size>=1 && size<=8);
		for(int j=0;j<size;++j) ival=(ival<<8)+data[j];
		return(ival);
		}
	static uhuge getoffset(Self self,int at) {
		return getint(_ blob + offsetsAt + (uhuge)at * offWidth, offWidth);
		}

	static bool bpFits(Self self,const uchar *cp,uhuge count,uhuge unit) {
		uhuge used=(uhuge)(cp - _ blob);
		if (used>offsetsAt || unit==0) return(false);
		return count <= (offsetsAt-used)/unit;
		}

 	#include <errno.h>

#if _WIN32
static huge coda_days(huge year,int mon,int mday) {
	year -= (mon<2);
	huge era=(year>=0 ? year : year-399)/400;
	int yoe=(int)(year-era*400), doy=(153*(mon<2 ? mon+10 : mon-2)+2)/5+mday-1;
	return era*146097 + yoe*365+yoe/4-yoe/100+doy - 719468;
	}

static time_t coda_timegm(const struct tm *when) {
	return (time_t)(coda_days(when->tm_year+1900LL,when->tm_mon,when->tm_mday)*86400
		+ when->tm_hour*3600LL + when->tm_min*60 + when->tm_sec);
	}

static struct tm *coda_gmtime(const time_t *clock,struct tm *out) {
	huge days=*clock/86400; int secs=(int)(*clock%86400);
	if (secs<0) { secs+=86400; --days; }
	huge z=days+719468, era=(z>=0 ? z : z-146096)/146097;
	int doe=(int)(z-era*146097), yoe=(doe-doe/1460+doe/36524-doe/146096)/365;
	int doy=doe-(365*yoe+yoe/4-yoe/100), mp=(5*doy+2)/153, mon=(mp<10 ? mp+2 : mp-10);
	huge year=yoe+era*400+(mon<2);
	memset(out,0,sizeof(*out));
	out->tm_year=(int)(year-1900); out->tm_mon=mon; out->tm_mday=doy-(153*mp+2)/5+1;
	out->tm_hour=secs/3600; out->tm_min=secs/60%60; out->tm_sec=secs%60;
	out->tm_wday=(int)(((days+4)%7+7)%7); out->tm_yday=(int)(days-coda_days(year,0,1));
	return out;
	}

#define timegm(when) coda_timegm(when)
#endif

	static struct tm *bpGmtime(const time_t *clock,struct tm *out) {
	#if _WIN32
		return coda_gmtime(clock,out);
	#else
		return gmtime_r(clock,out);
	#endif
 		}

	static void *bplistAbort(Self self,Char msg) { (void)self;
		Error_F("ABin_FromBlock; %s",msg);
		freeO(msg);
		return(0);
		}

  	#define abortF(...)	return bplistAbort(self,Char_F(__VA_ARGS__))

	static void *bplistTop(Self self) ;
	static void *bplistObject(Self self,int idx,int level,bool isakey) ;

Obj ABin_FromBlock(int count,pointer block,uhuge flags) {

	if (flags&~PLIST_KNOWN) OAbort("bad flags 0x%llx for Apple Binary.",flags);

	Self self=alocS(sizeat(Self));
		_ blob=block;
		_ blobNel=count;
		_ flags=flags;
	if (!block) abortF("null block");
	if (_ blobNel<(int)sizeof(_ ender)+(int)sizeof(Header)+1) abortF("file too small");
		if (!bplistTop(self)) return(0);
	size_t cacheBytes=(size_t)numObjects*sizeof(Obj);
	_ cache=allocC(cacheBytes); cs_blockZero(_ cache,cacheBytes);
	size_t usesBytes=(size_t)numObjects*sizeof(unsigned int);
	_ uses=allocC(usesBytes); cs_blockZero(_ uses,usesBytes);

	void* obj=bplistObject(self,topObject,0,0);

	for(uhuge j=0;j<numObjects;++j) if (_ cache[j]) freeO(_ cache[j]);
	freeC(_ cache);
	freeC(_ uses);
	if (obj) PList_set_lastLoadType(PLIST_Binary);
	if (obj==ANull) return JsonNull_Value();
	return(obj);
	}

	static void *bplistTop(Self self) {

		if (memcmp("bplist0",_ blob,7)) abortF("BP: bad magic/header.");

		memcpy(&_ ender,_ blob+_ blobNel - sizeof(_ ender),sizeof(_ ender));

			bswap64host(numObjects);
			bswap64host(topObject);
			bswap64host(offsetsAt);

		if (numObjects > 0x7FFFFFFF) abortF("BP: too many objects.");
		if (offsetsAt  > 0x7FFFFFFF) abortF("BP: off tbl off too large.");
		if (numObjects < 1) 		 abortF("BP: no objects.");
		if (topObject >= numObjects) abortF("BP: bad top object.");
		if (offsetsAt  < 9) 		 abortF("BP: off tbl off too small.");
		if (offsetsAt >= _ blobNel-sizeof(_ ender))
									 abortF("BP: size %d OTO %d",_ blobNel,(int)offsetsAt);
		if (offWidth<1||offWidth>8)  abortF("BP: offWidth bad %d",offWidth);
		if (refWidth<1||refWidth>8)	 abortF("BP: refWidth bad %d",refWidth);

		uhuge tablesize = numObjects * offWidth;
		if ( ((uhuge)_ blobNel) != offsetsAt + tablesize + sizeof(_ ender))
									 abortF("BP: file size recompute error.");
		for(int j=0;j< (int)numObjects;++j) {
			uhuge off=getoffset(self,j);
			if (off< (int)sizeof(Header) || off>=offsetsAt) abortF("BP: obj #%d bad",j);
			}

		return(self);
		}

	static void *buildDict(Self self,void *dict,int level,uhuge nel,uchar *args) {
		++level;
		for(uhuge j=0;j<nel;++j) {
			uhuge k=getint(args+j*refWidth,refWidth);
			if (k>=numObjects) abortF("BP: Dict: Key range error %llu/%llu.",k,numObjects);
			cleanO Char key=bplistObject(self,(int)k,level,1); if (!key) return(0);
			if (hasFlag(PLIST_Strict) && Dict_sub(dict,key)) abortF("Strict: duplicate key '%.40s'",key);

			k=getint(args+(nel+j)*refWidth,refWidth);
			if (k>=numObjects) abortF("BP: Dict: Obj range error %llu/%llu.",k,numObjects);
			Obj obj=bplistObject(self,(int)k,level,0); if (!obj) return(0);

			if (Dict_sub(dict,key)) { if (obj!=ANull) freeO(obj); continue; }
			if (obj==ANull) obj=JsonNull_Value();
			Dict_take(dict,key,obj);
			}
		return(dict);
		}

	static void *buildArray(Self self,void *array,int level,uhuge nel,uchar *args) {
		++level;
		for(uhuge j=0;j<nel;++j) {
			uhuge k=getint(args+j*refWidth,refWidth);
			if (k>=numObjects) abortF("BP: Array: Obj range error %llu/%llu.",k,numObjects);
			Obj obj=bplistObject(self,(int)k,level,0); if (!obj) return(0);
			if (obj==ANull) obj=0;
			Array_take(array,obj);
			}
		return(array);
		}

	static bool bpTextOk(Self self,uhuge bytes) {
		_ text+=(huge)bytes;
		return(_ text<=PLIST_MAX_TEXT);
		}

	static void *bplistObject(Self self,int idx,int level,bool isakey) {
		if (level>=MAX_PLEVEL) abortF("BPO; too many levels, %d",level);
		if (!isakey && ++_ nodes>PLIST_MAX_NODES)
			abortF("BPO; more than %d nodes; shared containers expanding?",(int)PLIST_MAX_NODES);

		huge off=getoffset(self,idx);

		uchar *cp=(unsigned char *)_ blob+off;
		uchar mark= *cp++;
		uchar nib1= mark & 0xF0;
		uchar nib2= mark & 0x0F;

		if (isakey && nib1!=MarkerASCII && nib1!=MarkerUnicode16)
			abortF("BPO; dict key !ASCII,!UTF 0x%02x",mark);

		if ((nib1==MarkerDict || nib1==MarkerArray || nib1==MarkerSet) && _ cache[idx] &&
			_ uses[idx]<PLIST_MAX_SHARE) { ++_ uses[idx]; return keepO(_ cache[idx]); }

		uhuge nel=nib2;
		if (nel==0x0F)	{
			if (!bpFits(self,cp,1,1)) abortF("BPO: truncated length marker.");
			uchar intmark= *cp++;
			if ((intmark & 0xF0)!=MarkerInt) abortF("BPO: intmark error.");
			int shift=(intmark & 0x0F);
			if (shift>3)	abortF("BPO; intmark shift error.");
			int valSize = 1<<shift;
			if (!bpFits(self,cp,valSize,1)) abortF("BPO: truncated length.");
			nel=getint(cp,valSize);
			cp+=valSize;
			}

		int valSize; huge hval;
		const uhuge omax=(uhuge)Memory_alocO_max();
		switch(nib1) {

			case MarkerDict: ;
				if (!bpFits(self,cp,nel,2*(uhuge)refWidth)) abortF("BPO: dict[%llu] past the object area.",nel);
				Dictionary dict=newO(Dictionary);
				if (!buildDict(self,dict,level,nel,cp)) { freeO(dict); return(0); }
				setO(_ cache[idx],dict); _ uses[idx]=1;
				return dict;

			case MarkerSet:
			case MarkerArray: ;
				if (!bpFits(self,cp,nel,refWidth)) abortF("BPO: array[%llu] runs past the object area.",nel);
				Array array=newO(Array);
				if (!buildArray(self,array,level,nel,cp)) { freeO(array); return(0); }
				if (nib1==MarkerSet) Array_toaSet(array);
				setO(_ cache[idx],array); _ uses[idx]=1;
				return array;

			case MarkerUnicode16:
				{ if (!bpFits(self,cp,nel,2)) abortF("BPO: UTF-16[%llu] runs past the object area.",nel);
				if (nel > (omax-4)/4) abortF("BPO: UTF-16[%llu] exceeds the object size limit.",nel);
				if (!bpTextOk(self,3*nel+1))
					abortF("BPO: more than %d bytes of strings and data.",(int)PLIST_MAX_TEXT);

				cleanC Char raw=allocC(((size_t)nel+1)*2);
				unsigned short *u16=(unsigned short*)raw;
				for(uhuge j=0;j<nel;++j) u16[j]=(unsigned short)((cp[2*j]<<8)|cp[2*j+1]);
				u16[nel]=0;

				while(nel && !u16[nel-1]) --nel;
				for(uhuge j=0;j<nel;++j) if (!u16[j]) abortF("BPO: NUL inside a UTF-16 string[%llu].",nel);

				int faults=0; Char ustr=u2_ToUc(u16,(int)nel,&faults);
 				if (faults)	{ freeO(ustr); abortF("UTF-16[%d] -> UTF-8 failed, %d faults.",(int)nel,faults); }
				return(ustr); }

			case MarkerASCII:
				{ if (!bpFits(self,cp,nel,1)) abortF("BPO: ASCII[%llu] runs past the object area.",nel);
				if (nel+1 > omax) abortF("BPO: ASCII[%llu] exceeds the object size limit.",nel);
				if (!bpTextOk(self,nel+1))
					abortF("BPO: more than %d bytes of strings and data.",(int)PLIST_MAX_TEXT);

				while(nel && !cp[nel-1]) --nel;
				if (nel && memchr(cp,0,nel)) abortF("BPO: NUL inside an ASCII string[%llu].",nel);

				cleanO Char retstr=newOC(Char,(int)nel+1);
				cs_blockCopy(retstr,cp,nel);
				if (uc_faults(retstr)) abortF("BPO: ASCII[%llu] is not valid UTF-8.",nel);
				return keepO(retstr); }

			case MarkerUID:
				valSize=nib2+1;
				if (valSize>8)	abortF("BPO; UID/Index nib2 value error.");
				if (!bpFits(self,cp,valSize,1)) abortF("BPO: truncated UID.");
				hval=getint(cp,valSize);
				return HugeUID_Value(hval);

			case MarkerInt:
				if (nib2==4) {
					if (!bpFits(self,cp,16,1)) abortF("BPO: truncated Int.");
					Huge hhh=newOC(Huge,2);
						hhh[1]=getint(cp,8);
						hhh[0]=getint(cp+8,8);
					return(hhh);
					}
				if (nib2>3)	abortF("BPO; Int nib2 shift error.");
				valSize = 1<<nib2;
				if (!bpFits(self,cp,valSize,1)) abortF("BPO: truncated Int.");
				hval=getint(cp,valSize);
				return Huge_Value(hval);

			case (MarkerDate&0xF0):
				if (nib2!=3) abortF("BPO; Date nib2 shift error.");
				$FALLTHRU;

			case MarkerReal:
				{ if (nib2==2) {
					if (!bpFits(self,cp,4,1)) abortF("BPO: truncated Real.");
					uint32_t bits4=(uint32_t)getint(cp,4); float fval; memcpy(&fval,&bits4,sizeof(fval));
 					return Real_Value(fval);
 					}
 				if (nib2!=3) abortF("BPO; Real nib2 shift error.");
				if (!bpFits(self,cp,8,1)) abortF("BPO: truncated Real.");
				uint64_t bits8=getint(cp,8); double dval; memcpy(&dval,&bits8,sizeof(dval));
 				if (nib1==MarkerReal) return Real_Value(dval);

				if (!(dval>=-63145526400.0 && dval<252423993600.0)) abortF("BPO; date out of range.");
				time_t clock=(time_t)floor(dval)+delta_1970_2001;
				struct tm tmbuf; struct tm *when=bpGmtime(&clock,&tmbuf);
				if (!when) abortF("BPO; bad gmtime.");
				return DateString_FromGmtime(when); }

			case MarkerData:
				if (!bpFits(self,cp,nel,1)) abortF("BPO: data[%llu] runs past the object area.",nel);
				if (nel > omax) abortF("BPO: data[%llu] exceeds the object size limit.",nel);
				if (!bpTextOk(self,nel))
					abortF("BPO: more than %d bytes of strings and data.",(int)PLIST_MAX_TEXT);

				return Data_NewBlock(NULL,(int)nel,cp);

			case 0x00:
			if (nib2==MarkerTrue)	return Bool_Value(1);
			if (nib2==MarkerFalse)	return Bool_Value(0);
			if (nib2==MarkerNull)	return ANull;
			default: 				abortF("unknown marker: 0x%02x",mark);
			}
		abortF("Unknown Marker: 0x%02x",mark);
		}

	#include <time.h>
	#include <errno.h>

	typedef struct PLPTR4_ { Obj stream; huge outTell; oWrite owrite; uhuge flags; } *PLPTR4;
	#undef Self
	#define Self PLPTR4

	static pointer ewrite(Self self,pointer buffer,int len) {
		if (len!=_ owrite(_ stream,buffer,len)) return FileMem_streamError(_ stream,_ flags);
		_ outTell+=len;
		return(self);
		}

	#define eWrite(buf,len) if (!ewrite(self,buf,len)) return(0)

static void PList_setoat(Dict objdict,pointer address,huge oat) {
	char key[64]; snprintf(key,sizeof(key),"%p",address);
	if (oat==0) oat=(-2);
	Dict_set(objdict,key,(Obj)(intptr_t)oat);
	}

static huge PList_getoat(Dict objdict,pointer address) {
	char key[64]; snprintf(key,sizeof(key),"%p",address);
	huge oat=(intptr_t)Dict_sub(objdict,key);
	if (!oat) return(EOF);
	if (oat==(-2)) oat=0;
	return(oat);
	}

static int4 PList_flatten(Obj container,Array objlist,Dict objdict,Obj uniquer,Obj *stk,uhuge flags,int level) {
	if (level>=MAX_PLEVEL) { Error_F("too many levels(%d). Circular?",level); return(EOF); }

	bool isbox=(isa_(container,Dict) || isa_(container,Array));
	if (isbox) {
		for(int j=0;j<level;++j) if (stk[j]==container) {
			Error_F("circular reference at level %d. Circular?",level);
			return(EOF);
			}
		huge seen=PList_getoat(objdict,container);
		if (seen>=0) return((int4)seen);
		stk[level]=container;
		}

	bool isadup=0;
	Obj this=Unique_obj(uniquer,container,&isadup,flags);
	if (isadup) {
		int4 isat=PList_getoat(objdict,this); Assert_(isat>=0);
		PList_setoat(objdict,container,isat);
		return(isat);
		}

	int oat=Array_count(objlist);
	Array_addObject(objlist,container);
	PList_setoat(objdict,container,oat);

	if (isa_(container,Dict)) {
		int nnn=Dictionary_count(container);
		cleanC Pointer vector=Dictionary_AllKeysC(container);
		if (hasFlag2(PLIST_SortKeys)) pointer_sort2(vector,nnn,strcmp);
		for(int j=0;j<nnn;++j) {
			cleanO Char word=Char_Value(vector[j]);
			int4 loc1=PList_flatten(word, objlist, objdict,uniquer,stk,flags,level+1); if (loc1<0) return(EOF);
			PList_setoat(objdict,vector[j],loc1);
			}
		for(int j=0;j<nnn;++j) {
			Keyword key=Dictionary_keywordFromWord(vector[j]);
			if (PList_flatten(key->item, objlist, objdict,uniquer,stk,flags,level+1) < 0) return(EOF);
			}
		}
	ei (isa_(container,Array)) {
		int count=Array_count(container);
		for(int j=0;j<count;++j) {
			if (PList_flatten(Array_sub(container,j),objlist,objdict,uniquer,stk,flags,level+1) <0) return(EOF);
			}
		}
	return(oat);
	}

static int byteCount(uhuge count) {
	if (count<=0xFF) return(1);
	ei (count<=0xFFFF) return(2);
	ei (count<=0xFFFFFFFF) return(4);
	return(8);
	}

static pointer writeInt(Self self, uhuge bigint) {
	uchar marker=MarkerInt;
	int nbytes=byteCount(bigint);
	switch(nbytes) {
		case 1: marker |= 0; break;
		case 2: marker |= 1; break;
		case 4: marker |= 2; break;
		default:marker |= 3; break;
		}
	bswap64host(bigint);
    eWrite(&marker, 1);
    eWrite( ((Char)&bigint) + sizeof(bigint) - nbytes, nbytes);
	return(self);
	}

static pointer outref(Self self,Obj ele,Dict objdict,int size) {
	int4 ref=PList_getoat(objdict,ele); Assert_(ref>=0);
	bswap32host(ref);
	eWrite(((Char)&ref)+sizeof(ref)-size,size);
	return(self);
	}

	static int FILE_write(FILE *os,pointer buf,int nel) { return fwrite(buf,1,nel,os); }
	static bool DateString_toReal(DateString obj,double *out) ;

Obj ABin_toStream(Obj stream,Obj container,uhuge flags) {
	if (!stream)    OAbort("Void stream?");
	if (!container) OAbort("Void container?");

	if (PList_knownFmtBad(flags,PLIST_Binary)) OAbort("bad flags 0x%llx for Apple Binary.",flags);

	Self self=alocS(sizeat(Self));
		_ stream=stream;
		_ flags=flags;

	if (hasFlag2(PLIST_ObjectStream)) {
		_ owrite=OResponds(stream,oWrite);
		if (!_ owrite) OAbort("%s; stream does not respond to 'oWrite'",__func__);
		}
	  else {
	  	_ owrite=(pointer)FILE_write;
		}

	cleanO Array objlist=newO(Array);
	cleanO Dict objdict=newO(CDictionary);
	cleanO Obj uniquer=Unique_obj(0,0,0,0);

	Obj stk[MAX_PLEVEL+2]; cs_blockZero(stk,sizeof(stk));
    if (PList_flatten(container,objlist,objdict,uniquer,stk,flags,0) < 0) return(0);
    int nobj=Array_count(objlist);

	huge nodes=1;
	for(int jj=0;jj<nobj;++jj) {
		Obj obj=Array_sub(objlist,jj);
		if (isa_(obj,Dictionary)) nodes+=Dictionary_count(obj);
		ei (isa_(obj,Array)) nodes+=Array_count(obj);
		}
	if (nodes>PLIST_MAX_NODES)
		OAbort("%s; %lld nodes, ABin_FromBlock() reads at most %d",__func__,(huge)nodes,(int)PLIST_MAX_NODES);

	cleanC Char offraw=allocC((size_t)nobj*sizeof(huge)+1); huge *offsets=(huge*)offraw;
	eWrite("bplist00", 8);

    Trailer ender; cs_blockZero(&ender,sizeof(ender));
		ender.nObj=nobj; bswap64host(ender.nObj);
		ender.refSize = byteCount(nobj);
		int refsize=ender.refSize;

    for (int jj=0;jj<nobj;++jj) {
		Obj obj=Array_sub(objlist,jj);
		offsets[jj]=_ outTell;

		if (0) ;
		ei (isa_(obj,DateString)) {
			double date; if (!DateString_toReal(obj,&date)) OAbort("%s; bad date '%s'",__func__,(char*)obj);
			uchar marker=MarkerDate;
			eWrite(&marker,1);
			uint64_t temp; memcpy(&temp,&date,sizeof(temp)); bswap64host(temp);
			eWrite(&temp,sizeof(temp));
			}
		ei (isa_(obj,Char)) {
	    	int count=cs_length(obj);
			int faults=0; uc_scan(obj,count,-1,NULL,&faults);
			if (faults) OAbort("%s; string contains %d faults ?",__func__,faults);
			bool ascii=true; for(int j=0;j<count;++j) if (((uchar *)obj)[j]>=0x80) { ascii=false; break; }
			if (ascii) {
				uchar marker = (MarkerASCII | (count < 15 ? count : MarkerFill));
				eWrite(&marker,1);
				if (count>=15) if (!writeInt(self,count)) return(0);
				eWrite(obj, count);
				}
			else {
				if (4*(huge)count+4 > Memory_alocO_max())
					OAbort("%s; string of %d bytes is too large to convert to UTF-16",__func__,count);
				cleanO Short u16=uc_ToU2(obj,count,NULL);
					if (!u16) OAbort("%s; UTF-16 conversion failed",__func__);
				int nel=Short_count(u16)-1;
				#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
				for(int j=0;j<nel;++j) { uint u=(ushort)u16[j]; u16[j]=(short)(((u<<8)&0xFF00) | (u>>8)); }
				#endif

				uchar marker = (MarkerUnicode16 | (nel < 15 ? nel : MarkerFill));
				eWrite(&marker,1);
				if (nel>=15) if (!writeInt(self,nel)) return(0);
				eWrite(u16, nel*sizeof(short));
				}
			}

		ei (isa_(obj,Real)) {
			uint64_t temp; memcpy(&temp,obj,sizeof(temp)); bswap64host(temp);
			uchar marker = MarkerReal | 3;
			eWrite(&marker,1);
			eWrite(&temp,sizeof(temp));
			}

		ei (isa_(obj,Float)) {
			uint32_t temp; memcpy(&temp,obj,sizeof(temp)); bswap32host(temp);
			uchar marker = MarkerReal | 2;
			eWrite(&marker,1);
			eWrite(&temp,sizeof(temp));
			}

		ei (isa_(obj,Huge) && sizeO(obj)==16) {
			Huge hhh=obj;
			huge h0=hhh[0]; bswap64host(h0);
			huge h1=hhh[1]; bswap64host(h1);
			uchar marker=MarkerInt | 4;
			eWrite(&marker, 1);
			eWrite( ((Char)&h1), sizeof(huge));
			eWrite( ((Char)&h0), sizeof(huge));
			}

		ei (isa_(obj,HugeUID)) {
			uhuge bigint= *( (HugeUID)obj );
			int nbytes=byteCount(bigint);
			uchar marker=MarkerUID | (nbytes-1);
			bswap64host(bigint);
			eWrite(&marker, 1);
			eWrite( ((Char)&bigint) + sizeof(bigint) - nbytes, nbytes);
			}

		ei (isa_(obj,Huge)) {
			if (!writeInt(self, *( (Huge)obj) )) return(0);
			}

		ei (isa_(obj,Bool)) {
			uchar marker =( *( (Bool)obj ) ? MarkerTrue : MarkerFalse);
			eWrite(&marker, 1);
			}

		ei (isa_(obj,Data)) {
			int count=sizeO(obj);
			uchar marker = (MarkerData | (count < 15 ? count : MarkerFill));
			eWrite(&marker,1);
			if (count>=15) if (!writeInt(self,count)) return(0);
			eWrite(obj,count);
			}

		ei (isa_(obj,Dictionary)) {
			int count=Dictionary_count(obj);
			uchar marker = (MarkerDict | (count < 15 ? count : MarkerFill));
			eWrite(&marker,1);
			if (count>=15) if (!writeInt(self,count)) return(0);

			int nnn=Dictionary_count(obj);
			cleanC Pointer vector=Dictionary_AllKeysC(obj);
			if (flags & PLIST_SortKeys) pointer_sort2(vector,nnn,strcmp);
			for(int j=0;j<nnn;++j) {
				if (!outref(self,vector[j],objdict,refsize)) return(0);
				}
			for(int j=0;j<nnn;++j) {
				Keyword key=Dictionary_keywordFromWord(vector[j]);
				if (!outref(self,key->item,objdict,refsize)) return(0);
				}
			}

		ei (isa_(obj,Array)) {
			int count=Array_count(obj);
			uchar marker = (MarkerArray | (count < 15 ? count : MarkerFill));
			if (Array_isaSet(obj))
				  marker = (MarkerSet   | (count < 15 ? count : MarkerFill));
			eWrite(&marker,1);
			if (count>=15) if (!writeInt(self,count)) return(0);
			for(int jj=0;jj<count;++jj) {
				Obj ele=Array_sub(obj,jj);
				if (!outref(self,ele,objdict,refsize)) return(0);
				}
			}

		ei (obj==0 || isa_JsonNull(obj)) {
			uchar marker = MarkerNull;
			eWrite(&marker, 1);
			}

		else OAbort("%s; unknown object(%s) ?",__func__,kindO(obj));
		}

    huge so_far= _ outTell;
	if (so_far>Memory_alocO_max())
		OAbort("%s; output is %lld bytes, ABin_FromBlock() reads at most 16 MiB",__func__,so_far);
    ender.offsAt = so_far; bswap64host(ender.offsAt);
    ender.offsWid = byteCount(so_far);

	int width=ender.offsWid;
    for(int jj=0;jj<nobj;++jj) {
		uhuge swapped=offsets[jj]; bswap64host(swapped);
		eWrite(	((Char)&swapped)+sizeof(swapped)-width,width);
    	}
    eWrite(&ender,sizeof(ender));
	return(container);
	}

static bool DateString_toReal(DateString obj,double *out) {
	struct_tm *when=DateString_toGmtime(obj); if (!when) return(false);
	errno=0; time_t clock=timegm(when);
	if (clock==(time_t)(-1) && errno) {
		Error_F("%s; bad timegm(%s), errno %d ?",__func__,obj,errno);
		return(false);
		}
 	clock -= delta_1970_2001;
	*out=(double)clock;
	return(true);
 	}

static Dictionary Unique_dict(Obj uniquer,Obj obj) {
	Char kind=kindO(obj);
	Dictionary dict=Dict_sub(uniquer,kind);
	if (!dict) { dict=newO(Dictionary); Dict_take(uniquer,kind,dict); }
	return(dict);
	}

static Obj Unique_lookup(Dictionary dict,char *key,Obj obj,bool *isadup) {
	pointer prev=Dict_sub(dict,key);
	if (prev) return(prev);
	Dict_set(dict,key,obj);
	*isadup=0; return(obj);
	}

Obj Unique_obj(Obj uniquer,Obj obj,bool *isadup,uhuge flags) {
	if (!uniquer) return newO(Dictionary);
	if (hasFlag2(BINARY_NoComp)) { *isadup=0; return(obj); }

	bool isChar=isa_(obj,Char);
	bool isHuge=isa_(obj,Huge);
	if (isChar || isHuge) ;
	ei (hasFlag2(BINARY_MaxComp) && (
		isa_(obj,Bool) ||
		isa_(obj,Real) ||
		isa_(obj,Data) ||
		isa_(obj,Float) ||
		isa_(obj,Void) ||
		obj==0)) ;
	else { *isadup=0; return(obj); }

	*isadup=1;

	Dictionary dict=Unique_dict(uniquer,obj);
	if (isChar) return Unique_lookup(dict,(char *)obj,obj,isadup);
	if (!obj) {
		if (!Dict_sub(dict,"null")) { Dict_take(dict,"null",Bool_Value(1)); *isadup=0; }
		return(0);
 		}

	enum { HEXMAX=32 };
	char key[2*HEXMAX+8]; int size=sizeO(obj);
	uchar *bytes=obj;
	if (size<=HEXMAX) {
		for(int j=0;j<size;++j) snprintf(key+2*j,3,"%02x",bytes[j]);
		key[2*size]=0;
		}
	  else {
		uhuge hash=14695981039346656037ULL;
		for(int j=0;j<size;++j) hash=(hash^bytes[j])*1099511628211ULL;
		snprintf(key,sizeof(key),"%d:%016llx",size,hash);
		}
	Obj prev=Unique_lookup(dict,key,obj,isadup);
	if (*isadup && size>HEXMAX && cs_blockCmp(prev,obj,size)) { *isadup=0; return(obj); }
	return(prev);
 	}

bool Json_data2os(oPrintf jprintf,pointer stream,char *str,uhuge flags) {
	int chunk=PList_chunk(flags);
	if (chunk && (chunk<4 || chunk>4095)) chunk=72;

	if (!chunk) return( jprintf(stream,"%s",str)>=0 );

	int len=cs_length(str);
	char buf[chunk+1];
	for(int j=0;j<len;++j) {
		int mod=j%chunk;
		if (mod==0 && jprintf(stream,"\n")<0) return(0);
		buf[mod]=str[j];
		if (mod==chunk-1 || j==len-1) {
			buf[mod+1]=0;
			if (jprintf(stream,"%s",buf)<0) return(0);
			}
		}
	return(1);
	}

	#include <math.h>
	#include <errno.h>

	#define ALEN 4096

	typedef struct PLPTR5_ {
		unsigned char* blob;
		int lno,pos,blobNel,iLevel,nodes;
		uhuge flags;
		char a[ALEN+16];
		} *PLPTR5;
	#undef  Self
	#define Self PLPTR5

	static pointer jsonAbort(Self self,Char msg) {
		Error_F("pos %d: line %d: %s",_ pos,_ lno+1,msg);
		freeO(msg); msg=0;
		return(0);
		}

	#undef  abortP
  	#define abortP(...)	return(jsonAbort(self,Char_F(__VA_ARGS__)))

	static int jsn_getCc(Self self) {
		if (_ pos >= _ blobNel) return(EOF);
		int cc=_ blob[_ pos++];
		if (cc=='\n') ++_ lno;
		return(cc);
		}
	static void jsn_ungetCc(Self self,int count) {
		_ pos-=count;
		if (_ pos<0) _ pos=0;
		}

	static ConstChar kColon=Os(":");
	static ConstChar kComma=Os(",");

Huge negativeHex(char *digits) {
	Huge self=Huge2_FromHex(digits); if (!self) return(0);
	uhuge low=(uhuge)self[0];
	if (sizeO(self)==sizeof(huge)) { *self=(huge)(0-low); return(self); }
	uhuge high=(uhuge)self[1];
	if (high>>63) { freeO(self); OAbort("Bad Value or Range for <integer>"); }
	if (high==0 && low==(1ULL<<63)) { freeO(self); return Huge_Value((huge)low); }
	self[0]=(huge)(0-low);
	self[1]=(huge)(~high+(low==0));
	return(self);
	}

int json5Space(const uchar *s,int room) {
	if (room>=1 && (s[0]=='\v' || s[0]=='\f')) return(1);
	if (room>=2 && s[0]==0xC2 && s[1]==0xA0) return(2);
	if (room<3) return(0);
	int cc=(s[0]<<16 | s[1]<<8 | s[2]);
	if (cc>=0xE28080 && cc<=0xE2808A) return(3);
	if (cc==0xE280A8 || cc==0xE280A9 || cc==0xE280AF || cc==0xE2819F) return(3);
	if (cc==0xE19A80 || cc==0xE38080 || cc==0xEFBBBF) return(3);
	return(0);
	}

	static int jsnSpace(Self self,int pos) {
		if (hasFlag(PLIST_Strict)) return(0);
		return json5Space(_ blob+pos,_ blobNel-pos);
		}

	static huge jsn_ltSize(Self self,int thequote) {
		int backs=0; huge grow=0;
 		for(int j=_ pos; j< _ blobNel;++j) {
			int cc= _ blob[j];
			if (cc==thequote && (backs&1)==0) return(j - _ pos + grow);
			if (cc=='0' && (backs&1)) grow+=2;
			if (cc=='\\') ++backs;
			  else        backs=0;
			}
		return(EOF);
		}

	static inline bool ishexchar(int cc) {
		return ( (cc>='0' && cc<='9') || (cc>='a' && cc<='f') || (cc>='A' && cc<='F') ) ;
		}

	static pointer gethex(Self self,int digits,int *cpointptr) {
		char buf[8];
		for(int j=0;j<digits;++j) {
			int cc=jsn_getCc(self); if (cc==EOF) abortP("EOF Hex[%d]",j);
			if (!ishexchar(cc)) abortP("Bad Hex[%d]= #%d",j,cc);
			buf[j]=cc;
			}
		buf[digits]=0;
		*cpointptr=(int)coda_strtoull(buf,0,16);
		return(self);
		}

	static pointer jsnLoadKey(Self self,Char *extra,int thequote) {
		int cc,p=0;
		huge fullsize=jsn_ltSize(self,thequote); if (fullsize==EOF) abortP("EOF loading KEY.");
		if (fullsize+8 > Memory_alocO_max())
			abortP("string of %lld bytes is too large, the limit is %lld.",
				(huge)fullsize,(huge)Memory_alocO_max()-8);
		int size=(int)fullsize;

		cleanO Char temp=(size<=ALEN ? 0 : newOC(Char,size+8));
		if (temp && !extra) abortP("Item too large: %d w/o extra",size);
		char *buffer=(temp ? temp : _ a);
		int backs=0,rawrun=0;
		while(1) {
			cc=jsn_getCc(self); if (cc==EOF) abortP("EOF in LoadKey.(NEVER)");
			if (cc==thequote && (backs&1)==0) break;
			if (cc=='\\' && !backs) { ++backs; continue; }
			bool escaped=(backs!=0);
			if (!escaped && cc<0x20 && hasFlag(PLIST_Strict))
				abortP("control character 0x%02x in a string (strict JSON needs an escape)",cc);
			if (backs) { backs=0;
				if (hasFlag(PLIST_Strict) && !cc_inString(cc,"\"\\/bfnrtu"))
					abortP("bad escape \\%c in a string",cc);
				if (cc=='b') cc='\b';
				ei (cc=='f') cc='\f';
				ei (cc=='t') cc='\t';
				ei (cc=='r') cc='\r';
				ei (cc=='n') cc='\n';
				ei (cc=='v') cc='\v';
				ei (cc=='\n') continue;
				ei (cc=='\r') {
					if (_ blob[_ pos]=='\n') jsn_getCc(self);
					continue;
					}
				ei (cc==0xE2 && _ blob[_ pos]==0x80 && (_ blob[_ pos+1]&0xFE)==0xA8) {
					_ pos+=2;
					continue;
					}
				ei (cc=='u' || cc=='x' || cc=='0') {
					int cpoint=0;
					if (cc=='0' && cc_is09(_ blob[_ pos])) abortP("bad escape \\0%c in a string",_ blob[_ pos]);
					if (cc!='0' && !gethex(self,(cc=='u' ? 4 : 2),&cpoint)) return(0);

					if (0xD800==(cpoint &0xFC00)) {
						cc=jsn_getCc(self);
						if (cc!='\\') {
							if (cc!=EOF) jsn_ungetCc(self,1);
							}
						  else {
							int c2=jsn_getCc(self);
							if (c2!='u') {
								jsn_ungetCc(self,c2!=EOF ? 2 : 1);
								}
							  else {
								int lowsur=0; if (!gethex(self,4,&lowsur)) return(0);
								if (0xDC00!=(lowsur &0xFC00)) abortP("Bad low surrogate 0x%04x",lowsur);
								cpoint=(((cpoint &0x3FF)<<10 | (lowsur &0x3FF))+0x10000);
								if (cpoint==UTF8max)
									abortP("U+10FFFF in a string: it is reserved for an embedded NUL.");
								}
							}
						}
					ei (0xDC00==(cpoint &0xFC00)) {
						}
					ei (cpoint==0) {
						cpoint=UTF8max;
						}
					if (cpoint>=0xD800 && cpoint<=0xDFFF) {
						if (hasFlag(PLIST_Strict)) abortP("unpaired surrogate \\u%04X in a string",cpoint);
						cpoint=0xFFFD;
						}
					if (p+4>size) abortP("String too large. %d (extra %p) Never?",p,extra);
					char *buff=buffer+p;
					char *endcp=uc_encode(buff,cpoint,0);
					int len=endcp-buff; if (len<1 || len>4) len=0;
					p+=len; rawrun=0;
					continue;
					}
				}
			if (p>=size) abortP("Key|Item too large. %d (extra %p) NEVER",p,extra);
			buffer[p++]=cc; ++rawrun;
			if (rawrun>=4 && cc==0xBF && !memcmp(buffer+p-4,"\xF4\x8F\xBF\xBF",4))
				abortP("U+10FFFF in a string: it is reserved for an embedded NUL.");
			}
		buffer[p]=0;
		if (uc_faults(buffer)) abortP("Non-UTF8 dict:key(%s)",buffer);
		if (temp) *extra=keepO(temp);
		return(self);
		}

	#undef ALEN

	static Obj jsnCheck(Self self,Obj obj) {
		if (!obj) abortP("%s",(OError() ? OError() : "bad value"));
		return(obj);
		}

	static pointer jsnCount(Self self) {
		if (++_ nodes>PLIST_MAX_NODES) abortP("more than %d nodes",(int)PLIST_MAX_NODES);
		return(self);
		}

Obj cfDateData(Keyword key) {
	Obj obj=0; bool date=cs_exact("CF$Date",key->word);
	if (!isa_(key->item,Char) || !(date || cs_exact("CF$Data",key->word))) return(0);
	if (date) obj=DateString_FromString(0,key->item);
	  else    obj=Data_FromString(0,key->item);
	if (!obj) OErrorSet(0);
	return(obj);
	}

				static pointer jsnLoadItem(Self self,char *ender,bool top) ;
	static pointer jsnLoadDict(Self self,Dictionary dict) {
		bool afterComma=false;
		while(1)	{
			static Char ender=Os("}");
			cleanO Obj key=jsnLoadItem(self,ender,0); if (!key) return(0);
			if (key==ender) {
				if (afterComma && hasFlag(PLIST_Strict)) abortP("Dict: comma before the closing brace.");
				break;
				}
			afterComma=false;
			char *name=(isa_(key,Char) ? (char *)key : 0);
			if (!name && !hasFlag(PLIST_Strict)) {
				if (isa_(key,Bool))    name=(*(Bool)key ? "true" : "false");
				if (isa_JsonNull(key)) name="null";
				}
			if (key==kComma || key==kColon || !name) abortP("Bad Dictionary key?");

			cleanO Obj colon=jsnLoadItem(self,0,0); if (!colon) return(0);
			if (colon!=kColon) abortP("Dict: missing colon?");

			cleanO Obj obj=jsnLoadItem(self,0,0); if (!obj) return(0);
			if (obj==kComma || obj==kColon) abortP("Dict: missing value?");
			if (!jsnCount(self)) return(0);
			Dict_set(dict,name,obj);
			cleanO Obj comma=jsnLoadItem(self,ender,0); if (!comma) return(0);
			if (comma==ender) break;
			if (comma!=kComma) abortP("Dict: missing comma?");
			afterComma=true;
			}
		return("OK");
		}

	static pointer jsnLoadArray(Self self,Array array) {
		bool strict=hasFlag(PLIST_Strict); bool afterComma=false; int nitems=0;
		while(1) {
			static Char ender=Os("]");
			cleanO Obj obj=jsnLoadItem(self,ender,0); if (!obj) return(0);
			if (obj==ender) {
				if (strict && afterComma) abortP("Array: comma before the closing bracket.");
				break;
				}
			if (obj==kComma) {
				if (strict && (nitems==0 || afterComma)) abortP("Array: unexpected comma.");
				afterComma=true;
				continue;
				}
			if (obj==kColon) abortP("Colon in array?");
			if (strict && nitems>0 && !afterComma) abortP("Array: missing comma.");
			if (!jsnCount(self)) return(0);
			afterComma=false; ++nitems;
			if (isa_JsonNull(obj)) Array_add(array,0);
			  else Array_add(array,obj);
			}
		return("OK");
		}

	static bool jsonNumberOk(const char *s) {
		if (*s=='-') ++s;
		if (*s=='0') ++s;
		ei (*s>='1' && *s<='9') { while(cc_is09(*s)) ++s; }
		else return(false);
		if (*s=='.') { ++s; if (!cc_is09(*s)) return(false); while(cc_is09(*s)) ++s; }
		if (*s=='e' || *s=='E') { ++s;
			if (*s=='+' || *s=='-') ++s;
			if (!cc_is09(*s)) return(false);
			while(cc_is09(*s)) ++s;
			}
		return(*s==0);
 		}

	static pointer ptrNumber(Self self) {
		const uchar *s=_ blob+_ pos; int room=_ blobNel-_ pos; int j=0;
		if (j<room && (s[j]=='-' || s[j]=='+')) ++j;
		bool hex=(j+1<room && s[j]=='0' && (s[j+1]=='x' || s[j+1]=='X'));
		if (hex) {
			j+=2;
			while(j<room && ishexchar(s[j])) ++j;
			}
		  else {
			while(j<room && ( (s[j]>='0' && s[j]<='9') || s[j]=='.' || s[j]=='e' || s[j]=='E' ||
							  ((s[j]=='-' || s[j]=='+') && j>0 && (s[j-1]=='e' || s[j-1]=='E')) )) ++j;
 			}
		if (j>1000) abortP("number is %d characters long",j);
		Char string=alocS(j+1); cs_blockCopy(string,s,j);
 		_ pos +=j;

		if (hasFlag(PLIST_Strict)) {
			if (hex || !jsonNumberOk(string)) abortP("'%s' is not a JSON number",string);
			}

		if (!hex && (cc_inString('.',string) || cc_inString('e',string) || cc_inString('E',string))) {
			errno=0; char *end=0;
			double dval=coda_strtod(string,&end);
			if (*end) abortP("'%s' is not a number",string);
			if (errno==ERANGE && dval>-1.0 && dval<1.0) errno=0;
			if (errno) abortP("'%s' is out of range for a double",string);

			char buf[64]; coda_snprintf(buf,sizeof(buf),"%.17g",dval);
			if (!isfinite(dval) || cc_inString('.',buf) || cc_inString('e',buf) || cc_inString('E',buf))
				return Real_Value(dval);
			return jsnCheck(self,Huge2_FromString(buf));
 			}
		return jsnCheck(self,Huge2_FromString(string));
		}

	static bool nameCc(int cc,bool notfirst) {
		cc&=0xFF;
		if (cc>127 && cc!=0xFF) return(1);
		if ( (cc>='a' && cc<='z') || (cc>='A' && cc<='Z') || cc=='_' || cc=='$') return(1);
		if (notfirst && (cc>='0' && cc<='9') ) return(1);
		return(0);
		}

	static bool nameAt(Self self,int pos) {
		return(pos<_ blobNel && nameCc(_ blob[pos],1) && !jsnSpace(self,pos));
		}

	static int signedNanInf(Self self) {
		static const char *names[]={"infinity","inf","nan"};
		const uchar *s=_ blob+_ pos; int room=_ blobNel-_ pos;
		if (room<1 || (s[0]!='-' && s[0]!='+')) return(0);
		for(int i=0;i<3;++i) {
			const char *name=names[i]; int j=0;
			while(name[j] && j+1<room && (s[j+1]|0x20)==name[j]) ++j;
			if (name[j]==0 && !nameAt(self,_ pos+j+1)) return(j+1);
			}
		return(0);
		}

	static pointer nameEscape(Self self,char *buf,int *lenptr,bool notfirst) {
		int cc=jsn_getCc(self),cpoint=0;
		if (cc!='u') abortP("'\\' in a name without quotes: only \\uXXXX is allowed");
		if (!gethex(self,4,&cpoint)) return(0);
		int len=(char *)uc_encode(buf,cpoint,0)-buf; buf[len]=0;
		bool ok=(cpoint<128 ? nameCc(cpoint,notfirst) : !json5Space((uchar *)buf,len) && !uc_faults(buf));
		if (!ok) abortP("\\u%04X is not allowed in a name without quotes",cpoint);
		*lenptr=len;
		return(self);
		}

	static void jsndecLevel(const void *vp) {
		Self self=(*(Self*)vp);
		--_ iLevel;
		}
	static void jsnSelfNOP(Self junk) { (void)junk; }

	static Obj jsnLoadItem(Self self,char *ender,bool top) {
		++_ iLevel;
		const $CLEANUP(jsndecLevel) Self selfcopy= self;
			jsnSelfNOP(selfcopy);

		int cc;
		while(1) {
			cc=jsn_getCc(self);
			if (cc==32 || cc=='\t' || cc=='\r' || cc=='\n') continue;
			if (cc==EOF) break;
			int nspace=jsnSpace(self,_ pos-1);
			if (nspace) { _ pos+=nspace-1; continue; }
			if (cc!='/') break;
			if (hasFlag(PLIST_Strict)) abortP("comments are not allowed in strict JSON");
			cc=jsn_getCc(self);
			bool toeol=(cc=='/');
			if (!toeol && cc!='*') abortP("Comment start? Slash with out Slash or asterisk.");
			int stars=0;
			while(1) {
				cc=jsn_getCc(self); if (cc==EOF) break;
				if (toeol && (cc=='\n' || cc=='\r')) break;
				if (!toeol) {
					if (stars && cc=='/') break;
					if (cc=='*') ++stars;
					  else         stars=0;
					}
				}
			}

		if (cc==EOF) abortP("End of File?");

		if (ender && *ender==cc) return(ender);
		if (_ iLevel>MAX_PLEVEL) abortP("too many levels(%d)",_ iLevel);

		if (cc=='{') {
			Dictionary dict=newO(Dictionary);
			if (!jsnLoadDict(self,dict)) { freeO(dict); return(0); }

			if (Dictionary_count(dict)==1 && !hasFlag(PLIST_Strict)) {
				Keyword key=Dictionary_scan(dict);
				if (cs_exact("CF$UID",key->word) && isa_(key->item,Huge)) {
					Huge rrr=key->item;
					HugeUID uuu=HugeUID_Value( *rrr );
					freeO(dict); --_ nodes;
					return(uuu);
					}
				Obj ret=cfDateData(key);
				if (ret) {
					freeO(dict); --_ nodes;
					return(ret);
					}
				}
			return dict;
			}
		if (cc=='[') {
			Array array=newO(Array);
			if (!jsnLoadArray(self,array)) { freeO(array); return(0); }
			return array;
			}

		if (cc==':') return kColon;
		if (cc==',') return kComma;

		if (cc=='\"' || cc=='\'') {
			if (cc=='\'' && hasFlag(PLIST_Strict))
				abortP("single-quoted string (strict JSON needs double quotes)");
			Char extra=0;
			if (!jsnLoadKey(self,&extra,cc)) return(0);
			return(extra ? extra : Char_Value(_ a));
			}

		if (cc_inString(cc,"0123456789-.+")) {
			jsn_ungetCc(self,1);

			int nlen=(hasFlag(PLIST_Strict) ? 0 : signedNanInf(self));
			if (nlen) {
				char name[16]; memcpy(name,_ blob+_ pos,nlen); name[nlen]=0;
				if (top) abortP("unquoted string as only/top object? (%s)",name);
				_ pos+=nlen;
				return Char_Value(name);
				}

			return ptrNumber(self);
			}

		bool escapes=!hasFlag(PLIST_Strict);
		if (nameCc(cc,0) || (cc=='\\' && escapes)) {
			enum { NAMEMAX=512 };
			char name[NAMEMAX+8]; int j=0; bool escaped=0;
			jsn_ungetCc(self,1);
			while(j<=NAMEMAX) {
				if (escapes && _ pos<_ blobNel && _ blob[_ pos]=='\\') {
					++_ pos; escaped=1;
					int len=0; if (!nameEscape(self,name+j,&len,j>0)) return(0);
					j+=len; continue;
					}
				if (j && !nameAt(self,_ pos)) break;
				name[j++]=jsn_getCc(self);
 				}
 			name[j]=0;

			if (j>NAMEMAX) abortP("unquoted name is longer than %d characters",NAMEMAX);
			if (!escaped) {
				if (cs_exact(name,"true"))  return Bool_Value(1);
				if (cs_exact(name,"false")) return Bool_Value(0);
				if (cs_exact(name,"null"))  return JsonNull_Value();
 				}

 			if (hasFlag(PLIST_Strict)) abortP("unquoted string '%s' (strict JSON needs double quotes)",name);
 			if (top) abortP("unquoted string as only/top object? (%s)",name);
			if (uc_faults(name)) abortP("Non-UTF8 unquoted string(%s)",name);
			return Char_Value(name);
			}

		abortP("Bad char: 0x%02x?",cc);
		}

	static bool jsnTrailingOk(Self self) {
		while(1) {
			_ pos=white_comm_skip(_ pos,_ blobNel,_ blob,!hasFlag(PLIST_Strict) );
			int nspace=jsnSpace(self,_ pos); if (!nspace) break;
			_ pos+=nspace;
			}
		if (_ pos < _ blobNel) abortP("characters after the JSON value");
		return(true);
		}

Obj Json_FromBlock(int count,pointer block,uhuge flags) {
	if (!block) OAbort("Null data!");

	if (flags&~PLIST_KNOWN) OAbort("bad flags 0x%llx for JSON.",flags);

	if (count>=3 && 0==cs_blockCmp(block,BOMx3,3)) { block=(char *)block+3; count-=3; }

	for(int j=0;j<count;++j) {
		int cc= *(Char)(block+j);
		if (!cc) {
			for(int k=j+1;k<count;++k)
				if (*(Char)(block+k)) OAbort("NUL byte inside the JSON text (offset %d).",j);
			count=j; break;
			}
		}

	Self self=alocS(sizeat(Self));
		_ blob=block;
		_ blobNel=count;
		_ flags=flags;
	cleanO Obj obj=jsnLoadItem(self,0,1);
	if (obj==kComma || obj==kColon) abortP("',' or ':' where a value was expected.");
	if (obj && !jsnCount(self)) return(0);

	if (obj) {
		if (hasFlag(PLIST_NoTrailing) && !jsnTrailingOk(self)) return(0);
		PList_set_lastLoadType(PLIST_Json);
		}
	return keepO(obj);
	}

static huge json_encodedLength(char *a,uhuge flags) {
	bool noes=hasFlag2(JSON_NoEscapeSlash);
	bool html=hasFlag2(JSON_HTML);
	bool nelf=hasFlag2(JSON5_NoEscLF);
	huge len=0; int lcc=0;
 	for(int j=0;a[j];++j) {
 		int cc=a[j]&0xFF;
		bool es= ( (!noes && !html) || (html && lcc=='<'));
		if ( (es && cc=='/') || cc=='\\' || cc=='\"') len+=2;
		ei (nelf && cc=='\n') ++len;
		ei (cc=='\t' || cc=='\n' || cc=='\r' || cc=='\f' || cc=='\b') len+=2;
 		ei (cc<32) len+=6;
 		else ++len;
		lcc=cc;
 		}
 	return(len);
 	}

char* Json_stringEncode(int bufsize,char *buffer,char *a,Char *extra,uhuge flags) {
	bool noes=hasFlag2(JSON_NoEscapeSlash);
	bool html=hasFlag2(JSON_HTML);
	bool nelf=hasFlag2(JSON5_NoEscLF);
	bufsize-=4;
	if (extra) {
		huge size=json_encodedLength(a,flags)+1;
		if (size>bufsize) {
			if (size>Memory_alocO_max())
				OAbort("%s; text is %lld bytes encoded, the limit is %lld.",
					__func__,(huge)size,(huge)Memory_alocO_max());
			bufsize=(int)size; buffer=alocO(bufsize); *extra=buffer;
			}
		}
	int k=0,lcc=0;
	for(int j=0;a[j];++j) {
		int cc=a[j]&0xFF;
		if (k>=bufsize) OAbort("%s; overflow %d.",__func__,k);
		bool es= ( (!noes && !html) || (html && lcc=='<'));
		if ( (es && cc=='/') || cc=='\\' || cc=='\"') buffer[k++]='\\';
		ei (nelf && cc=='\n') ;
		ei (cc<32) {
			buffer[k++]='\\';
			if (cc=='\t') cc='t';
			ei (cc=='\n') cc='n';
			ei (cc=='\r') cc='r';
			ei (cc=='\f') cc='f';
			ei (cc=='\b') cc='b';
			else {
				char temp[16]; snprintf(temp,sizeof(temp),"u%04X",cc);
				if (k+6>bufsize) OAbort("%s; Overflow %d.",__func__,k);
				cs_copy(buffer+k,temp);
				k+=cs_length(temp);
				lcc=0;
				continue;
				}
			}
		buffer[k++]=cc; lcc=cc;
		}
	buffer[k]=0;
	return(buffer);
	}

	#include <math.h>

	#define BLEN (4096+4096)
	typedef struct PLPTR6_ {
		int  iLevel,indent;
		bool failed;
		huge nodes;
		uhuge flags;
		char b[BLEN+16];
		oPrintf oprintf;
		Obj stream;
		} *PLPTR6;
	#undef  Self
	#define Self PLPTR6

	#define ePrintf(...) ((void)( self->oprintf(self->stream,__VA_ARGS__)<0 && (self->failed=1) ))

	#define isPretty()       (self->flags & JSON_Pretty)

	#define pretty(str) prettySelf(self,str)

	static void prettySelf(Self self,char *str) {
		if (isPretty()) ePrintf("%s",str);
		}

	static pointer jsn_saveItem(Self self,Obj obj,int isArray) ;

Obj Json_toStream(Obj stream,Obj container,uhuge flags) {
	if (!stream)    OAbort("Void stream?");
	if (!container) OAbort("Void container?");

	if (PList_knownFmtBad(flags,PLIST_Json)) OAbort("bad flags 0x%llx for JSON.",flags);

	oPrintf oprintf=(pointer)FILE_printf;
	if (hasFlag2(PLIST_ObjectStream)) {
		oprintf=OResponds(stream,oPrintf);
		if (!oprintf) OAbort("stream does not respond to: %s",sig_oPrintf);
		}
	Self self=alocS(sizeat(Self));
		_ flags=flags;
		_ oprintf=oprintf;
		_ stream=stream;

	if (!jsn_saveItem(self,container,2)) return(0);
	pretty("\n");
	if (_ failed) return FileMem_streamError(_ stream,_ flags);
	return(container);
	}

	static pointer jprints(Self self,char *string) {
		if (uc_faults(string)) OAbort("Non-UTF8 string(%s)",string);
		ePrintf("\"");
		while(1) {
			static char maxutf[]="\xF4\x8F\xBF\xBF";
			int pos=cs_pos(maxutf,string); if (pos==EOF) break;
			if (pos>0) { ePrintf("%.*s",pos,string); string+=pos; }
			ePrintf("\\u0000");
			string+=4;
			}
		ePrintf("%s\"",string);
		return(self);
		}

		enum { json_max_dent=60, };

	static void jsn_indentEqn(Self self) {
		if (!isPretty()) return;
		char a[json_max_dent*2+8]; int nspace= _ indent*2;
		int j; for(j=0;j<nspace && j<json_max_dent;++j) a[j]=32;
		a[j]=0;
		if (j>0) ePrintf("%s",a);
		}

		bool PList_leafClass(Obj obj,bool apple) ;
	static pointer jsn_saveLeaf(Self self,Obj obj,int isArray) { (void)isArray;
		if (!PList_leafClass(obj, 1)) {
			if (isa_JsonNull(obj)) { ePrintf("null"); return(self); }
			if (isa_(obj,HugeUID)) {
				HugeUID hhh=obj;
				if (hasFlag(PLIST_Strict)) OAbort("Strict: <uid> is not supported in JSON.");
				ePrintf("{\"CF$UID\":%lld}",*hhh);
				return(self);
				}
			OAbort("class[%s] is not a supported JSON leaf type.",kindO(obj));
			}

		if (!OResponds(obj,ToString)) OAbort("class[%s] does not support 'ToString'.",kindO(obj));
		cleanO Char aa=obj_(ToString,obj);
		if (!aa) {
			if (isa_(obj,Data)) return(0);
			OAbort("class[%s] did not produce a string with 'ToString'.",kindO(obj));
			}

		if (isa_(obj,Bool)) ePrintf("%s",aa);
		ei (isa_(obj,Real)) {
			double rval=( *(Real)obj );
			if (!isfinite(rval)) OAbort("Non finite Real Value?");
			char buf[64]; coda_snprintf(buf,sizeof(buf),"%.17g",rval);
			ePrintf("%s",buf);
			}
		ei (isa_(obj,Huge)) ePrintf("%s",aa);
		ei (isa_(obj,Data)) {
			if (hasFlag(PLIST_Strict)) OAbort("Strict: <data> is not supported in JSON.");
			ePrintf("{\"CF$Data\":\"");
			if (hasFlag(JSON_Pretty) && hasFlag(JSON5_NoEscLF)) {
				if (!Json_data2os(_ oprintf,_ stream,aa,_ flags)) _ failed=1;
				}
			  else ePrintf("%s",aa);
			ePrintf("\"}");
			}
		ei (isa_(obj,Char)) {
			Char extra=0;
			if (!Json_stringEncode(BLEN,_ b,aa,&extra,_ flags)) return(0);
			cleanO Char temp=extra;
			char *buffer=(temp?temp:_ b);

			if (isa_(obj,DateString)) {
					if (hasFlag(PLIST_Strict)) OAbort("Strict: <date> is not supported in JSON.");
				   if (!DateString_toGmtime(obj)) return(0);
		 		   ePrintf("{\"CF$Date\":\"%s\"}",buffer);
				   }
			  else {
				if (!jprints(self,buffer)) return(0);
				}
			}
		else OAbort("class[%s] is not a supported leaf type?",kindO(obj));
		return(self);
		}

	static pointer json_3Array(Self self,Array container) {
		int j,nel=Array_get_count(container);
		ePrintf("[");
		++ _ indent;
		for(j=0;j<nel;++j) {
			if (j) ePrintf(",");
			Obj obj=Array_subInt(container,j);
			pretty("\n"); jsn_indentEqn(self);
			if (!obj) { ePrintf("null"); continue; }
			if (!jsn_saveItem(self,obj,1)) return(0);
			}
		pretty("\n"); jsn_indentEqn(self);
		ePrintf("]");
		-- _ indent;
		return(self);
		}

	static pointer json_3Dict(Self self,Dictionary container) {
		ePrintf("{"); pretty("\n");
		++_ indent;
		int j,nel=Dictionary_count(container);
		cleanC Pointer vector=Dictionary_AllKeysC(container);
		if (hasFlag(PLIST_SortKeys)) pointer_sort2(vector,nel,strcmp);
		for(j=0;j<nel;++j) {
			if (j) { ePrintf(","); pretty("\n"); }
			char *cp=vector[j];
			Obj obj=Dictionary_keywordFromWord(cp)->item;
			jsn_indentEqn(self);
			{ Char extra=0;
				if (!Json_stringEncode(BLEN,_ b,cp,&extra,_ flags)) return(0);
				cleanO Char temp=extra;
				if (!jprints(self,(temp?temp:_ b))) return(0);
				}
			if (isPretty()) ePrintf(" : "); else ePrintf(":");
			if (!jsn_saveItem(self,obj,0)) return(0);
			}
		if (nel) pretty("\n");
		jsn_indentEqn(self);
		ePrintf("}");
		--_ indent;
		return(self);
		}

	#undef BLEN

	static pointer jsn_saveItem(Self self,Obj obj,int isArray) {
		if (++_ iLevel>MAX_PLEVEL) OAbort("too many levels(%d). Circular?",_ iLevel);
		if (++_ nodes>PLIST_MAX_NODES)
 			OAbort("more than %d nodes; shared containers expanding?",(int)PLIST_MAX_NODES);
		if (_ failed) return FileMem_streamError(_ stream,_ flags);

		if (isa_(obj,Dictionary)) {
			if (!json_3Dict(self,obj)) return(0);
			}
		ei (isa_(obj,Array)) {
			if (Array_isaSet(obj) && hasFlag(PLIST_Strict)) {
				OAbort("Strict: <Set> not allowed in JSON as <array>.");
				}
			if (!json_3Array(self,obj)) return(0);
			}
		else {
			if (!jsn_saveLeaf(self,obj,isArray)) return(0);
			}
		--_ iLevel;
		return(self);
		}

Obj CodaP_saver(char *file,Obj container,uhuge flags, Obj (*toStream)(Obj stream,Obj container,uhuge flags) ) {
	cleanO FileMem fff=FileMem_Open(0); if (!fff) return(0);
	if (!toStream(fff,container,flags|PLIST_ObjectStream)) return(0);
	cleanO Data data=FileMem_ToData(fff); if (!data) return(0);
	FILE *os=fopen(file,"wb"); if (!os) OAbort("can't write file.");
		huge size=sizeO(data);
		huge nout=file_write(os,data,size);
		if (fclose(os)) OAbort("fclose Error?");
		if (nout!=size) OAbort("WRITE error %d vs %d?",(int)nout,(int)size);
	return(container);
	}

Obj ABin_save(char *file, Obj cntr,uhuge flags) { return CodaP_saver(file,cntr,flags,ABin_toStream); }
Obj PList_save(char *file,Obj cntr,uhuge flags) { return CodaP_saver(file,cntr,flags,PList_toStream); }
Obj Json_save(char *file, Obj cntr,uhuge flags) { return CodaP_saver(file,cntr,flags,Json_toStream); }

Obj CodaP_toStream(Obj stream,Obj container,uhuge flags) {
	if (hasFlag2(PLIST_Binary))             return ABin_toStream(stream,container,flags);
	if (hasFlag2(PLIST_Apple|PLIST_Coda_C)) return PList_toStream(stream,container,flags);
	if (hasFlag2(PLIST_Json))               return Json_toStream(stream,container,flags);
	return Json_toStream(stream,container,flags);
	}

Obj CodaP_save(char *file,Obj cntr,uhuge flags) {  return CodaP_saver(file,cntr,flags,CodaP_toStream); }

Obj CodaP_Loader(char *file,uhuge flags,Obj (*FromBlock)(int count,pointer block,uhuge flags) ) {
	cleanO Data data=Data_FromFile(file); if (!data) return(0);
	return FromBlock(sizeO(data),data,flags);
	}

Obj PList_Load(char *file,uhuge flags) { return CodaP_Loader(file,flags,PList_FromBlock); }
Obj Json_Load( char *file,uhuge flags) { return CodaP_Loader(file,flags,Json_FromBlock);  }
Obj ABin_Load( char *file,uhuge flags) { return CodaP_Loader(file,flags,ABin_FromBlock); }

	static bool isbin(int count,pointer block) {
		return (count>8 && 0==cs_blockCmp(block,"bplist0",7));
		}

	static bool istext(int count,pointer block,char *starts) {
		if (count>=3 && 0==cs_blockCmp(block,BOMx3,3)) { block=(char *)block+3; count-=3; }

		int pos=white_comm_skip(0,count,block,1);
		if (pos>=count) return(false);
		int cc= ((uchar*)block) [ pos ];
		return cc_inString(cc,starts);

		}

	static bool isxml(int count,pointer block) { return istext(count,block,"<"); }

	static bool isjson(int count,pointer block) { return istext(count,block,"{["); }

Obj CodaP_FromBlock(int count,pointer block,uhuge flags) {
	if (!block || count<0) OAbort("Null data!");
	huge formats=hasFlag2(PLIST_FORMATS);

	if (isUtf16(count,block)) {
		cleanO Char text=utf16_ToText(count,block); if (!text) return(0);
		if (!isxml(cs_length(text),text)) OAbort("UTF-16 text loads only as Apple XML or a NeXTSTEP plist.");
		if (formats==0 || hasFlag2(PLIST_Apple|PLIST_Coda_C)) return PList_FromBlock(count,block,flags);
		OAbort("XML file, but XML was not allowed.");
		}

	if (isbin(count,block)) {
		if (formats==0 || hasFlag2(PLIST_Binary)) return ABin_FromBlock(count,block,flags);
		OAbort("binary file, but binary was not allowed.");
		}

	if (isxml(count,block)) {
		if (formats==0 || hasFlag2(PLIST_Apple|PLIST_Coda_C)) return PList_FromBlock(count,block,flags);
		OAbort("XML file, but XML was not allowed.");
		}

	if (isjson(count,block)) {
		if (formats==0 || hasFlag2(PLIST_Json)) return Json_FromBlock(count,block,flags);
		OAbort("JSON file maybe, but JSON was not allowed.");
		}

		if (formats==0 || hasFlag2(PLIST_Json)) return Json_FromBlock(count,block,flags);

	OAbort("Unknown file type and JSON was not allowed.");
	}

Obj CodaP_Load(char *file,uhuge flags) { return CodaP_Loader(file,flags,CodaP_FromBlock); }

	static int getCc_fun(int *posptr,int count,pointer block) {
		if ((*posptr) >= count) return(EOF);
		return ((uchar*)block) [ (*posptr)++ ];
		}
	#define getCc() getCc_fun(&pos,count,block)

int white_comm_skip(int pos,int count,pointer block,bool skipcomm) {
	while(1) {
		int cc=getCc(); if (cc==EOF) return(pos);
		if (cc==32 || cc=='\t' || cc=='\r' || cc=='\n') continue;
		if (cc=='/' && skipcomm) {
			int commpos=pos-1;
			cc=getCc(); if (cc==EOF) return(commpos);
			if (cc=='/') {
				while((cc=getCc())!=EOF && cc!='\n' && cc!='\r') ;
				if (cc==EOF) return(pos);
				continue;
				}
			if (cc=='*') {
				for(int star=0;(cc=getCc())!=EOF;) {
					if (star && cc=='/') break;
					star=(cc=='*');
					}
				if (cc==EOF) return(commpos);
				continue;
				}
			return(commpos);
			}
		return(pos-1);
		}
	}

void Array_sort(Array array,void *IcmpfunVVC,void *context) {
	int nel=Array_count(array);
	if (nel>1) pointer_sort(Array_rawAddress(array),nel,IcmpfunVVC,context);
	}

void Array_sort2(Array array,void *IcmpfunVV) {
	int nel=Array_count(array);
	if (nel>1) pointer_sort2(Array_rawAddress(array),nel,IcmpfunVV);
	}

Array Char_Split(char* string,char* delimiter) {
	Array array=newO(Array);
	while(1) {
		int p=cs_pos(delimiter,string); if (p==EOF) break;
		Char hunk=Char_Fmax("%.*s",p,string);
		Array_takeObject(array,hunk);
		string+=(p+cs_length(delimiter));
		}
	Array_takeObject(array,Char_Value(string));
	return(array);
	}

	#define pathError(...) pathFail(path,Char_F(__VA_ARGS__))

	static Obj pathFail(const char *path,Char $CONSUMED text) {
		cleanO Char msg=text;
		OAbort("path(%.80s): %s",path,msg);
		}

	static bool pathCheck(Obj root,const char *path) {
		if (!root) OAbort("path: no plist");
		if (!path) OAbort("path: no path");
		if (*path!='/') return pathError("must start with a slash");
		for(const char *cp=path;*cp;++cp) {
			if (*cp!='\\') continue;
			++cp;
			if (*cp!='/' && *cp!='\\') return pathError("a \\ must be followed by / or \\");
			}
		return(1);
		}

	static char *pathName(char **rest) {
		char *name=*rest,*to=name,*cp=name;
		for(;*cp && *cp!='/';++cp) {
			if (*cp=='\\') ++cp;
			*to++=*cp;
			}
		*rest=(*cp ? cp+1 : 0);
		*to=0;
		return(name);
		}

	static int pathIndex(const char *name,int count) {
		huge index=0;
		if (!*name) return(EOF);
		for(;*name;++name) {
			if (!cc_is09(*name)) return(EOF);
			if (index<count) index=index*10+(*name-'0');
			}
		return( index<count ? (int)index : EOF );
		}

	static bool pathStep(Obj where,char *name,Obj *item,const char *path) {
		if (isa_(where,Dictionary)) {
			*item=Dict_sub(where,name);
			if (!*item) return pathError("no key '%.40s'",name);
			}
		ei (isa_(where,Array)) {
			int count=Array_count(where),index=pathIndex(name,count);
			if (index<0) return pathError("bad index '%.40s' for an array of %d",name,count);
			*item=Array_sub(where,index);
			}
		ei (isa_(where,Keyword)) {
			if (!cs_exact("0",name)) return pathError("bad index '%.40s' for a Keyword, use 0",name);
			*item=Keyword_item(where);
			}
		else return pathError("no container to look up '%.40s' in",name);
		return(1);
		}

	static Obj pathHolder(Obj root,char *copy,char **last,const char *path) {
		char *rest=copy+1;
		while(1) {
			*last=pathName(&rest);
			if (!rest) return(root);
			if (!pathStep(root,*last,&root,path)) return(0);
			if (!root) return pathError("'%.40s' is null, not a container",*last);
			}
		}

	static char *pathCopy(const char *path) {
		size_t size=strlen(path)+1;
		return memcpy(allocC(size),path,size);
		}

Obj PList_getPath(Obj root,const char *path) {
	if (!pathCheck(root,path)) return(0);
	if (cs_exact("/",path)) return(root);
	cleanC Char copy=pathCopy(path); char *last;
	Obj item=0,where=pathHolder(root,copy,&last,path);
	if (!where || !pathStep(where,last,&item,path)) return(0);
	if (!item) OErrorSet(0);
	return(item);
	}

	static bool pathTake(Obj root,const char *path,Obj obj) {
		if (!pathCheck(root,path)) return(0);
		if (cs_exact("/",path)) return pathError("the top can't be replaced");
		cleanC Char copy=pathCopy(path); char *last;
		Obj where=pathHolder(root,copy,&last,path);
		if (!where) return(0);
		if (isa_(where,Dictionary)) Dict_set(where,last,obj);
		ei (isa_(where,Array)) {
			int count=Array_count(where);
			int index=(cs_exact("+",last) ? count : pathIndex(last,count+1));
			if (index<0) return pathError("bad index '%.40s' for an array of %d",last,count);
			if (index==count) Array_add(where,obj);
			else Array_replaceAt(where,index,obj);
			}
		ei (isa_(where,Keyword)) {
			if (!cs_exact("0",last)) return pathError("bad index '%.40s' for a Keyword, use 0",last);
			Keyword_set_item(where,obj);
			}
		else return pathError("no container to put '%.40s' in",last);
		return(1);
		}

bool PList_takePath(Obj root,const char *path,Obj $CONSUMED obj) {
	bool ok=pathTake(root,path,obj);
	freeO(obj);
	return(ok);
	}

bool PList_removePath(Obj root,const char *path) {
	if (!pathCheck(root,path)) return(0);
	if (cs_exact("/",path)) return pathError("the top can't be removed");
	cleanC Char copy=pathCopy(path); char *last;
	Obj where=pathHolder(root,copy,&last,path);
	if (!where) return(0);
	if (isa_(where,Dictionary)) {
		if (Dictionary_removeKey(where,last)) return(1);
		OErrorSet(0);
		return(0);
		}
	if (isa_(where,Array)) {
		int count=Array_count(where),index=pathIndex(last,count);
		if (index<0) return pathError("bad index '%.40s' for an array of %d",last,count);
		return Array_removeAt(where,index);
		}
	if (isa_(where,Keyword)) return pathError("a Keyword's item can't be removed, remove the Keyword");
	return pathError("no container to remove '%.40s' from",last);
	}

void defer_call_cleanup(void *vp) {
	if (vp) {
		Pointer self=(Pointer)vp;
		void (*fun)(pointer)=self[0];
		if (fun) fun(self[1]);
		}
	}

void defer_NOP(void *vp) { (void)vp; }

	#include <dirent.h>

Array file_Folder(char *path) {
	DIR *dir1=opendir(path); if (!dir1) return(0);
	Array array=newO(Array);
	if (*path!='!') Array_set_name(array,path);
	  else {
		cleanO Char path2=Char_Fmax("\\%s",path);
		Array_set_name(array,path2);
		}
	struct dirent *dirfile;
	while(0!=(dirfile=readdir(dir1))) {
		char *file=dirfile->d_name;
		if (file[0]=='.' && (!file[1] || (file[1]=='.' && !file[2]))) continue;
		Array_takeObject(array,Char_Value(file));
		}
	closedir(dir1);
	return array;
	}

char *file_folder_name(Array array) {
	Char name=Array_get_name(array);
	if (!name) return(0);
	if (cs_prefix("\\!",name)) return(name+1);
	return(name);
	}

int file_getCs(FILE *f,char *s,int mx) {
	if (mx<1) return(0);
	int c=0,i;
	for(i=0;--mx>0 && (c=fgetc(f))!=EOF && c!='\n';++i) s[i]=c;
	s[i]=0;
	return( (c==EOF && i==0) ? EOF : i );
	}

Char ToInfo(Obj obj) {
	return obj_(Info,obj);
	}

void CodaInfoValue(char *var,Char $CONSUMED value) {
	Msg_("%s => %s",var,value);
	freeO(value);
	}

void CodaEqualsValue(char *var,Char $CONSUMED value) {
	Msg_("%s = %s",var,value);
	freeO(value);
	}

bool cc_isCap(int c)   { return( c>='A' && c<= 'Z' ); }
bool cc_isLow(int c)   { return( c>='a' && c<= 'z' ); }
bool cc_isAlpha(int c) { return( cc_isLow(c) || cc_isCap(c) ); }
bool cc_is09(int c)    { return( c>='0' && c<= '9' ); }
bool cc_isWhite(int c) { return cc_inString(c," \t\n\r\f"); }

int cc_toCap(int c)   { return( c>='a' && c<='z' ? c-32 : c); }
int cc_toLow(int c)   { return( c>='A' && c<='Z' ? c+32 : c); }

int cc_pos(char c,const char *str) {
	for(const char *cp=str;*cp;++cp) if (*cp==c) return(cp-str);
	return(EOF);
	}

int cc_posCap(char c,const char *str)  {
	c=cc_toCap(c);
	for(const char *cp=str;*cp;++cp) if (cc_toCap(*cp)==c) return(cp-str);
	return(EOF);
	}

int cc_revPos(char c,const char *str) {
	const char *cp=str+cs_length(str);
	while(--cp>=str) if (*cp==c) break;
	return(cp-str);
	}

int cc_count(char c,char *str) {
	int j=0; for(;*str;++str) if (*str==c) ++j;
	return(j);
	}

bool cs_prefix(const char *key,const char *str) {
	while(*key) if (*key++ != *str++)	return(0);
	return(1);
	}

bool cs_prefixCap(const char *key,const char *str) {
	while(*key) if (cc_toCap(*key++)!=cc_toCap(*str++))	return(0);
	return(1);
	}

void cs_copy(char *dest,const char *sour) {
	int cc; while(1) { cc=(*sour++); if (!cc) break; (*dest++)=cc; }
	*dest=0;
	}

bool cs_exactCap(const char *str1,const char *str2) {
	while(*str1) if (cc_toCap(*str1++)!=cc_toCap(*str2++))	return(0);
	return(*str2==0);
	}

int cs_pos(const char *key,const char *str) {
	int pos=0,j,c; if (!*key) return(EOF);
	c= *key++; if (!*key) return cc_pos(c,str);
	while(1) {
		if (!(j=cc_pos(c,str)+1)) return(EOF);
		str+=j; pos+=j;
		if (cs_prefix(key,str)) return(--pos);
		}
	}

int cs_posCap(const char *key,const char *str) {
	int pos=0,j,cc; if (!*key) return(EOF);
	cc= *key++; if (!*key) return cc_posCap(cc,str);
	while(1) {
		if (!(j=cc_posCap(cc,str)+1)) return(EOF);
		str+=j; pos+=j;
		if (cs_prefixCap(key,str)) return(--pos);
		}
	}

int4 cs_toInt4(const char *string) {
	return strtol(string,0,10);
	}

double cs_toReal(const char *string) {
	return coda_strtod(string,0);
	}

char* cs_cap(char *str) { char* org=str;
	while(*str) { *str =cc_toCap(*str); ++str; }
	return(org);
	}

char* cs_low(char *str) { char* org=str;
	while(*str) { *str =cc_toLow(*str); ++str; }
	return(org);
	}

void cs_ccChange(char *str,char f,char t) {
	for(;*str;++str) if (*str==f) *str=t;
	}

void cs_reverse(char *a) {
	int j=cs_length(a)-1;
	for(int i=0;i<j;++i,--j) {
		int c=a[i]; a[i]=a[j]; a[j]=c;
		}
	}

int cs_rmc(char *a,char c) {
	char *d; int count=0;
	for(d=a;*a;++a) if (*a!=c) *d++ = *a; else ++count;
	*d=0;
	return(count);
	}

int cs_sortCap(const char *s1,const char *s2) {
	for(const unsigned char *a=(const unsigned char*)s1,*b=(const unsigned char*)s2;1;++a,++b) {
		int ca=cc_toCap(*a);
		int cb=cc_toCap(*b);
		if (ca != cb) return(ca - cb);
		if (!ca) break;
		}
	return(0);
	}

bool cs_suffix(const char *key,const char *str) {
	int klen=cs_length(key);
	int slen=cs_length(str);
	if (slen<klen || klen<1) return(0);
	return cs_exact(key,str+slen-klen);
	}

bool cs_suffixCap(const char *key,const char *str) {
	int klen=cs_length(key);
	int slen=cs_length(str);
	if (slen<klen || klen<1) return(0);
	return cs_exactCap(key,str+slen-klen);
	}

void cs_rightTrim(char *str) {
	for(int i=cs_length(str)-1; i>=0 && cc_isWhite(str[i]); --i) str[i]=0;
	}

void cs_leftTrim(char *str) {
	int i; for(i=0;cc_isWhite(str[i]);++i) ;
	if (i) cs_copy(str,str+i);
	}

void cs_trim(char *str) {
	cs_leftTrim(str);
	cs_rightTrim(str);
	}

	#include <sys/stat.h>

huge file_size(char *path) {
	struct stat a; if (stat(path,&a)) return(EOF);
	return(a.st_size);
	}

huge file_time(char *path) {
	struct stat a; if (stat(path,&a)) return(EOF);
	return(a.st_mtime);
	}

	#if _WIN32
		#define lstat stat
		#define S_IFLNK  0xC300
		#define S_IFSOCK 0xC400
	#endif

int file_typeCode(char *path,bool reportlinks) {
	struct stat a;
	if (reportlinks) { if (lstat(path,&a)) return('?'); }
	  else           { if (stat(path,&a))  return('?'); }
	switch(a.st_mode & S_IFMT)	{
		case S_IFREG:	return('-');
		case S_IFDIR:	return('d');
		case S_IFCHR:	return('c');
		case S_IFBLK:	return('b');
		case S_IFIFO:	return('p');
		case S_IFLNK:	return('l');
		case S_IFSOCK:	return('s');
		default: 		return('u');
		}
	}

	#include <locale.h>
	#include <stdatomic.h>

	#if defined(_WIN32)
		#ifndef _UCRT
			#error "Coda-P needs the Windows UCRT runtime. The older msvcrt.dll is not supported."
		#endif
		#define locale_t            _locale_t
		#define newC_locale()       _create_locale(LC_ALL,"C")
		#define freelocale          _free_locale
		#define strtod_l            _strtod_l
		#define strtof_l            _strtof_l
		#define strtoull_l          _strtoui64_l
	#else
		#define newC_locale()       newlocale(LC_ALL_MASK,"C",(locale_t)0)
	#endif
	#ifdef __APPLE__
		#include <xlocale.h>
	#endif
	#if defined(__linux__) && !defined(__GLIBC__)
		#define strtoull_l(str,end,base,loc) strtoull(str,end,base)
	#endif

	static locale_t coda_Clocale(void) {
		static _Atomic(locale_t) made;
		locale_t loc=atomic_load(&made); if (loc) return(loc);
		locale_t first=0; loc=newC_locale();
		if (!loc) Die_("cannot make a C locale");
		if (atomic_compare_exchange_strong(&made,&first,loc)) return(loc);
		freelocale(loc);
		return(first);
		}

double coda_strtod(const char *str,char **end) { return strtod_l(str,end,coda_Clocale()); }

float coda_strtof(const char *str,char **end) { return strtof_l(str,end,coda_Clocale()); }

uhuge coda_strtoull(const char *str,char **end,int base) { return strtoull_l(str,end,base,coda_Clocale()); }

int $FORMAT34 coda_snprintf(char *buf,size_t size,const char *format,...) {
	locale_t loc=coda_Clocale();
	va_list ap; va_start(ap,format);
	#if defined(_WIN32)
		int len=_vsnprintf_l(buf,size,format,loc,ap); if (size) buf[size-1]=0;
		char *text=buf+(size && *buf=='-');
		if (size && (cs_exactCap("nan(ind)",text) || cs_exactCap("nan(snan)",text))) {
			text[3]=0; len=(int)(text+3-buf); }
	#elif defined(__APPLE__)
		int len=vsnprintf_l(buf,size,loc,format,ap);
	#else
		locale_t was=uselocale(loc);
		int len=vsnprintf(buf,size,format,ap);
		uselocale(was);
	#endif
	va_end(ap);
	return(len);
	}

	#include <math.h>

	#define CSRC_MAX_NODES (1<<20)
	#define CSRC_MAX_LEVEL 100
	#define CSRC_MAX_FUN   250
	#define CSRC_MAX_LINE  100

	#define BLEN 4096
	typedef struct CSRC_ {
		int  iLevel,used,vars,funs;
		bool failed;
		int  nodes,room;
		int  *sizes;
		uhuge flags;
		char *name;
		oPrintf oprintf;
		Obj stream;
		char b[BLEN+16];
		} *CSRC;
	#undef  Self
	#define Self CSRC

	static void cFlush(Self self) {
		_ b[_ used]=0;
		if (_ used && _ oprintf(_ stream,"%s",_ b)<0) _ failed=1;
		_ used=0;
		}

	static void cPutc(Self self,int cc) {
		if (_ used>=BLEN) cFlush(self);
		_ b[_ used++]=cc;
		}

	static void cPuts(Self self,const char *str) { while(*str) cPutc(self,*str++); }

	#define cPrintf(...) ({ char _buf[400]; snprintf(_buf,sizeof(_buf),__VA_ARGS__); cPuts(self,_buf); })

	static int cPlain(const uchar *str,bool utf8) {
		int cc=(*str);
		if (cc<0x20 || cc==0x7F) return(0);
		if (cc<0x80) return(1);
		if (!utf8 || cc<0xC2 || (cc==0xC2 && str[1]<0xA0)) return(0);
		if (cc<0xE0) return(2);
		if (cc<0xF0) {
			int code=(cc&15)<<12 | (str[1]&63)<<6 | (str[2]&63);
			if ((code>=0x200B && code<=0x200F) || (code>=0x2028 && code<=0x202E) ||
				(code>=0x2060 && code<=0x206F)) return(0);
			if (code==0x061C || code==0xFEFF || code>=0xFFFE) return(0);
			return(3);
			}
		return(0==memcmp(str,"\xF4\x8F\xBF\xBF",4) ? 0 : 4);
		}

	static void cString(Self self,const uchar *str,int len,bool utf8) {
		int col=0,last=0;
		cPutc(self,'\"');
		for(int j=0;j<len;) {
			int cc=str[j],size=cPlain(str+j,utf8); bool newline=0;
			if (col>=CSRC_MAX_LINE) { cPuts(self,"\"\n\t\t\""); col=0; last=0; }
			if (size) {
				if (cc=='\\' || cc=='\"' || (cc=='?' && last=='?')) { cPutc(self,'\\'); ++col; }
				for(int k=0;k<size;++k) cPutc(self,str[j+k]);
				col+=size; j+=size; last=cc;
				continue;
				}
			if (cc=='\n')  { cPuts(self,"\\n"); col+=2; newline=utf8; }
			ei (cc=='\t')  { cPuts(self,"\\t"); col+=2; }
			else           { cPrintf("\\%03o",cc); col+=4; }
			++j; last=0;
			if (newline && j<len && col>20) col=CSRC_MAX_LINE;
			}
		cPutc(self,'\"');
		}
	static void cText(Self self,char *str) { cString(self,(uchar *)str,cs_length(str),!uc_faults(str)); }

	static void cHuge(Self self,huge value) {
		if (value==INT64_MIN) cPuts(self,"-9223372036854775807LL-1");
		  else cPrintf("%lldLL",value);
		}

	static void cReal(Self self,double value,bool single) {
		if (isnan(value)) { cPuts(self,"NAN"); return; }
		if (isinf(value)) { cPuts(self,(value<0 ? "-INFINITY" : "INFINITY")); return; }
		char buf[64];
		for(int j=(single ? 6 : 15);j<=(single ? 9 : 17);++j) {
			coda_snprintf(buf,sizeof(buf),"%.*g",j,value);
			if (single ? coda_strtof(buf,0)==(float)value : coda_strtod(buf,0)==value) break;
			}
		cPuts(self,buf);
		if (!cc_inString('.',buf) && !cc_inString('e',buf)) cPuts(self,".0");
		if (single) cPutc(self,'f');
		}

	enum { Num_None=0, Num_Huge, Num_Real, Num_Float, Num_Int4, Num_Short };
	static int cNumKind(Obj obj) {
		if (isa_(obj,Huge))  return(Num_Huge);
		if (isa_(obj,Real))  return(Num_Real);
		if (isa_(obj,Float)) return(Num_Float);
		if (isa_(obj,Int4))  return(Num_Int4);
		if (isa_(obj,Short)) return(Num_Short);
		return(Num_None);
		}

	static void cNumber(Self self,Obj obj,int kind,int j) {
		if (kind==Num_Huge)  cHuge(self,((Huge)obj)[j]);
		if (kind==Num_Real)  cReal(self,((Real)obj)[j],0);
		if (kind==Num_Float) cReal(self,((Float)obj)[j],1);
		if (kind==Num_Short) cPrintf("%d",((Short)obj)[j]);
		if (kind==Num_Int4) {
			int4 value=((Int4)obj)[j];
			if (value==INT32_MIN) cPuts(self,"-2147483647-1"); else cPrintf("%d",value);
			}
		}

	static bool cIsOs(Obj obj) { return(isa_(obj,Char) && !isa_(obj,DateString)); }

	static pointer cLeaf(Self self,Obj obj) {
		static char *clas[]={"","Huge","Real","Float","Int4","Short"};
		static char *type[]={"","huge","double","float","int4","short"};
		if (isa_JsonNull(obj)) { cPuts(self,"JsonNull_Value()"); return(self); }
		if (isa_(obj,HugeUID)) {
			cPuts(self,"HugeUID_Value("); cHuge(self,*(HugeUID)obj); cPutc(self,')');
			return(self);
			}
		if (isa_(obj,DateString)) {
			if (!DateString_toGmtime(obj)) return(0);
			cPuts(self,"DateString_Value("); cText(self,obj); cPutc(self,')');
			return(self);
			}
		if (cIsOs(obj))     { cPuts(self,"Os("); cText(self,obj); cPutc(self,')'); return(self); }
		if (isa_(obj,Bool)) { cPrintf("Bool_Value(%d)",*(Bool)obj); return(self); }
		if (isa_(obj,Data)) {
			int count=Data_count((Data)obj);
			cPrintf("Data_NewBlock(0,%d,",count); cString(self,obj,count,0); cPutc(self,')');
			return(self);
			}
		int kind=cNumKind(obj); if (!kind) OAbort("class[%s] is not supported in C source.",kindO(obj));
		int count=Root_count(obj);
		if (count==1) {
			cPrintf("%s_Value(",clas[kind]); cNumber(self,obj,kind,0); cPutc(self,')');
			return(self);
			}
		cPrintf("%s_NewBlock(0,%d,(%s[]){",clas[kind],count,type[kind]);
		for(int j=0;j<count;++j) {
			if (j) cPutc(self,',');
			if (j%10==0 && count>10) cPuts(self,"\n\t\t");
			cNumber(self,obj,kind,j);
			}
		cPuts(self,"})");
		return(self);
		}

	typedef struct CSRCKIDS_ { Obj obj; Pointer keys; int nel; } Kids;

	static void cKidsClean(const Kids *kids) { free(kids->keys); }
	#define cleanKids const $CLEANUP(cKidsClean) Kids

	static Kids cKids(Self self,Obj obj) {
		Kids kids={obj,0,0};
		if (isa_(obj,Array)) kids.nel=Array_get_count(obj);
		ei (isa_(obj,Dictionary)) {
			kids.nel=Dictionary_count((Dictionary)obj);
			kids.keys=Dictionary_AllKeysC(obj);
			if (hasFlag(PLIST_SortKeys)) pointer_sort2(kids.keys,kids.nel,strcmp);
			}
		return(kids);
		}
	static Obj cKid(const Kids *kids,int j) {
		if (!kids->keys) return Array_subInt(kids->obj,j);
		return Dictionary_keywordFromWord((char *)kids->keys[j])->item;
		}

	static bool isBox(Obj obj) { return(isa_(obj,Array) || isa_(obj,Dictionary)); }

	static pointer cMeasure(Self self,Obj obj) {
		if (++_ iLevel>CSRC_MAX_LEVEL) OAbort("too many levels(%d). Circular?",_ iLevel);
		if (_ nodes>=CSRC_MAX_NODES)
			OAbort("more than %d nodes; shared containers expanding?",(int)CSRC_MAX_NODES);
		if (_ nodes>=_ room) {
			int room=(_ room ? _ room*2 : 1024);
			int *more=realloc(_ sizes,room*sizeof(int)); if (!more) OAbort("out of memory");
			_ sizes=more; _ room=room;
			}
		int index=_ nodes++;
		if (isBox(obj)) {
			cleanKids kids=cKids(self,obj);
			for(int j=0;j<kids.nel;++j) if (!cMeasure(self,cKid(&kids,j))) return(0);
			}
		_ sizes[index]=_ nodes-index;
		--_ iLevel;
		return(self);
		}

	static void cVar(Self self,Obj box,int var) { cPrintf("%c%d",(isa_(box,Array) ? 'a' : 'd'),var); }

	static void cOpen(Self self,Obj box,int var) {
		char *clas=(isa_(box,Array) ? "Array" : "Dictionary");
		cPrintf("\t%s ",clas); cVar(self,box,var); cPrintf("=newO(%s);\n",clas);
		Char name=(isa_(box,Array) ? Array_name((Array)box) : Dictionary_name((Dictionary)box));
		if (isa_(box,Array) && Array_isaSet(box)) {
			cPuts(self,"\tArray_toaSet("); cVar(self,box,var); cPuts(self,");\n"); }
		ei (name && *name) {
			cPrintf("\t%s_set_name(",clas); cVar(self,box,var); cPutc(self,',');
				cText(self,name); cPuts(self,");\n");
			}
		}

	static pointer cAdd(Self self,const Kids *kids,int j,int var,int index,int fun) {
		Obj obj=cKid(kids,j); int inside=0; bool box=isBox(obj);
		if (_ failed) return FileMem_streamError(_ stream,_ flags);
		if (box && !fun) {
			inside=++_ vars;
			cOpen(self,obj,inside);
			cleanKids more=cKids(self,obj);
			++index;
			for(int k=0;k<more.nel;++k) {
				if (!cAdd(self,&more,k,inside,index,0)) return(0);
				index+=_ sizes[index];
				}
			}
		bool null=(!kids->keys && !obj);
		bool take=!(null || cIsOs(obj));
		if (kids->keys) cPuts(self,(take ? "\tDictionary_takeKey(" : "\tDictionary_setKey("));
		  else          cPuts(self,(take ? "\tArray_takeObject("    : "\tArray_addObject("));
		cVar(self,kids->obj,var); cPutc(self,',');
		if (kids->keys) { cText(self,(char *)kids->keys[j]); cPutc(self,','); }
		if (fun)   cPrintf("%s_%d()",_ name,fun);
		ei (box)   cVar(self,obj,inside);
		ei (null)  cPutc(self,'0');
		else       { if (!cLeaf(self,obj)) return(0); }
		cPuts(self,");\n");
		return(self);
		}

	static int cFunction(Self self,Obj box,int index,bool top) {
		cleanKids kids=cKids(self,box);
		cleanC Int4 funs=allocC(((size_t)kids.nel+1)*sizeof(int4));
		int j,at=index+1,cost=0;
		for(j=0;j<kids.nel;++j) {
			int size=_ sizes[at];
			if (size>CSRC_MAX_FUN) { funs[j]=cFunction(self,cKid(&kids,j),at,0); if (!funs[j]) return(0); }
			cost+=(funs[j] ? 1 : size); at+=size;
			}

		int first=0,last=0;
		if (cost>CSRC_MAX_FUN) {
			at=index+1; cost=0;
			for(j=0;j<kids.nel;++j) {
				int size=(funs[j] ? 1 : _ sizes[at]);
				if (!last || cost+size>CSRC_MAX_FUN) {
					if (last) cPuts(self,"\t}\n\n");
					last=++_ funs; if (!first) first=last;
					cPrintf("static void %s_%d(%s ",_ name,last,(kids.keys ? "Dictionary" : "Array"));
					cVar(self,box,0); cPuts(self,") {\n");
					_ vars=0; cost=0;
					}
				if (!cAdd(self,&kids,j,0,at,funs[j])) return(0);
				cost+=size; at+=_ sizes[at];
				}
			cPuts(self,"\t}\n\n");
			}

		int fun=++_ funs;
		if (top) cPrintf("Obj %s(void) {\n",_ name);
		  else   cPrintf("static Obj %s_%d(void) {\n",_ name,fun);
		_ vars=0; cOpen(self,box,0);
		if (first) {
			for(j=first;j<=last;++j) { cPrintf("\t%s_%d(",_ name,j); cVar(self,box,0); cPuts(self,");\n"); }
			}
		else {
			at=index+1;
			for(j=0;j<kids.nel;++j) {
				if (!cAdd(self,&kids,j,0,at,funs[j])) return(0);
				at+=_ sizes[at];
				}
			}
		cPuts(self,"\treturn("); cVar(self,box,0); cPuts(self,");\n\t}\n");
		if (!top) cPutc(self,'\n');
		return(fun);
		}

static bool cNameOk(char *name) {
	static char *words[]={"auto","break","case","char","const","continue","default","do","double",
		"else","enum","extern",
		"float","for","goto","if","inline","int","long","main","register","restrict","return","short",
		"signed","sizeof","static",
		"struct","switch","typedef","union","unsigned","void","volatile","while",0};
	if (!name || !*name || cc_is09(*name) || strnlen(name,201)>200) return(0);
	for(int j=0;name[j];++j) if (!(cc_isAlpha(name[j]) || cc_is09(name[j]) || name[j]=='_')) return(0);
	for(int j=0;words[j];++j) if (cs_exact(words[j],name)) return(0);
	return(1);
	}

	static void cSizesClean(const void *vp) { free((*(Self *)vp)->sizes); }

Obj CSource_toStream(Obj stream,Obj container,char *name,uhuge flags) {
	if (!stream)    OAbort("Void stream?");
	if (!container) OAbort("Void container?");

	if (PList_knownFmtBad(flags,PLIST_CSource)) OAbort("bad flags 0x%llx for C source.",flags);
	if (!cNameOk(name)) OAbort("'%.200s' cannot be the name of a C function.",(name ? name : ""));

	oPrintf oprintf=(pointer)FILE_printf;
	if (hasFlag2(PLIST_ObjectStream)) {
		oprintf=OResponds(stream,oPrintf);
		if (!oprintf) OAbort("stream does not respond to: %s",sig_oPrintf);
		}
	Self self=alocS(sizeat(Self));
		_ flags=flags;
		_ name=name;
		_ oprintf=oprintf;
		_ stream=stream;
	const $CLEANUP(cSizesClean) Self selfcopy=self; (void)selfcopy;

	if (!cMeasure(self,container)) return(0);

	cPuts(self,"/* Generated by Coda-P.  Each call of "); cPuts(self,name);
cPuts(self,"() makes a new copy: free it with freeO(). */\n\n#include <coda-p.h>\n#include <math.h>\n\nObj ");
	cPuts(self,name); cPuts(self,"(void);\n\n");

	if (isBox(container)) { if (!cFunction(self,container,0,1)) return(0); }
	  else {
		cPuts(self,"Obj "); cPuts(self,name); cPuts(self,"(void) {\n\treturn(");
		if (!cLeaf(self,container)) return(0);
		cPuts(self,");\n\t}\n");
		}
	cFlush(self);
	if (_ failed) return FileMem_streamError(_ stream,_ flags);
	return(container);
	}

#if _WIN32
	#define isPathEnd(cc) ((cc)=='/' || (cc)=='\\' || (cc)==':')
#else
	#define isPathEnd(cc) ((cc)=='/')
#endif

Char CSource_funName(char *file) {
	char *str=(file ? file : "new");
	for(char *cp=str;*cp;++cp) if (isPathEnd(*cp) && cp[1]) str=cp+1;
	int len=0; while(str[len] && str[len]!='.' && len<100) ++len;
	Char name=Char_F("%s%.*s_plist",(cc_is09(*str) ? "_" : ""),len,str);
	for(char *cp=name;*cp;++cp) if (!cc_isAlpha(*cp) && !cc_is09(*cp)) *cp='_';
	return(name);
	}

Obj CSource_save(char *file,Obj cntr,char *name,uhuge flags) {
	cleanO FileMem fff=FileMem_Open(0); if (!fff) return(0);
	if (!CSource_toStream(fff,cntr,name,flags|PLIST_ObjectStream)) return(0);
	cleanO Data data=FileMem_ToData(fff); if (!data) return(0);
	FILE *os=fopen(file,"wb"); if (!os) OAbort("can't write file.");
		huge size=sizeO(data);
		huge nout=file_write(os,data,size);
		if (fclose(os)) OAbort("fclose Error?");
		if (nout!=size) OAbort("WRITE error %d vs %d?",(int)nout,(int)size);
	return(cntr);
	}

	#define PLIST_NEWFMTS ( PLIST_Yaml | PLIST_Toml | PLIST_NextStep | PLIST_CSource | PLIST_INI )

	typedef struct TEXT_ {
		char *a,*end;
		bool hash;
		bool slash;
		} *TEXT;
	#undef  Self
	#define Self TEXT

	static inline int peek(Self self,int j) { return(_ end-_ a>j ? (_ a[j]&0xFF) : EOF); }

	static inline bool isBlank3(int cc) { return(cc==32 || cc=='\t' || cc=='\r'); }
	static inline bool isSpace(int cc) { return(isBlank3(cc) || cc=='\n' || cc==EOF); }

	static bool starts(Self self,char *str) {
		int len=cs_length(str);
		return(_ end-_ a>=len && 0==cs_blockCmp(_ a,str,len));
		}

	static void skipBlanks(Self self) { while(isBlank3(peek(self,0))) ++_ a; }
	static void skipLine(Self self)   { while(_ a<_ end && *_ a!='\n') ++_ a; }

	static void skipAll(Self self) {
		while(_ a<_ end) {
			int cc=peek(self,0);
			if (isSpace(cc)) { ++_ a; continue; }
			if (cc=='#') { _ hash=1; skipLine(self); continue; }
			if (starts(self,"//")) { _ slash=1; skipLine(self); continue; }
			if (!starts(self,"/*")) return;
			_ slash=1;
			for(_ a+=2;_ a<_ end && !starts(self,"*/");) ++_ a;
			_ a=(_ end-_ a>2 ? _ a+2 : _ end);
			}
		}

	static void skipQuoted(Self self) {
		int quote=(*_ a++);
		while(_ a<_ end) {
			int cc=(*_ a++);
			if (cc==quote) return;
			if (cc=='\\' && quote=='\"' && _ a<_ end) ++_ a;
			}
		}

	static void skipWord(Self self) {
		int cc=peek(self,0);
		if (cc=='\"' || cc=='\'') { skipQuoted(self); return; }
		while(!isSpace(cc=peek(self,0)) && !cc_inString(cc,"=:;,{}[]()\"\'")) ++_ a;
		}

	static bool isNextData(struct TEXT_ text) {
		Self self=&text; ++_ a;
		int cc=peek(self,0); if (cc=='*' || cc=='[') return(1);
		while(_ a<_ end) {
			cc=cc_toLow(peek(self,0));
			if (!(isSpace(cc) || cc_is09(cc) || (cc>='a' && cc<='f'))) break;
			++_ a;
			}
		return(peek(self,0)=='>');
		}

	static bool isNextDict(struct TEXT_ text) {
		Self self=&text; ++_ a;
		skipAll(self); skipWord(self); skipAll(self);
		return(peek(self,0)=='=' || peek(self,0)==';');
		}

	static int divider(Self self) {
		bool inWord=0;
		while(_ a<_ end && *_ a!='\n') {
			int cc=peek(self,0);
			if ((cc=='\"' || cc=='\'') && !inWord) { skipQuoted(self); continue; }
			inWord=(cc_isAlpha(cc) || cc_is09(cc) || cc=='_' || cc>127);
			if (cc=='=') return(cc);
			if (cc==':' && isSpace(peek(self,1))) return(cc);
			if (isBlank3(cc) && (peek(self,1)=='#' || (peek(self,1)=='/' && (peek(self,2)=='/' ||
				peek(self,2)=='*')))) return(0);
			++_ a;
			}
		return(0);
		}

	static bool isJsonWord(char *str,int len) {
		return((len==4 && (0==cs_blockCmp(str,"true",4) || 0==cs_blockCmp(str,"null",4))) ||
			(len==5 && 0==cs_blockCmp(str,"false",5)));
		}

	static int skipTable(Self self) {
		int deep=1,kind=1;
		++_ a; if (peek(self,0)=='[') { ++deep; ++_ a; }
		while(1) {
			skipBlanks(self);
			char *str=_ a; skipWord(self); int len=_ a-str; if (!len) return(0);
			if (*str!='\"' && *str!='\'') {
				for(int j=0;j<len;++j) if (!(cc_isAlpha(str[j]) || cc_is09(str[j]) ||
					cc_inString(str[j],"_-."))) return(0);
				if (cc_isAlpha(*str) && !isJsonWord(str,len)) kind=2;
				}
			skipBlanks(self);
			if (peek(self,0)==']') break;
			if (peek(self,0)=='.') { ++_ a; kind=2; }
			ei (str[len-1]!='.') return(0);
			}
		while(deep--) { if (peek(self,0)!=']') return(0); ++_ a; }
		skipBlanks(self);
		int cc=peek(self,0);
		return(cc==EOF || cc=='\n' || cc=='#' ? kind : 0);
		}

	static bool isTomlTable(struct TEXT_ text) {
		Self self=&text; int kind=skipTable(self); if (!kind) return(0);
		skipAll(self);
		if (_ hash) return(1);
		while(peek(self,0)=='[') {
			if (kind==2) return(1);
			kind=skipTable(self); if (!kind) return(0);
			skipAll(self);
			}
		return(divider(self)=='=');
		}

	static bool isNextValue(struct TEXT_ text) {
		Self self=&text; int level=0;
		if (_ hash)  return(0);
		if (_ slash) return(1);
		++_ a; skipBlanks(self);
		if (peek(self,0)=='\n' || peek(self,0)=='<') return(1);
		if (starts(self,"\"\"\"") || starts(self,"\'\'\'")) return(0);
		while(_ a<_ end) {
			int cc=peek(self,0);
			if (cc=='\"' || cc=='\'') { skipQuoted(self); continue; }
			if (cc==';' || cc=='(' || starts(self,"/*")) return(1);
			if (cc=='#' || cc==',' || cc=='}' || cc=='[' || (cc=='\n' && !level)) return(0);
			if (cc=='{') ++level;
			++_ a;
			}
		return(0);
		}

uhuge CodaAny_Detect(int count,pointer block) {
	if (!block || count<=0) return(PLIST_Json);
	if (isUtf16(count,block)) {
		cleanO Char text=utf16_ToText(count,block);
		if (!text) { OErrorSet(0); return(PLIST_NextStep); }
		return CodaAny_Detect(cs_length(text),text);
		}
	Self self=alocS(sizeat(Self));
		_ a=block;
		_ end=_ a+count;
	if (count>8 && starts(self,"bplist0")) return(PLIST_Binary);
	if (starts(self,BOMx3)) _ a+=3;
	if (starts(self,"// !$*UTF8*$!")) return(PLIST_NextStep);

	skipAll(self);
	struct TEXT_ json=(*self);
	for(int len;(len=json5Space((uchar *)json.a,json.end-json.a));skipAll(&json)) json.a+=len;
	if (json.a!=_ a && !json.hash) {
		if (peek(&json,0)=='[') return(PLIST_Json);
		if (peek(&json,0)=='{') return(isNextDict(json) ? PLIST_NextStep : PLIST_Json);
		}

	uhuge unsure=(_ hash ? PLIST_Yaml : PLIST_Json);
	int cc=peek(self,0),c2=peek(self,1);
	if (cc==EOF) return(_ hash ? PLIST_Toml : PLIST_Json);
	if (cc=='<') {
		if (c2=='<') return(PLIST_Yaml);
		return(isNextData(*self) ? PLIST_NextStep : PLIST_Apple);
		}
	if (cc=='(') return(PLIST_NextStep);
	if (cc=='{') return(isNextDict(*self)  ? PLIST_NextStep : unsure);
	if (cc=='[') return(isTomlTable(*self) ? PLIST_Toml     : unsure);
	if (cc_inString(cc,"%&*!|>")) return(PLIST_Yaml);

	struct TEXT_ word=(*self);
	skipWord(&word); skipBlanks(&word);
	bool equal=(peek(&word,0)=='=');
	if ((cc=='-' || cc=='?') && isSpace(c2) && !equal) return(PLIST_Yaml);
	if (starts(self,"---") && isSpace(peek(self,3)) && !equal) return(PLIST_Yaml);

	skipAll(&word);
	if (peek(&word,0)==';') return(PLIST_NextStep);
	if (peek(&word,0)=='=' && word.slash) return(PLIST_NextStep);

	int div=divider(self);
	if (div==':') return(PLIST_Yaml);
	if (div=='=') return(isNextValue(*self) ? PLIST_NextStep : PLIST_Toml);
	return(unsure);
	}

Obj CodaAny_FromBlock(int count,pointer block,uhuge flags) {
	if (!block || count<0) OAbort("Null data!");
	if (flags&~(PLIST_KNOWN|PLIST_NEWFMTS)) OAbort("bad flags 0x%llx.",flags);
	if (PList_formats(flags)==PLIST_CSource) OAbort("C source can only be saved, not loaded.");
	flags&=~PLIST_CSource;
	if (PList_formats(flags)!=PLIST_INI) flags&=~PLIST_INI;
	uhuge formats=PList_formats(flags),found=formats;

	if (!(PList_oneFormat(flags) && (formats&PLIST_NEWFMTS))) {
		found=CodaAny_Detect(count,block);
		if (isUtf16(count,block) && found!=PLIST_Apple && found!=PLIST_NextStep)
			OAbort("UTF-16 text loads only as Apple XML or a NeXTSTEP plist.");
		if (found==PLIST_Json && formats && !(formats&PLIST_Json)) {
			if (formats&PLIST_Toml) found=PLIST_Toml;
			if (formats&PLIST_Yaml) found=PLIST_Yaml;
			}
		uhuge same=(found==PLIST_Apple ? PLIST_Apple|PLIST_Coda_C : found);
		if (formats && !(formats&same)) {
			char *name=(found==PLIST_Yaml ? "YAML" : found==PLIST_Toml ? "TOML" :
				found==PLIST_NextStep ? "NeXTSTEP" :
				found==PLIST_Binary ? "binary" : found==PLIST_Apple ? "XML" : 0);
			if (!name) OAbort("Unknown file type and JSON was not allowed.");
			OAbort("%s file, but %s was not allowed.",name,name);
			}
		}

	Obj (*fromBlock)(int count,pointer block,uhuge flags)=0;
	if (found==PLIST_Yaml)     fromBlock=Yaml_FromBlock;
	if (found==PLIST_Toml)     fromBlock=Toml_FromBlock;
	if (found==PLIST_NextStep) fromBlock=NextStep_FromBlock;
	if (found==PLIST_INI)      fromBlock=INI_FromBlock;
	if (!fromBlock) return CodaP_FromBlock(count,block,flags&~PLIST_NEWFMTS);

	Obj obj=fromBlock(count,block,flags&~PLIST_FORMATS);
	if (obj) PList_set_lastLoadType(found);
	return(obj);
	}

Obj CodaAny_Load(char *file,uhuge flags) { return CodaP_Loader(file,flags,CodaAny_FromBlock); }

Obj CodaAny_toStream(Obj stream,Obj container,uhuge flags) {
	if (flags&PLIST_INI)      OAbort("INI can only be loaded, not saved.");
	if (flags&PLIST_Yaml)     return Yaml_toStream(stream,container,flags&~PLIST_Yaml);
	if (flags&PLIST_Toml)     return Toml_toStream(stream,container,flags&~PLIST_Toml);
	if (flags&PLIST_NextStep) return NextStep_toStream(stream,container,flags&~PLIST_NextStep);
	if (flags&PLIST_CSource) {
		cleanO Char name=CSource_funName(0);
		return CSource_toStream(stream,container,name,flags&~PLIST_CSource);
		}
	return CodaP_toStream(stream,container,flags);
	}

Obj CodaAny_save(char *file,Obj cntr,uhuge flags) {
	if (flags&PLIST_INI) OAbort("INI can only be loaded, not saved.");
	if (flags&PLIST_CSource) {
		cleanO Char name=CSource_funName(file);
		return CSource_save(file,cntr,name,flags&~PLIST_CSource);
		}
	return CodaP_saver(file,cntr,flags,CodaAny_toStream);
	}

	#include <math.h>
	#include <time.h>

	#define NEXT_MAX_NODES (1<<20)
	#define NEXT_MAX_LEVEL 100

static inline bool isPlain(int cc) {
	return(cc_isAlpha(cc) || cc_is09(cc) || (cc && cc_inString(cc,"_$/:.-")));
	}

static bool isBareStr(char *str) {
	if (!*str || strstr(str,"//") || strstr(str,"___")) return(0);
	for(;*str;++str) if (!(cc_isAlpha(*str) || cc_is09(*str) || cc_inString(*str,"_$/."))) return(0);
	return(1);
	}

static void realText(char *out,int size,double rval) {
	char buf[64]; int k=0;
	for(int j=15;j<=17;++j) {
		coda_snprintf(buf,sizeof(buf),"%.*g",j,rval);
		if (coda_strtod(buf,0)==rval) break;
		}
	bool dot=cc_inString('.',buf);
	for(char *cp=buf;*cp && k<size-3;++cp) {
		if (*cp=='e' && !dot) { out[k++]='.'; out[k++]='0'; dot=1; }
		if (*cp!='+') out[k++]=*cp;
		}
	if (!dot) { out[k++]='.'; out[k++]='0'; }
	out[k]=0;
	}

	#define BLEN 4096
	typedef struct NEXTOUT_ {
		int  iLevel,used;
		bool failed;
		huge nodes;
		uhuge flags;
		oPrintf oprintf;
		Obj stream;
		char b[BLEN+16];
		} *NEXTOUT;
	#undef  Self
	#define Self NEXTOUT

	static void nFlush(Self self) {
		_ b[_ used]=0;
		if (_ used && _ oprintf(_ stream,"%s",_ b)<0) _ failed=1;
		_ used=0;
		}

	static void nPutc(Self self,int cc) {
		if (_ used>=BLEN) nFlush(self);
		_ b[_ used++]=cc;
		}

	static void nPuts(Self self,const char *str) { while(*str) nPutc(self,*str++); }

	static void nIndent(Self self,int level) { nPutc(self,'\n'); while(level-->0) nPutc(self,'\t'); }

	static int nEscape(const char *string,int *code) {
		const uchar *str=(const uchar *)string;
		int cc=(*str);
		if (cc<0x20 || cc==0x7F)       { *code=cc; return(1); }
		if (cc==0xC2 && str[1]<0xA0)   { *code=str[1]; return(2); }
		if (cc==0xE2 && str[1]==0x80 && (str[2]==0xA8 || str[2]==0xA9)) { *code=0x2000|(str[2]&0x3F);
			return(3); }
		if (cc==0xEF && str[1]==0xBB && str[2]==0xBF) { *code=0xFEFF; return(3); }
		if (cc==0xEF && str[1]==0xBF && str[2]>=0xBE) { *code=0xFFC0|(str[2]&0x3F); return(3); }
		return(0);
		}

	static pointer nString(Self self,char *str) {
		if (uc_faults(str)) OAbort("Non-UTF8 string(%.200s)",str);
		if (!hasFlag(NextStep_Strings) && isBareStr(str)) { nPuts(self,str); return(self); }

		nPutc(self,'\"');
		while(*str) {
			int cc=(*str),code=0,len=nEscape(str,&code);
			if (!len) {
				if (cc=='\\' || cc=='\"') nPutc(self,'\\');
				nPutc(self,cc); ++str; continue;
				}
			char temp[16];
			if (code=='\n')  cs_copy(temp,"\\n");
			ei (code=='\t')  cs_copy(temp,"\\t");
			ei (code=='\r')  cs_copy(temp,"\\r");
			else             snprintf(temp,sizeof(temp),"\\U%04x",code);
			nPuts(self,temp); str+=len;
			}
		nPutc(self,'\"');
		return(self);
		}

	static void nData(Self self,Data data) {
		int nel=Data_count(data); uchar *bytes=(uchar *)data;
		static char hex[]="0123456789abcdef";
		nPutc(self,'<');
		for(int j=0;j<nel;++j) {
			if (j && j%4==0) nPutc(self,32);
			nPutc(self,hex[bytes[j]>>4]); nPutc(self,hex[bytes[j]&15]);
			}
		nPutc(self,'>');
		}

	static pointer nLeaf(Self self,Obj obj) {
		if (isa_JsonNull(obj)) {
			if (hasFlag(PLIST_Strict)) OAbort("Strict: <null> is not supported in a NeXTSTEP plist.");
			nPuts(self,"{ CF$Null = YES; }");
			}
		ei (isa_(obj,HugeUID)) {
			if (hasFlag(PLIST_Strict)) OAbort("Strict: <uid> is not supported in a NeXTSTEP plist.");
			char buf[64]; snprintf(buf,sizeof(buf),"{ CF$UID = %lld; }",*(HugeUID)obj);
			nPuts(self,buf);
			}
		ei (isa_(obj,DateString)) {
			if (!DateString_toGmtime(obj)) return(0);
			return nString(self,obj);
			}
		ei (isa_(obj,Char)) return nString(self,obj);
		ei (isa_(obj,Data)) nData(self,obj);
		ei (isa_(obj,Bool)) return nString(self,(*(Bool)obj ? "YES" : "NO"));
		ei (isa_(obj,Real)) {
			if (!isfinite(*(Real)obj)) OAbort("Non finite Real Value?");
			char buf[80]; realText(buf,sizeof(buf),*(Real)obj);
			return nString(self,buf);
			}
		ei (isa_(obj,Huge)) {
			cleanO Char aa=Huge2_ToString(obj); if (!aa) return(0);
			return nString(self,aa);
			}
		else OAbort("class[%s] is not a supported NeXTSTEP leaf type.",kindO(obj));
		return(self);
		}

	static pointer nItem(Self self,Obj obj,int indent) {
		if (++_ iLevel>NEXT_MAX_LEVEL) OAbort("too many levels(%d). Circular?",_ iLevel);
		if (++_ nodes>NEXT_MAX_NODES)
			OAbort("more than %d nodes; shared containers expanding?",(int)NEXT_MAX_NODES);
		if (_ failed) return FileMem_streamError(_ stream,_ flags);

		if (isa_(obj,Dictionary)) {
			int nel=Dictionary_count((Dictionary)obj);
			cleanC Pointer vector=Dictionary_AllKeysC(obj);
			if (hasFlag(PLIST_SortKeys)) pointer_sort2(vector,nel,strcmp);
			nPutc(self,'{');
			for(int j=0;j<nel;++j) {
				char *key=vector[j];
				nIndent(self,indent+1);
				if (!nString(self,key)) return(0);
				nPuts(self," = ");
				if (!nItem(self,Dictionary_keywordFromWord(key)->item,indent+1)) return(0);
				nPutc(self,';');
				}
			nIndent(self,indent);
			nPutc(self,'}');
			}
		ei (isa_(obj,Array)) {
			if (Array_isaSet(obj) && hasFlag(PLIST_Strict))
				OAbort("Strict: <Set> not allowed in a NeXTSTEP plist as an array.");
			int nel=Array_get_count(obj);
			nPutc(self,'(');
			for(int j=0;j<nel;++j) {
				nIndent(self,indent+1);
				if (!nItem(self,Array_subInt(obj,j),indent+1)) return(0);
				nPutc(self,',');
				}
			nIndent(self,indent);
			nPutc(self,')');
			}
		else { if (!nLeaf(self,obj)) return(0); }
		--_ iLevel;
		return(self);
		}

	static pointer nStrings(Self self,Obj obj) {
		if (!isa_(obj,Dictionary)) OAbort("NextStep_Strings saves a Dictionary, not a %s.",kindO(obj));
		int nel=Dictionary_count((Dictionary)obj);
		cleanC Pointer vector=Dictionary_AllKeysC(obj);
		if (hasFlag(PLIST_SortKeys)) pointer_sort2(vector,nel,strcmp);
		for(int j=0;j<nel;++j) {
			char *key=vector[j];
			Obj item=Dictionary_keywordFromWord(key)->item;
			if (isa_(item,Dictionary) || isa_(item,Array) || isa_JsonNull(item) || isa_(item,HugeUID))
				OAbort("NextStep_Strings: the value of '%.40s' can not be a %s.",key,kindO(item));
			if (!nString(self,key)) return(0);
			nPuts(self," = ");
			if (!nItem(self,item,0)) return(0);
			nPuts(self,";\n");
			}
		return(self);
		}

Obj NextStep_toStream(Obj stream,Obj container,uhuge flags) {
	if (!stream)    OAbort("Void stream?");
	if (!container) OAbort("Void container?");

	if (PList_knownFmtBad(flags,PLIST_NextStep)) OAbort("bad flags 0x%llx for a NeXTSTEP plist.",flags);

	oPrintf oprintf=(pointer)FILE_printf;
	if (hasFlag2(PLIST_ObjectStream)) {
		oprintf=OResponds(stream,oPrintf);
		if (!oprintf) OAbort("stream does not respond to: %s",sig_oPrintf);
		}
	Self self=alocS(sizeat(Self));
		_ flags=flags;
		_ oprintf=oprintf;
		_ stream=stream;

	if (hasFlag(NextStep_Strings)) { if (!nStrings(self,container)) return(0); }
	else {
		nPuts(self,"// !$*UTF8*$!\n");
		if (!nItem(self,container,0)) return(0);
		nPutc(self,'\n');
		}
	nFlush(self);
	if (_ failed) return FileMem_streamError(_ stream,_ flags);
	return(container);
	}

	#undef BLEN

Obj NextStep_save(char *file,Obj cntr,uhuge flags) { return CodaP_saver(file,cntr,flags,NextStep_toStream); }

	typedef struct NEXTIN_ {
		char *a;
		char *b;
		size_t used,room;
		int  pos,lno,iLevel;
		huge nodes;
		uhuge flags;
		} *NEXTIN;
	#undef  Self
	#define Self NEXTIN

	static pointer nextAbort(Self self,Char msg) {
		Error_F("NeXTSTEP line %d: %s",_ lno+1,msg);
		freeO(msg);
		return(0);
		}

	#undef  abortP
	#define abortP(...) return(nextAbort(self,Char_F(__VA_ARGS__)))

	static Obj nCheck(Self self,Obj obj) {
		if (!obj) abortP("%s",(OError() ? OError() : "bad value"));
		return(obj);
		}

	static bool nLineEnd(Self self) {
		char *cp=_ a+_ pos;
		return(cp[0]=='\n' || (cp[0]=='\r' && cp[1]!='\n'));
		}

	static int nSkip(Self self) {
		while(1) {
			int cc=_ a[_ pos],c2=(cc ? _ a[_ pos+1] : 0);
			if (nLineEnd(self)) ++_ lno;
			if (cc==32 || (cc>=9 && cc<=13)) { ++_ pos; continue; }
			if (cc=='/' && c2=='/') { while(_ a[_ pos] && !nLineEnd(self)) ++_ pos; continue; }
			if (cc=='/' && c2=='*') {
				for(_ pos+=2;!(_ a[_ pos]=='*' && _ a[_ pos+1]=='/');++_ pos) {
					if (!_ a[_ pos]) { nextAbort(self,Char_F("no end of the comment")); return(-1); }
					if (nLineEnd(self)) ++_ lno;
					}
				_ pos+=2; continue;
				}
			return(cc&0xFF);
			}
		}

	static unsigned short nextLatin[128]={
		0xA0,0xC0,0xC1,0xC2,0xC3,0xC4,0xC5,0xC7,0xC8,0xC9,0xCA,0xCB,0xCC,0xCD,0xCE,0xCF,
		0xD0,0xD1,0xD2,0xD3,0xD4,0xD5,0xD6,0xD9,0xDA,0xDB,0xDC,0xDD,0xDE,0xB5,0xD7,0xF7,
		0xA9,0xA1,0xA2,0xA3,0x2044,0xA5,0x192,0xA7,0xA4,0x2019,0x201C,0xAB,0x2039,0x203A,0xFB01,0xFB02,
		0xAE,0x2013,0x2020,0x2021,0xB7,0xA6,0xB6,0x2022,0x201A,0x201E,0x201D,0xBB,0x2026,0x2030,0xAC,0xBF,
		0xB9,0x2CB,0xB4,0x2C6,0x2DC,0xAF,0x2D8,0x2D9,0xA8,0xB2,0x2DA,0xB8,0xB3,0x2DD,0x2DB,0x2C7,
		0x2014,0xB1,0xBC,0xBD,0xBE,0xE0,0xE1,0xE2,0xE3,0xE4,0xE5,0xE7,0xE8,0xE9,0xEA,0xEB,
		0xEC,0xC6,0xED,0xAA,0xEE,0xEF,0xF0,0xF1,0x141,0xD8,0x152,0xBA,0xF2,0xF3,0xF4,0xF5,
		0xF6,0xE6,0xF9,0xFA,0xFB,0x131,0xFC,0xFD,0x142,0xF8,0x153,0xDF,0xFE,0xFF,0xFFFD,0xFFFD };

	static void nPut(Self self,int cc) { if (_ used+1<_ room) _ b[_ used++]=cc; }

	static int nHex4(Self self) {
		int code=0,j;
		for(j=0;j<4;++j) {
			int cc=cc_toLow(_ a[_ pos]);
			if (!(cc_is09(cc) || (cc>='a' && cc<='f'))) break;
			code=code*16+(cc_is09(cc) ? cc-'0' : cc-'a'+10); ++_ pos;
			}
		return(j ? code : -1);
		}

	static pointer nEscaped(Self self) {
		static char from[]="abfnrtv";
		static int  into[]={7,8,12,10,13,9,11};
		int cc=_ a[++_ pos],code; if (!cc) abortP("no closing quote");
		if (cc>='0' && cc<='7') {
			code=0;
			for(int j=0;j<3 && _ a[_ pos]>='0' && _ a[_ pos]<='7';++j) code=code*8+_ a[_ pos++]-'0';
			code&=0xFF; if (code>=0x80) code=nextLatin[code-0x80];
			}
		ei (cc=='U' || cc=='u') {
			++_ pos; code=nHex4(self); if (code<0) abortP("bad \\%c escape in a string",cc);
			if ((code&~0x3FF)==0xD800 && _ a[_ pos]=='\\' && cc_toLow(_ a[_ pos+1])=='u') {
				int back=_ pos; _ pos+=2;
				int low=nHex4(self);
				if ((low&~0x3FF)==0xDC00) code=((code&0x3FF)<<10 | (low&0x3FF))+0x10000;
				  else _ pos=back;
				}
			if (code>=0xD800 && code<=0xDFFF) {
				if (hasFlag(PLIST_Strict)) abortP("unpaired surrogate \\U%04x in a string",code);
				code=0xFFFD;
				}
			}
		else {
			int ix=cc_pos(cc,from);
			if (ix==EOF) {
				if (nLineEnd(self)) ++_ lno;
				++_ pos; nPut(self,cc); return(self);
				}
			++_ pos;
			code=into[ix];
			}
		if (!code) abortP("escaped NUL in a string: a C string cannot hold it.");
		char temp[8]; char *end=uc_encode(temp,code,0);
		for(char *cp=temp;cp<end;++cp) nPut(self,*cp);
		return(self);
		}

	static pointer nLoadString(Self self) {
		int quote=_ a[_ pos];
		_ used=0;
		if (quote!='\"' && quote!='\'') {
			while(isPlain(_ a[_ pos])) nPut(self,_ a[_ pos++]);
			if (!_ used) abortP("unexpected character '%.4s'",_ a+_ pos);
			}
		else {
			++_ pos;
			while(1) {
				int cc=_ a[_ pos]; if (!cc) abortP("no closing quote");
				if (cc==quote) break;
				if (cc=='\\') { if (!nEscaped(self)) return(0); continue; }
				if (nLineEnd(self)) ++_ lno;
				nPut(self,cc); ++_ pos;
				}
			++_ pos;
			}
		_ b[_ used]=0;
		if ((huge)_ used+8>Memory_alocO_max())
			abortP("string of %lld bytes is too large, the limit is %lld.",(huge)_ used,Memory_alocO_max()-8);
		return(self);
		}

	static Obj nDate(Self self,char *text) {
		static char form[]="0000-00-00 00:00:00 +0000";
		int v[8]={0},n=0;
		for(int j=0;j<(int)sizeof(form);++j) {
			if (form[j]=='0' ? !cc_is09(text[j]) : (text[j]!=form[j] && !(form[j]=='+' && text[j]=='-')))
				abortP("bad date '%.40s'",text);
			}
		static int from[]={0,5,8,11,14,17,21,23},size[]={4,2,2,2,2,2,2,2};
		for(n=0;n<8;++n) for(int j=0;j<size[n];++j) v[n]=v[n]*10+text[from[n]+j]-'0';
		if (v[6]>23 || v[7]>59) abortP("bad time zone in '%.40s'",text);

		struct_tm when; cs_blockZero(&when,sizeof(when));
		when.tm_year=v[0]-1900; when.tm_mon=v[1]-1; when.tm_mday=v[2]; when.tm_hour=v[3];
			when.tm_min=v[4]; when.tm_sec=v[5];
		if (!Gmtime_check(&when)) return nCheck(self,0);
		int mins=v[3]*60+v[4]+(v[6]*60+v[7])*(text[20]=='-' ? 1 : -1);
		if (mins<0) {
			mins+=24*60;
			if (--when.tm_mday<1) {
				if (--when.tm_mon<0) { when.tm_mon=11; --when.tm_year; }
				for(when.tm_mday=31;!Gmtime_check(&when);--when.tm_mday) ;
				OErrorSet(0);
				}
			}
		ei (mins>=24*60) {
			mins-=24*60; ++when.tm_mday;
			if (!Gmtime_check(&when)) {
				OErrorSet(0); when.tm_mday=1;
				if (++when.tm_mon>11) { when.tm_mon=0; ++when.tm_year; }
				}
			}
		when.tm_hour=mins/60; when.tm_min=mins%60;
		if (when.tm_year<-1900 || when.tm_year>9999-1900) abortP("'%.40s' is out of range in UTC",text);
		return DateString_FromGmtime(&when);
		}

	static Obj nLoadData(Self self) {
		int kind=_ a[++_ pos]; _ used=0;
		if (kind=='*' || kind=='[') {
			if (hasFlag(PLIST_Strict)) abortP("Strict: <%c is a GNUstep extension",kind);
			++_ pos;
			while(_ a[_ pos] && _ a[_ pos]!='>') { if (nLineEnd(self)) ++_ lno; nPut(self,_ a[_ pos++]); }
			if (!_ a[_ pos]) abortP("no closing >");
			++_ pos; _ b[_ used]=0;
			if (kind=='[') {
				if (!_ used || _ b[_ used-1]!=']') abortP("expected ]> after the data");
				_ b[_ used-1]=0;
				return nCheck(self,Data_FromString(0,_ b));
				}
			char *str=_ b+(_ used>0); int len=(int)strnlen(str,1001);
			if (len>=2 && (*str=='\"' || *str=='\'') && str[len-1]==*str) { str[len-1]=0; ++str; len-=2; }
			if (len>1000) abortP("a value is more than 1000 characters long");
			if (_ b[0]=='I') return nCheck(self,Huge2_FromString(str));
			if (_ b[0]=='R') {
				Real real=nCheck(self,Real_FromString(0,str)); if (!real) return(0);
				if (!isfinite(*real)) { freeO(real); abortP("Non finite Real Value?"); }
				return(real);
				}
			if (_ b[0]=='B' && (cs_exact(str,"Y") || cs_exact(str,"N"))) return Bool_Value(*str=='Y');
			if (_ b[0]=='D') return nDate(self,str);
			abortP("unknown value <*%.40s>",_ b);
			}
		int high=-1;
		for(;_ a[_ pos]!='>';++_ pos) {
			int cc=cc_toLow(_ a[_ pos]); if (!cc) abortP("no closing >");
			if (high<0 && (cc==32 || (cc>=9 && cc<=13))) { if (nLineEnd(self)) ++_ lno; continue; }
			if (!(cc_is09(cc) || (cc>='a' && cc<='f'))) abortP("bad character in <data>");
			int digit=(cc_is09(cc) ? cc-'0' : cc-'a'+10);
			if (high<0) high=digit; else { nPut(self,high<<4|digit); high=-1; }
			}
		if (high>=0) abortP("odd number of hex digits in <data>");
		++_ pos;
		if ((huge)_ used>Memory_alocO_max()) abortP("data of %lld bytes is too large",(huge)_ used);
		return Data_NewBlock(0,(int)_ used,_ b);
		}

	static Obj nLoadItem(Self self) ;

	static Obj nLoadArray(Self self) {
		cleanO Array array=newO(Array);
		++_ pos;
		while(1) {
			int cc=nSkip(self); if (cc<0) return(0);
			if (cc==')') break;
			Obj obj=nLoadItem(self); if (!obj) return(0);
			if (isa_JsonNull(obj)) { Array_add(array,0); freeO(obj); }
			  else Array_take(array,obj);
			cc=nSkip(self); if (cc<0) return(0);
			if (cc==')') break;
			if (cc!=',') abortP("expected ',' or ')'");
			++_ pos;
			}
		++_ pos;
		return keepO(array);
		}

	static Obj nLoadDict(Self self,int ender) {
		cleanO Dictionary dict=newO(Dictionary);
		while(1) {
			int cc=nSkip(self); if (cc<0) return(0);
			if (cc==ender) break;
			if (!cc) abortP("no closing }");
			if (!nLoadString(self)) return(0);
			cleanO Char key=Char_Value(_ b);
			if (hasFlag(PLIST_Strict) && Dict_sub(dict,key)) abortP("Strict: duplicate key '%.40s'",key);

			cc=nSkip(self); if (cc<0) return(0);
			if (cc==';') {
				if (++_ nodes>NEXT_MAX_NODES) abortP("more than %d nodes",(int)NEXT_MAX_NODES);
				Dict_set(dict,key,key);
				}
			ei (cc=='=') {
				++_ pos;
				Obj obj=nLoadItem(self); if (!obj) return(0);
				Dict_take(dict,key,obj);
				cc=nSkip(self); if (cc<0) return(0);
				if (cc==ender && !hasFlag(PLIST_Strict)) break;
				}
			else abortP("expected '=' after the key '%.40s'",key);
			if (cc!=';') abortP("expected ';' after the value of '%.40s'",key);
			++_ pos;
			}
		if (ender) ++_ pos;
		if (Dictionary_count(dict)==1 && !hasFlag(PLIST_Strict)) {
			Keyword key=Dictionary_scan(dict);
			if (cs_exact("CF$UID", key->word) && isa_(key->item,Char)) {
				char *str=(char *)key->item; huge uid=0; int j;
				for(j=0;cc_is09(str[j]) && uid<=(INT64_MAX-(str[j]-'0'))/10;++j) uid=uid*10+(str[j]-'0');
				if (j && !str[j]) return HugeUID_Value(uid);
				}
			if (cs_exact("CF$Null",key->word) && isa_(key->item,Char) && cs_exact("YES",(char *)key->item))
				return JsonNull_Value();
			Obj obj=cfDateData(key); if (obj) return(obj);
			}
		return keepO(dict);
		}

	static Obj nLoadItem(Self self) {
		if (++_ iLevel>NEXT_MAX_LEVEL) abortP("too many levels(%d)",_ iLevel);
		if (++_ nodes>NEXT_MAX_NODES)  abortP("more than %d nodes",(int)NEXT_MAX_NODES);
		int cc=nSkip(self); if (cc<0) return(0);
		if (!cc) abortP("a value is missing at the end");
		Obj obj=0;
		if (cc=='{')  { ++_ pos; obj=nLoadDict(self,'}'); }
		ei (cc=='(')  obj=nLoadArray(self);
		ei (cc=='<')  obj=nLoadData(self);
		else {
			if (!nLoadString(self)) return(0);
			obj=Char_Value(_ b);
			}
		--_ iLevel;
		return(obj);
		}

	static bool nIsStrings(Self self) {
		struct NEXTIN_ save=(*self); bool yes=0;
		if (nLoadString(self)) { int cc=nSkip(self); yes=(cc=='=' || cc==';'); }
		*self=save; OErrorSet(0);
		return(yes);
		}

Obj NextStep_FromBlock(int count,pointer block,uhuge flags) {
	if (!block || count<0) OAbort("Null data!");
	if ((flags&~PLIST_KNOWN) || (PList_formats(flags) && !(flags&PLIST_NextStep)))
		OAbort("bad flags 0x%llx for a NeXTSTEP plist.",flags);

	char *text=block; bool wide=isUtf16(count,block);
	cleanO Char utf8=(wide ? utf16_ToText(count,block) : 0);
	if (wide) { if (!utf8) return(0); text=utf8; count=cs_length(utf8); }
	ei (count>=3 && 0==cs_blockCmp(text,BOMx3,3)) { text+=3; count-=3; }
	while(count>0 && !text[count-1]) --count;

	cleanC Char copy=allocC((size_t)count+1);
	int nel=0;
	for(int j=0;j<count;++j) {
		int cc=(uchar)text[j];
		if (!cc) OAbort("NUL byte inside the NeXTSTEP text (offset %d).",j);
		copy[nel++]=cc;
		}
	if (uc_faults(copy))     OAbort("Non-UTF8 NeXTSTEP text.");

	Self self=alocS(sizeat(Self));
		_ flags=flags;
		_ a=copy;
		_ room=2*(size_t)nel+16;
	cleanC Char string=allocC(_ room); _ b=string;

	int cc=nSkip(self); if (cc<0) return(0);
	if (!cc) abortP("empty text");
	bool strings=(cc!='{' && cc!='(' && cc!='<' && nIsStrings(self));
	cleanO Obj obj=(strings ? nLoadDict(self,0) : nLoadItem(self)); if (!obj) return(0);

	if (hasFlag(PLIST_NoTrailing)) {
		cc=nSkip(self); if (cc<0) return(0);
		if (cc) abortP("characters after the value");
		}
	PList_set_lastLoadType(PLIST_NextStep);
	return keepO(obj);
	}

Obj NextStep_Load(char *file,uhuge flags) { return CodaP_Loader(file,flags,NextStep_FromBlock); }

	#include <math.h>
	#include <errno.h>
	#include <time.h>

	#define TOML_MAX_NODES (1<<20)
	#define TOML_MAX_LEVEL 100

static inline bool isBare(int cc) { return(cc_isAlpha(cc) || cc_is09(cc) || cc=='_' || cc=='-'); }

static bool fits64(Huge self) {
	return(Huge_count(self)<2 || (self[1]==0 && self[0]>=0) || (self[1]==-1 && self[0]<0));
	}

	#define BLEN 4096
	typedef struct TOMLOUT_ {
		int  iLevel,used;
		bool failed,any;
		huge nodes;
		uhuge flags;
		oPrintf oprintf;
		Obj stream;
		char b[BLEN+16];
		} *TOMLOUT;
	#undef  Self
	#define Self TOMLOUT

	typedef struct TOMLPATH_ { struct TOMLPATH_ *parent; char *key; } TomlPath;

	static void tFlush(Self self) {
		_ b[_ used]=0;
		if (_ used && _ oprintf(_ stream,"%s",_ b)<0) _ failed=1;
		_ used=0;
		}

	static void tPutc(Self self,int cc) {
		if (_ used>=BLEN) tFlush(self);
		_ b[_ used++]=cc; _ any=1;
		}

	static void tPuts(Self self,const char *str) { while(*str) tPutc(self,*str++); }

	static int tEscape(const char *string,int *code) {
		const uchar *str=(const uchar *)string;
		int cc=(*str);
		if (cc<0x20 || cc==0x7F)       { *code=cc; return(1); }
		if (cc==0xC2 && str[1]<0xA0)   { *code=str[1]; return(2); }
		if (cc==0xE2 && str[1]==0x80 && (str[2]==0xA8 || str[2]==0xA9)) { *code=0x2000|(str[2]&0x3F);
			return(3); }
		if (cc==0xEF && str[1]==0xBB && str[2]==0xBF) { *code=0xFEFF; return(3); }
		if (cc==0xEF && str[1]==0xBF && str[2]>=0xBE) { *code=0xFFC0|(str[2]&0x3F); return(3); }
		return(0);
		}

	static pointer tString(Self self,char *str,bool lines) {
		if (uc_faults(str)) OAbort("Non-UTF8 string(%.200s)",str);
		tPuts(self,(lines ? "\"\"\"\n" : "\""));
		for(int last=0;*str;) {
			int cc=(*str),code=0,len=tEscape(str,&code);
			if (!len || (lines && (cc=='\n' || cc=='\t'))) {
				if (cc=='\\' || (cc=='\"' && (!lines || last=='\"' || !str[1]))) tPutc(self,'\\');
				tPutc(self,cc); last=cc; ++str; continue;
				}
			char temp[16];
			if (code=='\n')  cs_copy(temp,"\\n");
			ei (code=='\t')  cs_copy(temp,"\\t");
			ei (code=='\r')  cs_copy(temp,"\\r");
			ei (code=='\f')  cs_copy(temp,"\\f");
			ei (code=='\b')  cs_copy(temp,"\\b");
			else             snprintf(temp,sizeof(temp),"\\u%04X",code);
			tPuts(self,temp); str+=len; last=0;
			}
		tPuts(self,(lines ? "\"\"\"" : "\""));
		return(self);
		}

	static pointer tWriteKey(Self self,char *key) {
		bool bare=(*key!=0);
		for(int j=0;key[j] && bare;++j) bare=isBare(key[j]);
		if (!bare) return tString(self,key,0);
		tPuts(self,key);
		return(self);
		}

	static pointer tWritePath(Self self,TomlPath *path) {
		if (path->parent) {
			if (!tWritePath(self,path->parent)) return(0);
			tPutc(self,'.');
			}
		return tWriteKey(self,path->key);
		}

	static void tReal(Self self,double rval) {
		if (isnan(rval)) { tPuts(self,"nan"); return; }
		if (isinf(rval)) { tPuts(self,(rval<0 ? "-inf" : "inf")); return; }
		char buf[64];
		for(int j=15;j<=17;++j) {
			coda_snprintf(buf,sizeof(buf),"%.*g",j,rval);
			if (coda_strtod(buf,0)==rval) break;
			}
		bool dot=cc_inString('.',buf);
		for(char *cp=buf;*cp;++cp) {
			if (*cp=='e' && !dot) { tPuts(self,".0"); dot=1; }
			tPutc(self,*cp);
			}
		if (!dot) tPuts(self,".0");
		}

	static pointer tLeaf(Self self,Obj obj) {
		if (isa_JsonNull(obj)) {
			if (hasFlag(PLIST_Strict)) OAbort("Strict: <null> is not supported in TOML.");
			tPuts(self,"{\"CF$Null\" = true}");
			return(self);
			}
		if (isa_(obj,HugeUID)) {
			if (hasFlag(PLIST_Strict)) OAbort("Strict: <uid> is not supported in TOML.");
			char buf[64]; snprintf(buf,sizeof(buf),"{\"CF$UID\" = %lld}",*(HugeUID)obj);
			tPuts(self,buf);
			return(self);
			}
		if (isa_(obj,DateString)) {
			if (!DateString_toGmtime(obj)) return(0);
			tPuts(self,obj);
			return(self);
			}
		if (isa_(obj,Char)) return tString(self,obj,cc_inString('\n',(char *)obj));
		if (isa_(obj,Real)) { tReal(self,*(Real)obj); return(self); }

		if (!isa_(obj,Bool) && !isa_(obj,Huge) && !isa_(obj,Data))
			OAbort("class[%s] is not a supported TOML leaf type.",kindO(obj));
		if (hasFlag(PLIST_Strict)) {
			if (isa_(obj,Data)) OAbort("Strict: <data> is not supported in TOML.");
			if (isa_(obj,Huge) && !fits64(obj)) OAbort("Strict: a TOML integer has 64 bits with a sign.");
			}
		cleanO Char aa=obj_(ToString,obj); if (!aa) return(0);
		if (isa_(obj,Data)) tPuts(self,"{\"CF$Data\" = \"");
		tPuts(self,aa);
		if (isa_(obj,Data)) tPuts(self,"\"}");
		return(self);
		}

	static pointer tDeeper(Self self) {
		if (++_ iLevel>TOML_MAX_LEVEL) OAbort("too many levels(%d). Circular?",_ iLevel);
		if (++_ nodes>TOML_MAX_NODES)
			OAbort("more than %d nodes; shared containers expanding?",(int)TOML_MAX_NODES);
		if (_ failed) return FileMem_streamError(_ stream,_ flags);
		return(self);
		}

	static Pointer tKeysC(Self self,Dictionary dict) {
		Pointer vector=Dictionary_AllKeysC(dict);
		if (hasFlag(PLIST_SortKeys)) pointer_sort2(vector,Dictionary_count(dict),strcmp);
		return(vector);
		}

	static pointer tValue(Self self,Obj obj,int indent) {
		if (!tDeeper(self)) return(0);
		if (isa_(obj,Dictionary)) {
			int nel=Dictionary_count((Dictionary)obj);
			cleanC Pointer vector=tKeysC(self,obj);
			tPutc(self,'{');
			for(int j=0;j<nel;++j) {
				char *key=vector[j];
				if (j) tPuts(self,", ");
				if (!tWriteKey(self,key)) return(0);
				tPuts(self," = ");
				if (!tValue(self,Dictionary_keywordFromWord(key)->item,indent)) return(0);
				}
			tPutc(self,'}');
			}
		ei (isa_(obj,Array)) {
			int nel=Array_get_count(obj); bool lines=0;
			if (Array_isaSet(obj) && hasFlag(PLIST_Strict))
				OAbort("Strict: <Set> not allowed in TOML as an array.");
			for(int j=0;j<nel && !lines;++j) {
				Obj sub=Array_subInt(obj,j); lines=(isa_(sub,Dictionary) || isa_(sub,Array));
				}
			tPutc(self,'[');
			for(int j=0;j<nel;++j) {
				if (lines) { tPutc(self,'\n'); for(int k=0;k<=indent;++k) tPuts(self,"  "); }
				ei (j) tPutc(self,32);
				if (!tValue(self,Array_subInt(obj,j),indent+1)) return(0);
				if (j<nel-1) tPutc(self,',');
				}
			if (lines) { tPutc(self,'\n'); for(int k=0;k<indent;++k) tPuts(self,"  "); }
			tPutc(self,']');
			}
		else { if (!tLeaf(self,obj)) return(0); }
		--_ iLevel;
		return(self);
		}

	static bool tIsTables(Obj obj) {
		if (!isa_(obj,Array)) return(0);
		int nel=Array_get_count(obj);
		for(int j=0;j<nel;++j) if (!isa_(Array_subInt(obj,j),Dictionary)) return(0);
		return(nel>0);
		}

	static pointer tHeader(Self self,TomlPath *path,char *open,char *close) {
		if (_ any) tPutc(self,'\n');
		tPuts(self,open);
		if (!tWritePath(self,path)) return(0);
		tPuts(self,close);
		return(self);
		}

	static pointer tTable(Self self,Dictionary dict,TomlPath *path,bool element) {
		if (!tDeeper(self)) return(0);
		int j,nel=Dictionary_count(dict),plain=0;
		cleanC Pointer vector=tKeysC(self,dict);
		for(j=0;j<nel;++j) {
			Obj obj=Dictionary_keywordFromWord((char *)vector[j])->item;
			if (!isa_(obj,Dictionary) && !tIsTables(obj)) ++plain;
			}
		if (path && !element && (plain || !nel)) { if (!tHeader(self,path,"[","]\n")) return(0); }
		for(j=0;j<nel && plain;++j) {
			char *key=vector[j]; Obj obj=Dictionary_keywordFromWord(key)->item;
			if (isa_(obj,Dictionary) || tIsTables(obj)) continue;
			if (!tWriteKey(self,key)) return(0);
			tPuts(self," = ");
			if (!tValue(self,obj,0)) return(0);
			tPutc(self,'\n');
			}
		for(j=0;j<nel;++j) {
			char *key=vector[j]; Obj obj=Dictionary_keywordFromWord(key)->item;
			TomlPath sub={path,key};
			if (isa_(obj,Dictionary)) { if (!tTable(self,obj,&sub,0)) return(0); }
			ei (tIsTables(obj)) {
				if (Array_isaSet(obj) && hasFlag(PLIST_Strict))
					OAbort("Strict: <Set> not allowed in TOML as an array.");
				if (!tDeeper(self)) return(0);
				int count=Array_get_count(obj);
				for(int k=0;k<count;++k) {
					if (!tHeader(self,&sub,"[[","]]\n")) return(0);
					if (!tTable(self,Array_subInt(obj,k),&sub,1)) return(0);
					}
				--_ iLevel;
				}
			}
		--_ iLevel;
		return(self);
		}

Obj Toml_toStream(Obj stream,Obj container,uhuge flags) {
	if (!stream)    OAbort("Void stream?");
	if (!container) OAbort("Void container?");

	if (PList_knownFmtBad(flags,PLIST_Toml)) OAbort("bad flags 0x%llx for TOML.",flags);
	if (!isa_(container,Dictionary))
		OAbort("the top object of a TOML file must be a Dictionary, not a class[%s].",kindO(container));

	oPrintf oprintf=(pointer)FILE_printf;
	if (hasFlag2(PLIST_ObjectStream)) {
		oprintf=OResponds(stream,oPrintf);
		if (!oprintf) OAbort("stream does not respond to: %s",sig_oPrintf);
		}
	Self self=alocS(sizeat(Self));
		_ flags=flags;
		_ oprintf=oprintf;
		_ stream=stream;

	if (!tTable(self,container,0,0)) return(0);
	tFlush(self);
	if (_ failed) return FileMem_streamError(_ stream,_ flags);
	return(container);
	}

	#undef BLEN

Obj Toml_save(char *file,Obj cntr,uhuge flags) { return CodaP_saver(file,cntr,flags,Toml_toStream); }

	enum { Made_Header=1, Made_Dotted, Made_Inline, Made_Tables };

	typedef struct TOMLIN_ {
		char *a;
		char *b;
		size_t used,room;
		int  pos,lno,level;
		huge nodes;
		uhuge flags;
		Dictionary table;
		Dictionary made;
		} *TOMLIN;
	#undef  Self
	#define Self TOMLIN

	static pointer tomlAbort(Self self,Char msg) {
		Error_F("TOML line %d: %s",_ lno+1,msg);
		freeO(msg);
		return(0);
		}

	#undef  abortP
	#define abortP(...) return(tomlAbort(self,Char_F(__VA_ARGS__)))

	static Obj tCheck(Self self,Obj obj) {
		if (!obj) abortP("%s",(OError() ? OError() : "bad value"));
		return(obj);
		}

	static inline bool isBlank2(int cc) { return(cc==32 || cc=='\t'); }

	static void tBlanks(Self self) { while(isBlank2(_ a[_ pos])) ++_ pos; }

	static void tComment(Self self) { if (_ a[_ pos]=='#') while(_ a[_ pos] && _ a[_ pos]!='\n') ++_ pos; }

	static bool tSkip(Self self) {
		bool lines=0;
		while(1) {
			tBlanks(self); tComment(self);
			if (_ a[_ pos]!='\n') return(lines);
			++_ pos; ++_ lno; lines=1;
			}
		}

	static pointer tCount(Self self,int level) {
		if (level>TOML_MAX_LEVEL) abortP("too many levels(%d)",level);
		if (++_ nodes>TOML_MAX_NODES) abortP("more than %d nodes",(int)TOML_MAX_NODES);
		return(self);
		}

	static void tSetMade(Self self,Obj obj,int made) {
		char name[32]; snprintf(name,sizeof(name),"%p",obj);
		Dict_take(_ made,name,Int4_Value(made));
		}
	static int tGetMade(Self self,Obj obj) {
		char name[32]; snprintf(name,sizeof(name),"%p",obj);
		Int4 made=Dict_sub(_ made,name); return(made ? *made : 0);
		}

	static void tPut(Self self,int cc) { if (_ used+1<_ room) _ b[_ used++]=cc; }

	static pointer tEscaped(Self self,bool lines) {
		int cc=_ a[++_ pos];
		if (lines && (isBlank2(cc) || cc=='\n')) {
			tBlanks(self); if (_ a[_ pos]!='\n') abortP("bad escape in a string");
			while(isBlank2(_ a[_ pos]) || _ a[_ pos]=='\n') if (_ a[_ pos++]=='\n') ++_ lno;
			return(self);
			}
		static char from[]="btnfr\"\\e";
		static int  into[]={8,9,10,12,13,'\"','\\',27};
		bool old=hasFlag(PLIST_Strict);
		int digits=(cc=='u' ? 4 : cc=='U' ? 8 : cc=='x' && !old ? 2 : 0),ix=(cc ? cc_pos(cc,from) : EOF);
		if (!digits) {
			if (ix==EOF || (cc=='e' && old)) abortP("bad escape in a string");
			tPut(self,into[ix]); ++_ pos;
			return(self);
			}
		int code=0; ++_ pos;
		for(int j=0;j<digits;++j) {
			int dd=cc_toLow(_ a[_ pos]);
			if (!(cc_is09(dd) || (dd>='a' && dd<='f'))) abortP("bad \\%c escape in a string",cc);
			if (code<=UTF8max) code=code*16+(cc_is09(dd) ? dd-'0' : dd-'a'+10);
			++_ pos;
			}
		if (code>UTF8max || (code>=0xD800 && code<=0xDFFF)) abortP("\\%c%0*X is not a char",cc,digits,code);
		if (!code) abortP("escaped NUL in a string: a C string cannot hold it.");
		char temp[8]; char *end=uc_encode(temp,code,0);
		for(char *cp=temp;cp<end;++cp) tPut(self,*cp);
		return(self);
		}

	static Obj tQuotes(Self self,bool key) {
		int quote=_ a[_ pos]; char *str=_ a+_ pos;
		bool lines=(str[1]==quote && str[2]==quote);
		if (lines && key) abortP("a key cannot be a multi-line string");
		_ pos+=(lines ? 3 : 1); _ used=0;
		if (lines && _ a[_ pos]=='\n') { ++_ pos; ++_ lno; }
		while(1) {
			int cc=_ a[_ pos];
			if (!cc || (cc=='\n' && !lines)) abortP("no closing quote");
			if (cc==quote) {
				if (!lines) { ++_ pos; break; }
				int count=1; while(_ a[_ pos+count]==quote && count<5) ++count;
				_ pos+=count;
				if (count>=3) { while(count-->3) tPut(self,cc); break; }
				while(count-->0) tPut(self,cc);
				}
			ei (cc=='\\' && quote=='\"') { if (!tEscaped(self,lines)) return(0); }
			else { if (cc=='\n') ++_ lno; tPut(self,cc); ++_ pos; }
			}
		_ b[_ used]=0;
		if ((huge)_ used+8>Memory_alocO_max())
			abortP("string of %lld bytes is too large, the limit is %lld.",(huge)_ used,Memory_alocO_max()-8);
		return Char_Value(_ b);
		}

	static int tDigits(char **strp,char **outp,int base) {
		char *str=(*strp),*out=(*outp); int nel=0;
		while(1) {
			int cc=cc_toLow(*str),dd=(cc_is09(cc) ? cc-'0' : cc>='a' && cc<='f' ? cc-'a'+10 : 99);
			if (dd<base) { *out++=cc; ++str; ++nel; continue; }
			if (cc!='_') break;
			cc=cc_toLow(str[1]); dd=(cc_is09(cc) ? cc-'0' : cc>='a' && cc<='f' ? cc-'a'+10 : 99);
			if (!nel || dd>=base) return(-1);
			++str;
			}
		*strp=str; *outp=out; *out=0;
		return(nel);
		}

	static Obj tNumber(Self self,char *str) {
		char buf[1100],*out=buf,*text=str; Huge made=0;
		int base=(str[0]!='0' ? 0 : str[1]=='x' ? 16 : str[1]=='o' ? 8 : str[1]=='b' ? 2 : 0);
		if (base) {
			str+=2; if (base==16) { *out++='0'; *out++='x'; }
			char *digits=out;
			if (tDigits(&str,&out,base)<1 || *str) abortP("'%.40s' is not a TOML value",text);
			errno=0; uhuge uval=coda_strtoull(digits,0,base);
			if (errno && base!=16) abortP("'%.40s' is out of range",text);
			if (!errno) snprintf(buf,sizeof(buf),"%llu",uval);
			}
		else {
			if (*str=='-' || *str=='+') *out++=*str++;
			bool zero=(*str=='0'),real=0; int nel=tDigits(&str,&out,10);
			if (nel<1 || (zero && nel>1)) abortP("'%.40s' is not a TOML value",text);
			if (*str=='.') {
				*out++=*str++; real=1;
				if (tDigits(&str,&out,10)<1) abortP("'%.40s' is not a TOML value",text);
				}
			if (*str=='e' || *str=='E') {
				*out++=*str++; real=1;
				if (*str=='-' || *str=='+') *out++=*str++;
				if (tDigits(&str,&out,10)<1) abortP("'%.40s' is not a TOML value",text);
				}
			if (*str) abortP("'%.40s' is not a TOML value",text);
			if (real) return tCheck(self,Real_FromString(0,buf));
			}
		made=tCheck(self,Huge2_FromString(buf)); if (!made) return(0);
		if (hasFlag(PLIST_Strict) && !fits64(made)) { freeO(made);
			abortP("Strict: a TOML integer has 64 bits with a sign."); }
		return(made);
		}

	static int tTwo(char *str) { return(cc_is09(str[0]) && cc_is09(str[1]) ? (str[0]-'0')*10+str[1]-'0' : -1); }

	static Obj tDate(Self self,char *text) {
		struct_tm when; cs_blockZero(&when,sizeof(when));
		char *str=text; when.tm_mday=1; when.tm_year=100;
		bool day=(str[2]!=':');
		if (day) {
			int y1=tTwo(str),y2=(y1<0 ? -1 : tTwo(str+2));
			if (y2<0 || str[4]!='-' || tTwo(str+5)<0 || str[7]!='-' || tTwo(str+8)<0)
				abortP("'%.40s' is not a TOML value",text);
			when.tm_year=y1*100+y2-1900; when.tm_mon=tTwo(str+5)-1; when.tm_mday=tTwo(str+8);
			str+=10;
			if (!*str) str=0;
			ei (*str=='T' || *str=='t' || *str==32) ++str;
			else abortP("'%.40s' is not a TOML value",text);
			}
		if (str) {
			if (tTwo(str)<0 || str[2]!=':' || tTwo(str+3)<0) abortP("'%.40s' is not a TOML value",text);
			when.tm_hour=tTwo(str); when.tm_min=tTwo(str+3); str+=5;
			if (*str==':') {
				if (tTwo(str+1)<0) abortP("'%.40s' is not a TOML value",text);
				when.tm_sec=tTwo(str+1); str+=3;
				if (*str=='.') { ++str; if (!cc_is09(*str)) abortP("'%.40s' is not a TOML value",text);
					while(cc_is09(*str)) ++str; }
				}
			ei (hasFlag(PLIST_Strict)) abortP("Strict: '%.40s' has no seconds",text);
			}
		if (!Gmtime_check(&when)) return tCheck(self,0);
		if (!str || !*str) return Char_Value(text);

		int shift=0;
		if (!day) abortP("'%.40s' is not a TOML value",text);
		if (*str=='Z' || *str=='z') ++str;
		ei ((*str=='-' || *str=='+') && tTwo(str+1)>=0 && str[3]==':' && tTwo(str+4)>=0) {
			int hh=tTwo(str+1),mm=tTwo(str+4);
			if (hh>23 || mm>59) abortP("bad time zone in '%.40s'",text);
			shift=(hh*60+mm)*(*str=='-' ? 1 : -1); str+=6;
			}
		if (*str) abortP("'%.40s' is not a TOML value",text);

		int mins=when.tm_hour*60+when.tm_min+shift;
		if (mins<0) {
			mins+=24*60;
			if (--when.tm_mday<1) {
				if (--when.tm_mon<0) { when.tm_mon=11; --when.tm_year; }
				for(when.tm_mday=31;!Gmtime_check(&when);--when.tm_mday) ;
				OErrorSet(0);
				}
			}
		ei (mins>=24*60) {
			mins-=24*60; ++when.tm_mday;
			if (!Gmtime_check(&when)) {
				OErrorSet(0); when.tm_mday=1;
				if (++when.tm_mon>11) { when.tm_mon=0; ++when.tm_year; }
				}
			}
		when.tm_hour=mins/60; when.tm_min=mins%60;
		if (when.tm_year<-1900 || when.tm_year>9999-1900) abortP("'%.40s' is out of range in UTC",text);
		return DateString_FromGmtime(&when);
		}

	static Obj tWord(Self self) {
		char text[1024]; int j=0;
		while(1) {
			int cc=_ a[_ pos];
			if (cc==32 && j==10 && text[4]=='-' && text[7]=='-' && tTwo(_ a+_ pos+1)>=0);
			ei (!cc || cc==32 || cc_inString(cc,"\t\n,]}#=")) break;
			if (j>=1000) abortP("a value is more than 1000 characters long");
			text[j++]=cc; ++_ pos;
			}
		text[j]=0; if (!j) abortP("expected a value");
		if (cs_exact(text,"true"))  return Bool_Value(1);
		if (cs_exact(text,"false")) return Bool_Value(0);
		char *str=text+(*text=='-' || *text=='+');
		if (cs_exact(str,"inf")) return Real_Value(*text=='-' ? -INFINITY : INFINITY);
		if (cs_exact(str,"nan")) return Real_Value(NAN);
		if (tTwo(text)>=0 && (text[2]==':' || (tTwo(text+2)>=0 && text[4]=='-'))) return tDate(self,text);
		return tNumber(self,text);
		}

	static Array tKeys(Self self) {
		cleanO Array keys=newO(Array);
		while(1) {
			tBlanks(self);
			int cc=_ a[_ pos]; Obj key=0;
			if (cc=='\"' || cc=='\'') { key=tQuotes(self,1); if (!key) return(0); }
			else {
				int from=_ pos; while(isBare(_ a[_ pos])) ++_ pos;
				if (_ pos==from) abortP("expected a key");
				if ((huge)(_ pos-from)+8>Memory_alocO_max()) abortP("a key is too large");
				key=newOC(Char,_ pos-from+1); cs_blockCopy(key,_ a+from,_ pos-from);
				}
			Array_take(keys,key);
			if (Array_count(keys)>TOML_MAX_LEVEL) abortP("too many levels(%d)",Array_count(keys));
			tBlanks(self);
			if (_ a[_ pos]!='.') return keepO(keys);
			++_ pos;
			}
		}

	static Obj tLoadValue(Self self,int level) ;

	static pointer tKeyValue(Self self,Dictionary dict,int level) {
		cleanO Array keys=tKeys(self); if (!keys) return(0);
		if (_ a[_ pos]!='=') abortP("expected '=' after the key");
		++_ pos;
		int nel=Array_count(keys);
		for(int j=0;j<nel-1;++j) {
			char *key=Array_sub(keys,j); Obj sub=Dict_sub(dict,key);
			if (!sub) {
				if (!tCount(self,level+1)) return(0);
				sub=newO(Dictionary); Dict_take(dict,key,sub); tSetMade(self,sub,Made_Dotted);
				}
			ei (!isa_(sub,Dictionary) || tGetMade(self,sub)!=Made_Dotted)
				abortP("'%.40s' is already defined",key);
			dict=sub; ++level;
			}
		char *key=Array_sub(keys,nel-1);
		if (Dict_sub(dict,key)) abortP("'%.40s' is already defined",key);
		tBlanks(self);
		Obj obj=tLoadValue(self,level+1); if (!obj) return(0);
		Dict_take(dict,key,obj);
		return(self);
		}

	static Obj tInline(Self self,int level) {
		cleanO Dictionary dict=newO(Dictionary);
		bool old=hasFlag(PLIST_Strict); int nel=0;
		++_ pos;
		while(1) {
			if (old) tBlanks(self); else tSkip(self);
			if (_ a[_ pos]=='}' && !(old && nel)) break;
			if (!tKeyValue(self,dict,level)) return(0);
			if (old) tBlanks(self); else tSkip(self);
			++nel;
			if (_ a[_ pos]=='}') break;
			if (_ a[_ pos]!=',') abortP("expected ',' or '}'");
			++_ pos;
			}
		++_ pos;
		if (Dictionary_count(dict)==1 && !old) {
			Keyword key=Dictionary_scan(dict);
			if (cs_exact("CF$UID", key->word) && isa_(key->item,Huge))
				return HugeUID_Value(*(Huge)key->item);
			if (cs_exact("CF$Null",key->word) && isa_(key->item,Bool) && *(Bool)key->item)
				return JsonNull_Value();
			Obj obj=cfDateData(key); if (obj) return(obj);
			}
		tSetMade(self,dict,Made_Inline);
		return keepO(dict);
		}

	static Obj tArray(Self self,int level) {
		cleanO Array array=newO(Array);
		++_ pos;
		while(1) {
			tSkip(self);
			if (_ a[_ pos]==']') break;
			Obj obj=tLoadValue(self,level+1); if (!obj) return(0);
			if (isa_JsonNull(obj)) { Array_add(array,0); freeO(obj); }
			  else Array_take(array,obj);
			tSkip(self);
			if (_ a[_ pos]==']') break;
			if (_ a[_ pos]!=',') abortP("expected ',' or ']'");
			++_ pos;
			}
		++_ pos;
		return keepO(array);
		}

	static Obj tLoadValue(Self self,int level) {
		if (!tCount(self,level)) return(0);
		int cc=_ a[_ pos];
		if (cc=='\"' || cc=='\'') return tQuotes(self,0);
		if (cc=='[') return tArray(self,level);
		if (cc=='{') return tInline(self,level);
		return tWord(self);
		}

	static pointer tLoadHeader(Self self,Dictionary dict) {
		bool tables=(_ a[_ pos+1]=='['); int level=1;
		_ pos+=(tables ? 2 : 1);
		cleanO Array keys=tKeys(self); if (!keys) return(0);
		if (_ a[_ pos]!=']' || (tables && _ a[_ pos+1]!=']'))
			abortP("expected '%s' after the key",(tables ? "]]" : "]"));
		_ pos+=(tables ? 2 : 1);

		int nel=Array_count(keys);
		for(int j=0;j<nel;++j) {
			char *key=Array_sub(keys,j); Obj sub=Dict_sub(dict,key); bool last=(j==nel-1);
			++level;
			if (last && tables) {
				if (!sub) {
					if (!tCount(self,level)) return(0);
					sub=newO(Array); Dict_take(dict,key,sub); tSetMade(self,sub,Made_Tables);
					}
				ei (!isa_(sub,Array) || tGetMade(self,sub)!=Made_Tables)
					abortP("'%.40s' is already defined",key);
				if (!tCount(self,++level)) return(0);
				dict=newO(Dictionary); Array_take((Array)sub,dict); tSetMade(self,dict,Made_Header);
				break;
				}
			if (!sub) {
				if (!tCount(self,level)) return(0);
				sub=newO(Dictionary); Dict_take(dict,key,sub);
				if (last) tSetMade(self,sub,Made_Header);
				}
			ei (last) {
				if (!isa_(sub,Dictionary) || tGetMade(self,sub)) abortP("'%.40s' is already defined",key);
				tSetMade(self,sub,Made_Header);
				}
			ei (isa_(sub,Array) && tGetMade(self,sub)==Made_Tables) {
				sub=Array_sub((Array)sub,Array_count((Array)sub)-1); ++level;
				}
			ei (!isa_(sub,Dictionary) || tGetMade(self,sub)==Made_Inline)
				abortP("'%.40s' is already defined",key);
			dict=sub;
			}
		_ table=dict; _ level=level;
		return(self);
		}

Obj Toml_FromBlock(int count,pointer block,uhuge flags) {
	if (!block || count<0) OAbort("Null data!");
	if ((flags&~PLIST_KNOWN) || (PList_formats(flags) && !(flags&PLIST_Toml)))
		OAbort("bad flags 0x%llx for TOML.",flags);

	char *text=block;
	if (count>=3 && 0==cs_blockCmp(text,BOMx3,3)) { text+=3; count-=3; }
	while(count>0 && !text[count-1]) --count;

	cleanC Char copy=allocC((size_t)count+1);
	int nel=0;
	for(int j=0;j<count;++j) {
		int cc=(uchar)text[j];
		if (cc=='\r' && j+1<count && text[j+1]=='\n') continue;
		if ((cc<0x20 && cc!='\n' && cc!='\t') || cc==0x7F)
			OAbort("control character 0x%02x in the TOML text (offset %d).",cc,j);
		copy[nel++]=cc;
		}
	if (uc_faults(copy))     OAbort("Non-UTF8 TOML text.");

	Self self=alocS(sizeat(Self));
		_ flags=flags;
		_ a=copy;
		_ room=(size_t)nel+16;
	cleanC Char string=allocC(_ room);     _ b=string;
	cleanO Dictionary made=newO(Dictionary); _ made=made;
	cleanO Dictionary top=newO(Dictionary);
		_ table=top; _ level=1;

	while(1) {
		tSkip(self); if (!_ a[_ pos]) break;
		if (_ a[_ pos]=='[') { if (!tLoadHeader(self,top)) return(0); }
		  else               { if (!tKeyValue(self,_ table,_ level)) return(0); }
		if (!tSkip(self) && _ a[_ pos]) abortP("unexpected text '%.20s' at the end of the line",_ a+_ pos);
		}
	PList_set_lastLoadType(PLIST_Toml);
	return keepO(top);
	}

Obj Toml_Load(char *file,uhuge flags) { return CodaP_Loader(file,flags,Toml_FromBlock); }

	#include <math.h>
	#include <errno.h>

	#define YAML_MAX_NODES (1<<20)
	#define YAML_MAX_TEXT  (1<<28)
	#define YAML_MAX_LEVEL 100

static bool yamlWord(char *str) {
	static char *words[]={"y","n","yes","no","on","off","true","false","null","nan","inf","infinity",0};
	for(int j=0;words[j];++j) if (cs_exactCap(words[j],str)) return(1);
	return(0);
	}

	#define YAML_TAG_MAX 255

	static char *yamlTags[]={"","str","int","float","bool","null","binary","timestamp","map","seq",0};

static bool yamlTagOk(char *str) {
	int len=strnlen(str,YAML_TAG_MAX+1),from=1;
	if (len<2 || len>YAML_TAG_MAX || *str!='!') return(0);
	bool angle=(str[1]=='<');
	if (angle) {
		if (cs_prefix("!<!",str) || cs_prefix("!<tag:yaml.org,2002:",str)) return(0);
		from=2; if (str[--len]!='>') return(0);
		}
	ei (str[1]=='!') {
		from=2;
		for(int tag=1;yamlTags[tag];++tag) if (cs_exact(str+2,yamlTags[tag])) return(0);
		}
	for(int j=from;j<len;++j) {
		int cc=(uchar)str[j];
		if (cc=='%') {
			for(int k=1;k<=2;++k) if (j+k>=len || !cc_inString(cc_toLow(str[j+k]),"0123456789abcdef"))
				return(0);
			}
		ei (cc>=0x80 || !(cc_isAlpha(cc) || cc_is09(cc) || cc_inString(cc,"-_#;/?:@&=+$.~*'()") ||
			(angle && cc_inString(cc,",[]!")))) return(0);
		}
	return(len>from);
	}

	#define BLEN 4096
	typedef struct YAMLOUT_ {
		int  iLevel,used;
		bool failed;
		huge nodes;
		uhuge flags;
		oPrintf oprintf;
		Obj stream;
		char b[BLEN+16];
		} *YAMLOUT;
	#undef  Self
	#define Self YAMLOUT

	static void yFlush(Self self) {
		_ b[_ used]=0;
		if (_ used && _ oprintf(_ stream,"%s",_ b)<0) _ failed=1;
		_ used=0;
		}

	static void yPutc(Self self,int cc) {
		if (_ used>=BLEN) yFlush(self);
		_ b[_ used++]=cc;
		}

	static void yPuts(Self self,const char *str) { while(*str) yPutc(self,*str++); }

	static void yIndent(Self self,int col) { while(col-->0) yPutc(self,32); }

	static int yEscape(const char *string,int *code) {
		const uchar *str=(const uchar *)string;
		int cc=(*str);
		if (cc<0x20 || cc==0x7F)       { *code=cc; return(1); }
		if (cc==0xC2 && str[1]<0xA0)   { *code=str[1]; return(2); }
		if (cc==0xE2 && str[1]==0x80 && (str[2]==0xA8 || str[2]==0xA9)) { *code=0x2000|(str[2]&0x3F);
			return(3); }
		if (cc==0xEF && str[1]==0xBB && str[2]==0xBF) { *code=0xFEFF; return(3); }
		if (cc==0xEF && str[1]==0xBF && str[2]>=0xBE) { *code=0xFFC0|(str[2]&0x3F); return(3); }
		return(0);
		}

	static void yQuoted(Self self,const char *str) {
		yPutc(self,'\"');
		while(*str) {
			int cc=(*str),code=0,len=yEscape(str,&code);
			if (!len) {
				if (cc=='\\' || cc=='\"') yPutc(self,'\\');
				yPutc(self,cc); ++str; continue;
				}
			char temp[16];
			if (code=='\n')     cs_copy(temp,"\\n");
			ei (code=='\t')     cs_copy(temp,"\\t");
			ei (code=='\r')     cs_copy(temp,"\\r");
			ei (code<0x100)     snprintf(temp,sizeof(temp),"\\x%02X",code);
			else                snprintf(temp,sizeof(temp),"\\u%04X",code);
			yPuts(self,temp); str+=len;
			}
		yPutc(self,'\"');
		}

	static bool yPlainOk(char *str) {
		int cc=(*str),code;
		if (!(cc_isAlpha(cc) || cc=='_' || cc=='/' || (cc&0x80))) return(0);
		if (yamlWord(str)) return(0);
		if ((cc=='e' || cc=='E') && cc_is09(str[1])) return(0);
		for(int j=0;str[j];++j) {
			cc=str[j];
			if (yEscape(str+j,&code)) return(0);
			if (cc_inString(cc,"#\"'`{}[]\\")) return(0);
			if (cc==':' && (!str[j+1] || str[j+1]==32)) return(0);
			if (cc==32 && !str[j+1]) return(0);
			}
		return(1);
		}

	static bool yBlockOk(char *str) {
		int code,last=0;
		if (*str==32 || *str=='\t' || *str=='\n') return(0);
		bool lines=0;
		for(int j=0;str[j];++j) {
			int cc=str[j];
			if (cc=='\n') { lines=1; continue; }
			if (cc!='\t' && yEscape(str+j,&code)) return(0);
			last=cc;
			}
		return(lines && last!=32 && last!='\t');
		}

	static void yBlock(Self self,char *str,int col) {
		int len=cs_length(str);
		yPuts(self,"|");
		if (str[len-1]!='\n') yPuts(self,"-");
		ei (str[len-2]=='\n') yPuts(self,"+");
		bool start=1; yPutc(self,'\n');
		for(;*str;++str) {
			if (start && *str!='\n') yIndent(self,col);
			start=(*str=='\n');
			yPutc(self,*str);
			}
		if (!start) yPutc(self,'\n');
		}

	static pointer yString(Self self,char *str) {
		if (uc_faults(str)) OAbort("Non-UTF8 string(%.200s)",str);
		if (yPlainOk(str)) yPuts(self,str);
		  else             yQuoted(self,str);
		return(self);
		}

	static void yReal(Self self,double rval) {
		if (isnan(rval)) { yPuts(self,".nan"); return; }
		if (isinf(rval)) { yPuts(self,(rval<0 ? "-.inf" : ".inf")); return; }
		char buf[64];
		for(int j=15;j<=17;++j) {
			coda_snprintf(buf,sizeof(buf),"%.*g",j,rval);
			if (coda_strtod(buf,0)==rval) break;
			}
		bool dot=cc_inString('.',buf);
		for(char *cp=buf;*cp;++cp) {
			if (*cp=='e' && !dot) { yPuts(self,".0"); dot=1; }
			yPutc(self,*cp);
			}
		if (!dot) yPuts(self,".0");
		}

	static void yData(Self self,char *str,int col) {
		int chunk=PList_chunk(_ flags);
		if (chunk && (chunk<4 || chunk>4095)) chunk=72;
		yPuts(self,"!!binary ");
		if (!chunk || !*str) { yPutc(self,'\"'); yPuts(self,str); yPuts(self,"\"\n"); return; }
		yPutc(self,'|');
		for(int j=0;str[j];++j) {
			if (j%chunk==0) { yPutc(self,'\n'); yIndent(self,col); }
			yPutc(self,str[j]);
			}
		yPutc(self,'\n');
		}

	static pointer yLeaf(Self self,Obj obj,int col) {
		if (isa_JsonNull(obj)) yPuts(self,"null");
		ei (isa_(obj,HugeUID)) {
			if (hasFlag(PLIST_Strict)) OAbort("Strict: <uid> is not supported in YAML.");
			char buf[64]; snprintf(buf,sizeof(buf),"{CF$UID: %lld}",*(HugeUID)obj);
			yPuts(self,buf);
			}
		ei (isa_(obj,DateString)) {
			if (!DateString_toGmtime(obj)) return(0);
			yPuts(self,obj);
			}
		ei (isa_(obj,Char)) {
			if (yBlockOk(obj)) {
				if (uc_faults(obj)) OAbort("Non-UTF8 string(%.200s)",(char *)obj);
				yBlock(self,obj,col);
				return(self);
				}
			if (!yString(self,obj)) return(0);
			}
		ei (isa_(obj,Real)) yReal(self,*(Real)obj);
		ei (isa_(obj,Bool) || isa_(obj,Huge) || isa_(obj,Data)) {
			cleanO Char aa=obj_(ToString,obj); if (!aa) return(0);
			if (isa_(obj,Data)) { yData(self,aa,col); return(self); }
			yPuts(self,aa);
			}
		else OAbort("class[%s] is not a supported YAML leaf type.",kindO(obj));
		yPutc(self,'\n');
		return(self);
		}

	static pointer yItem(Self self,Obj obj,int col,bool afterKey) ;

	static pointer yArray(Self self,Array array,int col) {
		int nel=Array_get_count(array);
		for(int j=0;j<nel;++j) {
			if (j) yIndent(self,col);
			yPuts(self,"- ");
			if (!yItem(self,Array_subInt(array,j),col+2,0)) return(0);
			}
		return(self);
		}

	static pointer yDict(Self self,Dictionary dict,int col) {
		int nel=Dictionary_count(dict);
		cleanC Pointer vector=Dictionary_AllKeysC(dict);
		if (hasFlag(PLIST_SortKeys)) pointer_sort2(vector,nel,strcmp);
		for(int j=0;j<nel;++j) {
			char *key=vector[j];
			Obj obj=Dictionary_keywordFromWord(key)->item;
			if (j) yIndent(self,col);
			bool longkey=(strlen(key)>250);
			if (longkey) yPuts(self,"? ");
			if (!yString(self,key)) return(0);
			if (longkey) { yPutc(self,'\n'); yIndent(self,col); }
			yPutc(self,':');
			if (!yItem(self,obj,col+2,1)) return(0);
			}
		return(self);
		}

	static pointer yItem(Self self,Obj obj,int col,bool afterKey) {
		if (++_ iLevel>YAML_MAX_LEVEL) OAbort("too many levels(%d). Circular?",_ iLevel);
		if (++_ nodes>YAML_MAX_NODES)
			OAbort("more than %d nodes; shared containers expanding?",(int)YAML_MAX_NODES);
		if (_ failed) return FileMem_streamError(_ stream,_ flags);

		if (obj && isa_(obj,Keyword)) {
			char *word=((Keyword)obj)->word; obj=((Keyword)obj)->item;
			if (!yamlTagOk(word)) OAbort("Keyword '%.80s' is not a custom YAML tag, such as !name.",word);
			if (obj && isa_(obj,Keyword))
				OAbort("Keyword '%.80s' holds a Keyword, and a YAML value has only one tag.",word);
			if (afterKey) yPutc(self,32);
			yPuts(self,word); afterKey=1;
			if (obj && isa_(obj,Data)) {
				if (hasFlag(PLIST_Strict))
					OAbort("Strict: Keyword '%.80s' holds a Data, and a YAML value has only one tag.",word);
				cleanO Char aa=obj_(ToString,obj); if (!aa) return(0);
				yPuts(self," {CF$Data: \""); yPuts(self,aa); yPuts(self,"\"}\n");
				--_ iLevel;
				return(self);
				}
			}

		bool isdict=isa_(obj,Dictionary),isarray=isa_(obj,Array);
		if (isarray && Array_isaSet(obj) && hasFlag(PLIST_Strict))
			OAbort("Strict: <Set> not allowed in YAML as a sequence.");

		int nel=(isdict ? Dictionary_count((Dictionary)obj) : isarray ? Array_get_count(obj) : 0);
		if (nel) {
			if (afterKey) { yPutc(self,'\n'); yIndent(self,col); }
			if (!(isdict ? yDict(self,obj,col) : yArray(self,obj,col))) return(0);
			}
		else {
			if (afterKey) yPutc(self,32);
			if (isdict)  yPuts(self,"{}\n");
			ei (isarray) yPuts(self,"[]\n");
			else { if (!yLeaf(self,obj,(col ? col : 2))) return(0); }
			}
		--_ iLevel;
		return(self);
		}

Obj Yaml_toStream(Obj stream,Obj container,uhuge flags) {
	if (!stream)    OAbort("Void stream?");
	if (!container) OAbort("Void container?");

	if (PList_knownFmtBad(flags,PLIST_Yaml)) OAbort("bad flags 0x%llx for YAML.",flags);

	oPrintf oprintf=(pointer)FILE_printf;
	if (hasFlag2(PLIST_ObjectStream)) {
		oprintf=OResponds(stream,oPrintf);
		if (!oprintf) OAbort("stream does not respond to: %s",sig_oPrintf);
		}
	Self self=alocS(sizeat(Self));
		_ flags=flags;
		_ oprintf=oprintf;
		_ stream=stream;

	bool all=hasFlag2(YAML_AllDocs);
	if (all && !isa_(container,Array))
		OAbort("YAML_AllDocs saves an Array of documents, not a %s.",kindO(container));
	if (all && Array_isaSet(container) && hasFlag(PLIST_Strict))
		OAbort("Strict: <Set> not allowed in YAML as a sequence.");
	int nel=(all ? Array_get_count(container) : 1);
	for(int j=0;j<nel;++j) {
		yPuts(self,"---\n");
		if (!yItem(self,(all ? Array_sub(container,j) : container),0,0)) return(0);
		}
	yFlush(self);
	if (_ failed) return FileMem_streamError(_ stream,_ flags);
	return(container);
	}

	#undef BLEN

Obj Yaml_save(char *file,Obj cntr,uhuge flags) { return CodaP_saver(file,cntr,flags,Yaml_toStream); }

enum { Tag_None=0, Tag_Str, Tag_Int, Tag_Float, Tag_Bool, Tag_Null, Tag_Binary, Tag_Date, Tag_Map, Tag_Seq };

	enum { Node_Compact=1, Node_SeqOk=2, Node_Key=4 };

	typedef struct YAMLPROP_ { int tag; Char word; char anchor[128]; } YamlProp;
	static void YamlProp_clean(YamlProp *prop) { freeO(prop->word); prop->word=0; }
	#define cleanProp __attribute__((cleanup(YamlProp_clean))) YamlProp

	typedef struct YAMLIN_ {
		char *a;
		char *b;
		size_t used,room;
		int  pos,bol,lno,iLevel;
		int  margin;
		bool tabbed;
		huge nodes,text;
		uhuge flags;
		Dictionary anchors;
		Dictionary tags;
		} *YAMLIN;
	#undef  Self
	#define Self YAMLIN

	static pointer yamlAbort(Self self,Char msg) {
		Error_F("YAML line %d: %s",_ lno+1,msg);
		freeO(msg);
		return(0);
		}

	#undef  abortP
	#define abortP(...) return(yamlAbort(self,Char_F(__VA_ARGS__)))

	static Obj yCheck(Self self,Obj obj) {
		if (!obj) abortP("%s",(OError() ? OError() : "bad value"));
		return(obj);
		}

	static inline bool isBlank(int cc) { return(cc==32 || cc=='\t'); }
	static inline bool isEnd(int cc)   { return(cc==0 || cc=='\n'); }
	static inline bool isGap(int cc)   { return(isBlank(cc) || isEnd(cc)); }
	static inline bool isFlow(int cc)  { return(cc==',' || cc=='[' || cc==']' || cc=='{' || cc=='}'); }

	static void yLine(Self self) { ++_ pos; ++_ lno; _ bol=_ pos; _ tabbed=0; }
	static int  yCol(Self self)  { return(_ pos - _ bol); }

	static bool yMark(Self self,int pos,char *mark) {
		return(0==strncmp(_ a+pos,mark,3) && isGap(_ a[pos+3]));
		}
	static bool yEnd(Self self) {
		if (!_ a[_ pos]) return(1);
		return(_ pos==_ bol && (yMark(self,_ pos,"---") || yMark(self,_ pos,"...")));
		}

	static void yBlanks(Self self) { while(isBlank(_ a[_ pos])) ++_ pos; }

	static void ySkip(Self self) {
		bool lead=(_ pos==_ bol);
		while(1) {
			int cc=_ a[_ pos];
			if (cc==32) ++_ pos;
			ei (cc=='\t') { if (lead) _ tabbed=1; ++_ pos; }
			ei (cc=='\n') { yLine(self); lead=1; }
			ei (cc=='#' && (_ pos==0 || isGap(_ a[_ pos-1]))) { while(!isEnd(_ a[_ pos])) ++_ pos; }
			else return;
			}
		}

	static bool yRestOk(Self self) {
		int start=_ pos; yBlanks(self);
		if (_ a[_ pos]=='#' && _ pos>start) while(!isEnd(_ a[_ pos])) ++_ pos;
		return(isEnd(_ a[_ pos]));
		}

	static int ySpaces(Self self) {
		int spaces=0; while(_ a[_ bol+spaces]==32) ++spaces;
		return(spaces);
		}

	static pointer yInside(Self self,bool closing) {
		if (ySpaces(self)>_ margin || (closing && !hasFlag(PLIST_Strict))) return(self);
		abortP("a line inside [ ], { } or quotes needs more than %d spaces before it",_ margin);
		}

	static pointer yFlowSkip(Self self) {
		int line=_ lno; ySkip(self);
		int cc=_ a[_ pos];
		return(_ lno==line || yEnd(self) ? self : yInside(self,cc==']' || cc=='}'));
		}

	static void yPut(Self self,int cc)  { if (_ used+1<_ room) _ b[_ used++]=cc; }
	static void yPutn(Self self,int cc,int count) { while(count-->0) yPut(self,cc); }

	static bool yPlainStart(Self self,bool flow) {
		int cc=_ a[_ pos],c2=(cc ? _ a[_ pos+1] : 0);
		if (cc=='-' || cc=='?' || cc==':') return(!isGap(c2) && !(flow && isFlow(c2)));
		return(!isGap(cc) && !cc_inString(cc,",[]{}#&*!|>'\"%@`"));
		}

	static void yPlain(Self self,int parent,bool flow,bool oneline) {
		_ used=0;
		while(1) {
			int p,end=_ pos;
			for(p=_ pos;!isEnd(_ a[p]);++p) {
				int cc=_ a[p],c2=_ a[p+1];
				if (isBlank(cc)) continue;
				if (cc==':' && (isGap(c2) || (flow && isFlow(c2)))) break;
				if (cc=='#' && p>_ pos && isBlank(_ a[p-1])) break;
				if (flow && isFlow(cc)) break;
				end=p+1;
				}
			for(int j=_ pos;j<end;++j) yPut(self,_ a[j]);
			_ pos=end;
			if (oneline || !isEnd(_ a[p])) return;

			struct YAMLIN_ save=(*self);
			int breaks=0,indent=0;
			while(1) {
				yBlanks(self);
				if (_ a[_ pos]!='\n') break;
				yLine(self); ++breaks;
				for(indent=0;_ a[_ pos+indent]==32;++indent) ;
				}
			int cc=_ a[_ pos],c2=(cc ? _ a[_ pos+1] : 0);
			if (yEnd(self) || indent<=(flow ? _ margin : parent) || cc=='#' || (flow && isFlow(cc)) ||
				(cc==':' && (isGap(c2) || (flow && isFlow(c2))))) { *self=save; return; }
			if (breaks==1) yPut(self,32); else yPutn(self,'\n',breaks-1);
			}
		}

	static pointer yQuotedLine(Self self,int quote) {
		int cc=_ a[_ pos];
		return(!cc || cc=='\n' ? self : yInside(self,cc==quote && (quote=='\"' || _ a[_ pos+1]!=quote)));
		}

	static pointer yFold(Self self,size_t keep,int quote) {
		int breaks=0;
		while(_ used>keep && isBlank(_ b[_ used-1])) --_ used;
		while(_ a[_ pos]=='\n') {
			yLine(self); ++breaks;
			if (_ a[_ pos] && yEnd(self)) abortP("document marker inside a quoted string");
			yBlanks(self);
			}
		if (breaks==1) yPut(self,32); else yPutn(self,'\n',breaks-1);
		return yQuotedLine(self,quote);
		}

	static int yHex(Self self,int digits) {
		int code=0;
		for(int j=0;j<digits;++j) {
			int cc=cc_toLow(_ a[_ pos]);
			if (!(cc_is09(cc) || (cc>='a' && cc<='f'))) return(-1);
			if (code>UTF8max) return(-1);
			code=code*16+(cc_is09(cc) ? cc-'0' : cc-'a'+10); ++_ pos;
			}
		return(code);
		}

	static pointer yEscaped(Self self) {
		static char from[]="0abtnvfre \"/\\N_LP\t";
		static int  into[]={0,7,8,9,10,11,12,13,27,32,'\"','/','\\',0x85,0xA0,0x2028,0x2029,9};
		int cc=_ a[++_ pos]; if (!cc) abortP("no closing quote");
		if (cc=='\n') {
			yLine(self); yBlanks(self);
			while(_ a[_ pos]=='\n') { yLine(self); yBlanks(self); yPut(self,'\n'); }
			return yQuotedLine(self,'\"');
			}
		++_ pos;
		int code,digits=(cc=='x' ? 2 : cc=='u' ? 4 : cc=='U' ? 8 : 0);
		if (digits) {
			code=yHex(self,digits); if (code<0 || code>UTF8max) abortP("bad \\%c escape in a string",cc);
			if ((code&~0x3FF)==0xD800 && _ a[_ pos]=='\\' && _ a[_ pos+1]=='u') {
				int back=_ pos; _ pos+=2;
				int low=yHex(self,4);
				if ((low&~0x3FF)==0xDC00) code=((code&0x3FF)<<10 | (low&0x3FF))+0x10000;
				  else _ pos=back;
				}
			if (code>=0xD800 && code<=0xDFFF) {
				if (hasFlag(PLIST_Strict)) abortP("unpaired surrogate \\u%04X in a string",code);
				code=0xFFFD;
				}
			}
		else {
			int ix=cc_pos(cc,from); if (ix==EOF) abortP("bad escape \\%c in a string",cc);
			code=into[ix];
			}
		if (!code) abortP("escaped NUL in a string: a C string cannot hold it.");
		char temp[8]; char *end=uc_encode(temp,code,0);
		for(char *cp=temp;cp<end;++cp) yPut(self,*cp);
		return(self);
		}

	static pointer yQuotes(Self self) {
		int quote=_ a[_ pos++]; size_t keep=0;
		_ used=0;
		while(1) {
			int cc=_ a[_ pos]; if (!cc) abortP("no closing quote");
			if (cc==quote) {
				++_ pos;
				if (quote!='\'' || _ a[_ pos]!='\'') return(self);
				yPut(self,cc); ++_ pos;
				}
			ei (cc=='\n') { if (!yFold(self,keep,quote)) return(0); keep=_ used; }
			ei (cc=='\\' && quote=='\"') { if (!yEscaped(self)) return(0); keep=_ used; }
			else { yPut(self,cc); ++_ pos; }
			}
		}

	static pointer yBlockText(Self self,int parent) {
		bool folded=(_ a[_ pos++]=='>');
		int chomp=0,indent=0;
		_ used=0;
		while(1) {
			int cc=_ a[_ pos];
			if (!chomp && (cc=='+' || cc=='-')) chomp=cc;
			ei (!indent && cc>='1' && cc<='9') indent=cc-'0'+(parent>0 ? parent : 0);
			else break;
			++_ pos;
			}
		if (!yRestOk(self)) abortP("text after the block scalar indicator");
		if (_ a[_ pos]) yLine(self);

		if (!indent) {
			int p=_ pos,blank=0;
			while(1) {
				int from=p; while(_ a[p]==32) ++p;
				indent=p-from;
				if (!indent && (yMark(self,p,"---") || yMark(self,p,"..."))) { indent=-1; break; }
				if (!isEnd(_ a[p])) break;
				if (indent>blank) blank=indent;
				if (!_ a[p++]) { indent=-1; break; }
				}
			if (indent<=parent) indent=(blank>parent ? blank : parent+1);
			ei (blank>indent) abortP("a blank line is indented more than the block scalar");
			}

		int breaks=0; bool any=0,prevflat=0;
		while(_ a[_ pos] && !yEnd(self)) {
			int spaces=0; while(spaces<indent && _ a[_ pos+spaces]==32) ++spaces;
			int cc=_ a[_ pos+spaces];
			if (cc=='\n') { _ pos+=spaces; yLine(self); ++breaks; continue; }
			if (!cc) { _ pos+=spaces; if (spaces && !any) ++breaks; break; }
			if (spaces<indent) {
				if (cc=='\t') abortP("a tab cannot be used to indent");
				break;
				}
			_ pos+=spaces;
			bool flat=!isBlank(cc);
			if (!any)  yPutn(self,'\n',breaks);
			ei (!folded || !prevflat || !flat) yPutn(self,'\n',breaks+1);
			ei (breaks) yPutn(self,'\n',breaks);
			else yPut(self,32);
			while(!isEnd(_ a[_ pos])) yPut(self,_ a[_ pos++]);
			any=1; prevflat=flat; breaks=0;
			if (_ a[_ pos]) yLine(self);
			}
		if (any && chomp!='-') yPut(self,'\n');
		if (chomp=='+') yPutn(self,'\n',breaks);
		return(self);
		}

	static bool yWordOk(char *str,char *low) {
		if (cs_exact(str,low)) return(1);
		if (str[0]!=cc_toCap(low[0])) return(0);
		if (cs_exact(str+1,low+1)) return(1);
		int j; for(j=0;low[j];++j) if (str[j]!=cc_toCap(low[j])) return(0);
		return(!str[j]);
		}
	static bool yNullOk(char *str) { return(!*str || cs_exact(str,"~") || yWordOk(str,"null")); }

	static int yIntOk(char *str) {
		int j,base=10;
		if (str[0]=='0' && (str[1]=='x' || str[1]=='o')) {
			base=(str[1]=='x' ? 16 : 8);
			for(j=2;str[j];++j) if (!cc_inString(str[j],(base==16 ? "0123456789abcdefABCDEF" : "01234567")))
				return(0);
			return(j>2 ? base : 0);
			}
		if (*str=='-' || *str=='+') ++str;
		for(j=0;str[j];++j) if (!cc_is09(str[j])) return(0);
		return(j ? base : 0);
		}

	static bool yRealOk(char *str) {
		if (*str=='-' || *str=='+') ++str;
		int digits=0;
		while(cc_is09(*str)) { ++str; ++digits; }
		if (*str=='.') { ++str; while(cc_is09(*str)) { ++str; ++digits; } }
		if (!digits) return(0);
		if (*str=='e' || *str=='E') { ++str;
			if (*str=='-' || *str=='+') ++str;
			if (!cc_is09(*str)) return(0);
			while(cc_is09(*str)) ++str;
			}
		return(*str==0);
		}

	static bool yInfNan(char *str,double *out) {
		if (yWordOk(str+(*str=='.'),"nan") && *str=='.') { *out=NAN; return(1); }
		int neg=(*str=='-');
		if (*str=='-' || *str=='+') ++str;
		if (*str!='.' || !yWordOk(str+1,"inf")) return(0);
		*out=(neg ? -INFINITY : INFINITY); return(1);
		}

	static bool yDateOk(char *str) {
		static char form[]="0000-00-00T00:00:00Z";
		for(int j=0;j<(int)sizeof(form);++j)
			if (form[j]=='0' ? !cc_is09(str[j]) : str[j]!=form[j]) return(0);
		return(1);
		}

	static Obj yText(Self self) {
		if ((huge)_ used+8>Memory_alocO_max())
			abortP("string of %lld bytes is too large, the limit is %lld.",(huge)_ used,Memory_alocO_max()-8);
		return Char_Value(_ b);
		}

	static Obj yScalar(Self self,int tag,bool plain,bool key) {
		char *str=_ b; str[_ used]=0;
		if (key) {
			if (tag!=Tag_None && tag!=Tag_Str) abortP("a key must be a string, not !!%s",yamlTags[tag]);
			return yText(self);
			}
		if (tag==Tag_Str || (tag==Tag_None && !plain)) return yText(self);
		bool any=(tag==Tag_None);

		if ((any || tag==Tag_Null) && yNullOk(str)) return JsonNull_Value();
		if (any || tag==Tag_Bool) {
			if (yWordOk(str,"true"))  return Bool_Value(1);
			if (yWordOk(str,"false")) return Bool_Value(0);
			}
		int base=yIntOk(str);
		if ((base || yRealOk(str)) && _ used>1000 && tag!=Tag_Binary)
			abortP("number is %lld characters long",(huge)_ used);
		if (base && (any || tag==Tag_Int)) {
			if (base==10) return yCheck(self,Huge2_FromString(str));
			errno=0; uhuge uval=coda_strtoull(str+2,0,base);
			if (errno && base==16) return yCheck(self,Huge2_FromString(str));
			if (errno) abortP("Bad Value or Range for <integer>");
			char buf[64]; snprintf(buf,sizeof(buf),"%llu",uval);
			return Huge2_FromString(buf);
			}
		if (any || tag==Tag_Float) {
			double dval;
			if (yInfNan(str,&dval)) return Real_Value(dval);
			if (yRealOk(str)) return yCheck(self,Real_FromString(0,str));
			}
		if (any && yDateOk(str)) {
			Obj date=DateString_FromString(0,str); if (date) return(date);
			OErrorSet(0);
			}
		if (tag==Tag_Date)   return yCheck(self,DateString_FromString(0,str));
		if (tag==Tag_Binary) return yCheck(self,Data_FromString(0,str));
		if (!any) abortP("'%.40s' is not a !!%s",str,yamlTags[tag]);
		return yText(self);
		}

	static pointer yName(Self self,char *name,int size) {
		int j=0; ++_ pos;
		while(!isGap(_ a[_ pos]) && !isFlow(_ a[_ pos])) {
			if (j>=size-1) abortP("anchor name is longer than %d bytes",size-1);
			name[j++]=_ a[_ pos++];
			}
		name[j]=0; if (!j) abortP("anchor without a name");
		return(self);
		}

	static pointer yHandle(Self self,char *name,bool *angle) {
		char handle[YAML_TAG_MAX+1]; cs_copy(handle,name);
		char *end=strchr(handle+1,'!'); if (end) end[1]=0; else handle[1]=0;
		char *rest=name+cs_length(handle),*prefix=Dict_sub(_ tags,handle);
		if (!prefix) {
			if (end && end>handle+1) abortP("tag %s needs a %%TAG line for %s",name,handle);
			return(self);
			}
		if (!*rest) abortP("nothing after %s in a tag",handle);
		char full[2*YAML_TAG_MAX+8];
		*angle=(*prefix!='!');
		int len=snprintf(full,sizeof(full),(*angle ? "!<%s%s>" : "%s%s"),prefix,rest);
		if (len>YAML_TAG_MAX) abortP("tag is longer than %d bytes",YAML_TAG_MAX);
		if (!*angle && strchr(full+1,'!')) abortP("tag %s is not supported",full);
		cs_copy(name,full);
		return(self);
		}

	static pointer yTagLine(Self self) {
		char text[2][YAML_TAG_MAX+1];
		_ pos+=4;
		for(int j=0;j<2;++j) {
			int len=0; yBlanks(self);
			while(!isGap(_ a[_ pos])) {
				if (len>=YAML_TAG_MAX) abortP("%%TAG line is too long");
				text[j][len++]=_ a[_ pos++];
				}
			text[j][len]=0;
			}
		char *handle=text[0],*prefix=text[1]; int len=cs_length(handle);
		bool ok=(*handle=='!' && handle[len-1]=='!' && *prefix && !cc_inString(*prefix,",[]"));
		for(int j=1;j<len-1;++j) if (!(cc_isAlpha(handle[j]) || cc_is09(handle[j]) || handle[j]=='-')) ok=0;
		for(char *cp=prefix;*cp;++cp)
			if (!(cc_isAlpha(*cp) || cc_is09(*cp) || cc_inString(*cp,"%-_#;/?:@&=+$.~*'(),[]!"))) ok=0;
		if (!ok || !yRestOk(self)) abortP("bad %%TAG line");
		if (Dict_sub(_ tags,handle)) abortP("two %%TAG lines for %s",handle);
		cleanO Char value=Char_Value(prefix);
		Dict_set(_ tags,handle,value);
		return(self);
		}

	static pointer yProp(Self self,YamlProp *prop) {
		if (_ a[_ pos]=='&') {
			if (prop->anchor[0]) abortP("two anchors on one value");
			if (!yName(self,prop->anchor,sizeof(prop->anchor))) return(0);
			Dictionary_removeKey(_ anchors,prop->anchor);
			return(self);
			}
		if (prop->tag || prop->word) abortP("two tags on one value");
		char name[YAML_TAG_MAX+1]; int j=0;
		bool angle=(_ a[_ pos+1]=='<');
		while(!isGap(_ a[_ pos]) && (angle || !isFlow(_ a[_ pos]))) {
			if (j>=YAML_TAG_MAX) abortP("tag is longer than %d bytes",YAML_TAG_MAX);
 			name[j++]=_ a[_ pos++];
			if (angle && name[j-1]=='>') break;
			}
		name[j]=0;
		if (cs_exact(name,"!")) { prop->tag=Tag_Str; return(self); }
		if (!angle) { if (!yHandle(self,name,&angle)) return(0); j=cs_length(name); }
		static char longtag[]="!<tag:yaml.org,2002:";
		char brief[YAML_TAG_MAX+1]; cs_copy(brief,name);
		if (angle && name[j-1]=='>') {
			name[j-1]=0;
			if (cs_prefix(longtag,name)) snprintf(brief,sizeof(brief),"!!%s",name+sizeof(longtag)-1);
			ei (cs_prefix("!<!",name))   cs_copy(brief,name+2);
			}
		if (cs_prefix("!!",brief)) for(int tag=1;yamlTags[tag];++tag)
			if (cs_exact(brief+2,yamlTags[tag])) { prop->tag=tag; return(self); }
		if (!yamlTagOk(brief)) abortP("tag %s is not supported",brief);
		prop->word=Char_Value(brief);
		return(self);
		}

	static Obj yAlias(Self self) {
		char name[128]; if (!yName(self,name,sizeof(name))) return(0);
		Obj obj=Dict_sub(_ anchors,name);
		if (!obj) abortP("unknown alias *%s",name);
		return keepO(obj);
		}

	static Obj yFinish(Self self,YamlProp *prop,Obj obj) {
		if (prop->tag==Tag_Map || prop->tag==Tag_Seq || isa_(obj,Dictionary) || isa_(obj,Array)) {
			int want=(isa_(obj,Array) ? Tag_Seq : isa_(obj,Char) || isa_JsonNull(obj) ? Tag_Str : Tag_Map);
			if (prop->tag && prop->tag!=want) abortP("value does not fit its tag !!%s",yamlTags[prop->tag]);
			}
		Obj made=(prop->word ? (Obj)Keyword_Value(prop->word,obj) : keepO(obj));
		if (prop->anchor[0]) Dict_set(_ anchors,prop->anchor,made);
		return(made);
		}

	static pointer yCount(Self self) {
		if (++_ nodes>YAML_MAX_NODES) abortP("more than %d nodes",(int)YAML_MAX_NODES);
		return(self);
		}
	static pointer yKeyCount(Self self,const char *key) {
		_ text+=strlen(key);
		if (_ text>YAML_MAX_TEXT) abortP("more than %d bytes of keys",(int)YAML_MAX_TEXT);
		return(self);
		}

	static Obj yKey(Self self,bool flow,bool *merge) {
		cleanProp prop={0};
		while(_ a[_ pos]=='!' || _ a[_ pos]=='&') {
			if (!yProp(self,&prop)) return(0);
			if (!isGap(_ a[_ pos]) && !(flow && isFlow(_ a[_ pos])))
				abortP("expected a space after a tag or an anchor");
			yBlanks(self);
			}
		int cc=_ a[_ pos]; *merge=0;
		if (prop.word) abortP("a key cannot have the tag %s",prop.word);
		if (cc=='*') {
			cleanO Obj obj=yAlias(self); if (!obj) return(0);
			if (!isa_(obj,Char)) abortP("a key must be a string");
			if (prop.tag || prop.word || prop.anchor[0]) abortP("an alias cannot have a tag or an anchor");
			return keepO(obj);
			}
		if (cc=='[' || cc=='{') abortP("a key must be a string");
		bool plain=0;
		if (cc=='\"' || cc=='\'') { if (!yQuotes(self)) return(0); }
		ei (yPlainStart(self,flow)) { yPlain(self,-1,flow,!flow); plain=1; }
		else abortP("expected a key");
		cleanO Obj key=yScalar(self,prop.tag,plain,1); if (!key) return(0);
		*merge=(plain && !prop.tag && cs_exact(key,"<<") && !hasFlag(PLIST_Strict));
		return yFinish(self,&prop,key);
		}

	static pointer yAdd(Self self,Dictionary dict,Array merges,Obj key,Obj obj,bool merge) {
		if (!merge) {
			if (hasFlag(PLIST_Strict) && Dict_sub(dict,key))
				abortP("Strict: duplicate key '%.40s'",(char *)key);
			if (!yKeyCount(self,key)) return(0);
			Dict_set(dict,key,obj);
			return(self);
			}
		if (isa_(obj,Dictionary)) { Array_add(merges,obj); return(self); }
		int nel=(isa_(obj,Array) ? Array_count((Array)obj) : 0);
		if (!nel) abortP("<< needs a mapping or a list of mappings");
		for(int j=0;j<nel;++j) {
			Obj sub=Array_sub(obj,j);
			if (!yCount(self)) return(0);
			if (!sub || !isa_(sub,Dictionary)) abortP("<< needs a mapping or a list of mappings");
			Array_add(merges,sub);
			}
		return(self);
		}

	static Obj yMapDone(Self self,Dictionary dict,Array merges) {
		for(int j=0;j<Array_count(merges);++j) {
			Dictionary from=Array_sub(merges,j);
			for(Keyword key=Dictionary_scan(from);key;key=Dictionary_next(key)) {
				if (!yCount(self)) return(0);
				if (Dict_sub(dict,key->word)) continue;
				if (!yKeyCount(self,key->word)) return(0);
				Dict_set(dict,key->word,key->item);
				}
			}
		if (Dictionary_count(dict)==1 && !hasFlag(PLIST_Strict)) {
			Keyword key=Dictionary_scan(dict);
			if (cs_exact("CF$UID", key->word) && isa_(key->item,Huge))
				return HugeUID_Value(*(Huge)key->item);
			Obj obj=cfDateData(key); if (obj) return(obj);
			}
		return keepO(dict);
		}

	static Obj yFlowNode(Self self) ;

	static Obj yFlowPair(Self self) {
		cleanO Dictionary dict=newO(Dictionary);
		cleanO Array merges=newO(Array);
		bool merge; cleanO Obj key=yKey(self,1,&merge); if (!key) return(0);
		if (!yFlowSkip(self)) return(0);
		if (_ a[_ pos]!=':') abortP("expected ':' after the key");
		++_ pos;
		cleanO Obj obj=yFlowNode(self); if (!obj) return(0);
		if (!yAdd(self,dict,merges,key,obj,merge)) return(0);
		return yMapDone(self,dict,merges);
		}

	static Obj yFlowArray(Self self) {
		cleanO Array array=newO(Array);
		++_ pos;
		while(1) {
			if (!yFlowSkip(self)) return(0);
			if (yEnd(self)) abortP("no closing ]");
			if (_ a[_ pos]==']') { ++_ pos; return keepO(array); }
			if (_ a[_ pos]==',') abortP("unexpected comma");
			struct YAMLIN_ save=(*self);
			Obj obj=yFlowNode(self); if (!obj) return(0);
			if (!yFlowSkip(self)) { freeO(obj); return(0); }
			if (_ a[_ pos]==':') {
				freeO(obj);
				if (_ lno!=save.lno) abortP("a key inside [ ] and its ':' must be on one line");
				_ pos=save.pos; _ bol=save.bol; _ lno=save.lno;
				obj=yFlowPair(self); if (!obj) return(0);
				if (!yFlowSkip(self)) { freeO(obj); return(0); }
				}
			if (isa_JsonNull(obj)) { Array_add(array,0); freeO(obj); }
			  else Array_take(array,obj);
			if (_ a[_ pos]==',') ++_ pos;
			ei (_ a[_ pos]!=']') abortP("expected ',' or ']'");
			}
		}

	static Obj yFlowDict(Self self) {
		cleanO Dictionary dict=newO(Dictionary);
		cleanO Array merges=newO(Array);
		++_ pos;
		while(1) {
			if (!yFlowSkip(self)) return(0);
			if (yEnd(self)) abortP("no closing }");
			if (_ a[_ pos]=='}') { ++_ pos; return yMapDone(self,dict,merges); }
			if (_ a[_ pos]=='?' && isGap(_ a[_ pos+1])) { ++_ pos; if (!yFlowSkip(self)) return(0); }
			bool merge; cleanO Obj key=yKey(self,1,&merge); if (!key) return(0);
			if (!yFlowSkip(self)) return(0);
			bool colon=(_ a[_ pos]==':'); if (colon) ++_ pos;
			cleanO Obj obj=(colon ? yFlowNode(self) : JsonNull_Value()); if (!obj) return(0);
			if (!yAdd(self,dict,merges,key,obj,merge)) return(0);
			if (!yFlowSkip(self)) return(0);
			if (_ a[_ pos]==',') ++_ pos;
			ei (_ a[_ pos]!='}') abortP("expected ',' or '}'");
			}
		}

	static pointer yDeeper(Self self) {
		if (++_ iLevel>YAML_MAX_LEVEL) abortP("too many levels(%d)",_ iLevel);
		return yCount(self);
		}

	static Obj yFlowNode(Self self) {
		if (!yDeeper(self)) return(0);
		cleanProp prop={0}; int cc;
		while(1) {
			if (!yFlowSkip(self)) return(0);
			if (yEnd(self)) abortP("no closing ] or }");
			cc=_ a[_ pos]; if (cc!='!' && cc!='&') break;
			if (!yProp(self,&prop)) return(0);
			}
		Obj made=0;
		if (cc=='*') {
			if (prop.tag || prop.word || prop.anchor[0]) abortP("an alias cannot have a tag or an anchor");
			made=yAlias(self);
			}
		ei (cc=='[') made=yFlowArray(self);
		ei (cc=='{') made=yFlowDict(self);
		ei (cc=='\"' || cc=='\'') { if (yQuotes(self)) made=yScalar(self,prop.tag,0,0); }
		ei (cc==',' || cc==']' || cc=='}' || (cc==':' && !yPlainStart(self,1))) {
			_ used=0; made=yScalar(self,prop.tag,1,0); }
		ei (yPlainStart(self,1)) { yPlain(self,-1,1,0); made=yScalar(self,prop.tag,1,0); }
		else abortP("unexpected character '%c'",cc);

		cleanO Obj obj=made; if (!obj) return(0);
 		--_ iLevel;
		return yFinish(self,&prop,obj);
		}

	static bool yIsKey(Self self) {
		char *str=_ a+_ pos;
		while(*str=='!' || *str=='&') {
			while(!isGap(*str)) ++str;
			while(isBlank(*str)) ++str;
			}
		int quote=(*str);
		if (quote=='\"' || quote=='\'') {
			for(++str;*str!=quote || (quote=='\'' && str[1]==quote);++str) {
				if (isEnd(*str)) return(0);
				if (*str=='\\' && quote=='\"') { ++str; if (isEnd(*str)) return(0); }
				ei (*str==quote) ++str;
				}
			++str;
			}
		ei (quote=='*') { while(!isGap(*str) && !isFlow(*str)) ++str; }
		ei (cc_inString(quote,",[]{}#|>%@`")) return(0);
		else {
			for(;!isEnd(*str);++str) {
				if (*str==':' && isGap(str[1])) return(1);
				if (*str=='#' && str>_ a && isBlank(str[-1])) return(0);
				}
			return(0);
			}
		while(isBlank(*str)) ++str;
		return(*str==':' && isGap(str[1]));
		}

	static Obj yNode(Self self,int parent,int how) ;

	static int yNext(Self self,int col) {
		ySkip(self);
		if (yEnd(self) || yCol(self)<col) return(0);
		if (_ tabbed) { yamlAbort(self,Char_F("a tab cannot be used to indent")); return(-1); }
		if (yCol(self)==col) return(1);
		yamlAbort(self,Char_F("unexpected text '%.20s' (indentation, or ': ' inside a value?)",_ a+_ pos));
		return(-1);
		}

	static Obj yBlockArray(Self self) {
		cleanO Array array=newO(Array);
		int col=yCol(self);
		while(1) {
			++_ pos;
			Obj obj=yNode(self,col,Node_Compact); if (!obj) return(0);
			if (isa_JsonNull(obj)) { Array_add(array,0); freeO(obj); }
			  else Array_take(array,obj);
			int more=yNext(self,col); if (more<0) return(0);
			if (!more || _ a[_ pos]!='-' || !isGap(_ a[_ pos+1])) return keepO(array);
			}
		}

	static Obj yBlockDict(Self self) {
		cleanO Dictionary dict=newO(Dictionary);
		cleanO Array merges=newO(Array);
		int more,col=yCol(self);
		do	{
			Obj made=0; bool merge=0;
			if (_ a[_ pos]=='?' && isGap(_ a[_ pos+1])) {
				++_ pos;
				cleanO Obj key=yNode(self,col,Node_Compact|Node_Key); if (!key) return(0);
				more=yNext(self,col); if (more<0) return(0);
				if (more && _ a[_ pos]==':' && isGap(_ a[_ pos+1])) {
					++_ pos;
					made=yNode(self,col,Node_Compact|Node_SeqOk);
					}
				  else made=JsonNull_Value();
				cleanO Obj obj=made; if (!obj) return(0);
				if (!yAdd(self,dict,merges,key,obj,0)) return(0);
				}
			  else {
				if (!yIsKey(self)) abortP("expected 'key: value' but found '%.20s'",_ a+_ pos);
				cleanO Obj key=yKey(self,0,&merge); if (!key) return(0);
				yBlanks(self); if (_ a[_ pos]!=':') abortP("expected ':' after the key");
				++_ pos;
				cleanO Obj obj=yNode(self,col,Node_SeqOk); if (!obj) return(0);
				if (!yAdd(self,dict,merges,key,obj,merge)) return(0);
				}
			more=yNext(self,col); if (more<0) return(0);
			} while(more);
		return yMapDone(self,dict,merges);
		}

	static Obj yNode(Self self,int parent,int how) {
		if (!yDeeper(self)) return(0);
		cleanProp prop={0};
		int cc,c2,start=_ lno,from=_ pos; bool fresh=(how&Node_Compact),key=(how&Node_Key),empty=0;
		while(1) {
			ySkip(self); cc=_ a[_ pos]; c2=(cc ? _ a[_ pos+1] : 0);
			bool dash=(cc=='-' && isGap(c2));
			if (_ lno!=start) {
				fresh=1;
				if (!yEnd(self) && yCol(self)<=parent && !((how&Node_SeqOk) && dash && yCol(self)==parent))
					empty=1;
				}
			if (yEnd(self)) empty=1;
			if (empty) break;
			if (_ tabbed && cc!='[' && cc!='{') {
				if (ySpaces(self)<=parent || dash || yIsKey(self)) abortP("a tab cannot be used to indent");
				}
			if (fresh && _ lno==start && memchr(_ a+from,'\t',_ pos-from) &&
				(dash || (cc=='?' && isGap(c2)) || yIsKey(self))) abortP("a tab cannot be used to indent");
			if (cc!='!' && cc!='&') break;
			if (fresh && yIsKey(self)) break;
			if (!yProp(self,&prop)) return(0);
			if (!isGap(_ a[_ pos])) abortP("expected a space after a tag or an anchor");
			fresh=0; start=_ lno;
			}
		Obj made=0; _ margin=parent;
		if (empty) {
			if (key) abortP("expected a key");
			_ used=0; made=yScalar(self,prop.tag,1,0);
			}
		ei (cc=='-' && isGap(c2)) {
			if (!fresh) abortP("a list cannot start here");
			made=yBlockArray(self);
			}
		ei (fresh && ((cc=='?' && isGap(c2)) || yIsKey(self))) made=yBlockDict(self);
		ei (cc=='*') {
			if (prop.tag || prop.word || prop.anchor[0]) abortP("an alias cannot have a tag or an anchor");
			made=yAlias(self);
			}
		ei (cc=='[') made=yFlowArray(self);
		ei (cc=='{') made=yFlowDict(self);
		ei (cc=='|' || cc=='>')   { if (yBlockText(self,parent)) made=yScalar(self,prop.tag,0,key); }
		ei (cc=='\"' || cc=='\'') { if (yQuotes(self)) made=yScalar(self,prop.tag,0,key); }
		ei (yPlainStart(self,0))  { yPlain(self,parent,0,0); made=yScalar(self,prop.tag,1,key); }
		else abortP("unexpected character '%c'",cc);

		cleanO Obj obj=made; if (!obj) return(0);
		if (key && prop.word) abortP("a key cannot have the tag %s",prop.word);
		if (key && !isa_(obj,Char)) abortP("a key must be a string");
 		--_ iLevel;
		return yFinish(self,&prop,obj);
		}

	static pointer yVersion(Self self) {
		_ pos+=5; yBlanks(self);
		if (!cs_prefix("1.",_ a+_ pos)) abortP("only YAML 1.x is supported");
		_ pos+=2; int digits=0;
		while(cc_is09(_ a[_ pos])) { ++_ pos; ++digits; }
		if (!digits || !yRestOk(self)) abortP("bad %%YAML line");
		return(self);
		}

	static pointer yEndLine(Self self) {
		_ pos+=3; if (!yRestOk(self)) abortP("text after the ... that ends a document");
		return(self);
		}

	static Obj yDocument(Self self) {
		bool directive=0,version=0; int how=Node_Compact;
		cleanO Dictionary anchors=newO(Dictionary); _ anchors=anchors;
		cleanO Dictionary tags=newO(Dictionary); _ tags=tags;
		ySkip(self);
		while(_ a[_ pos]=='%' && _ pos==_ bol) {
			if (cs_prefix("%TAG",_ a+_ pos) && isGap(_ a[_ pos+4]) && !yTagLine(self)) return(0);
			if (cs_prefix("%YAML",_ a+_ pos) && isGap(_ a[_ pos+5])) {
				if (version) abortP("two %%YAML lines");
				if (!yVersion(self)) return(0);
				version=1;
				}
			while(!isEnd(_ a[_ pos])) ++_ pos;
			directive=1; ySkip(self);
			}
		if (!_ a[_ pos]) abortP("empty document");
		if (_ pos==_ bol && yMark(self,_ pos,"---")) { _ pos+=3; how=0; }
		ei (directive) abortP("expected --- after the %% lines");

		cleanO Obj obj=yNode(self,-1,how); if (!obj) return(0);
		ySkip(self);
		if (!yEnd(self)) abortP("unexpected text '%.20s' (indentation, or ': ' inside a value?)",_ a+_ pos);
		if (_ a[_ pos]=='.' && !yEndLine(self)) return(0);
		if (hasFlag(PLIST_NoTrailing) && !hasFlag(YAML_AllDocs)) {
			ySkip(self);
			while(_ a[_ pos] && yEnd(self) && yMark(self,_ pos,"...")) {
				if (!yEndLine(self)) return(0);
				ySkip(self);
				}
			if (_ a[_ pos]) abortP("another document, or text after the first one");
			}
		return keepO(obj);
		}

	static Obj yAllDocs(Self self) {
		cleanO Array docs=newO(Array);
		while(1) {
			ySkip(self); if (!_ a[_ pos]) return keepO(docs);
			if (_ pos==_ bol && yMark(self,_ pos,"...")) {
				if (!yEndLine(self)) return(0);
				continue;
				}
			Obj obj=yDocument(self); if (!obj) return(0);
			if (isa_JsonNull(obj)) { Array_add(docs,0); freeO(obj); }
			  else Array_take(docs,obj);
			}
		}

Obj Yaml_FromBlock(int count,pointer block,uhuge flags) {
	if (!block || count<0) OAbort("Null data!");
	if ((flags&~PLIST_KNOWN) || (PList_formats(flags) && !(flags&PLIST_Yaml)))
		OAbort("bad flags 0x%llx for YAML.",flags);

	char *text=block;
	if (count>=3 && 0==cs_blockCmp(text,BOMx3,3)) { text+=3; count-=3; }
	while(count>0 && !text[count-1]) --count;

	cleanC Char copy=allocC((size_t)count+1);
	int nel=0;
	for(int j=0;j<count;++j) {
		int cc=(uchar)text[j];
		if (cc=='\r') { if (j+1<count && text[j+1]=='\n') continue; cc='\n'; }
		if ((cc<0x20 && cc!='\n' && cc!='\t') || cc==0x7F)
			OAbort("control character 0x%02x in the YAML text (offset %d).",cc,j);
		copy[nel++]=cc;
		}
	if (uc_faults(copy))     OAbort("Non-UTF8 YAML text.");

	Self self=alocS(sizeat(Self));
		_ flags=flags;
		_ a=copy;
		_ room=2*(size_t)nel+16;
	cleanC Char scalar=allocC(_ room); _ b=scalar;

	cleanO Obj obj=(hasFlag2(YAML_AllDocs) ? yAllDocs(self) : yDocument(self)); if (!obj) return(0);
	PList_set_lastLoadType(PLIST_Yaml);
	return keepO(obj);
	}

Obj Yaml_Load(char *file,uhuge flags) { return CodaP_Loader(file,flags,Yaml_FromBlock); }

	static inline bool isBlank4(int cc) { return(cc==32 || cc=='\t'); }

	#define INI_MAX_NODES (1<<20)

	typedef struct INIIN_ {
		int  lno;
		huge nodes;
		uhuge flags;
		Dictionary top;
		Dictionary section;
		char *key;
		char *value,*end;
		int  indent,blanks;
		} *INIIN;
	#undef  Self
	#define Self INIIN

	static pointer iniAbort(Self self,Char msg) {
		Error_F("INI line %d: %s",_ lno,msg);
		freeO(msg);
		return(0);
		}

	#undef  abortP
	#define abortP(...) return(iniAbort(self,Char_F(__VA_ARGS__)))

	static char* iTrim(char *str) {
		while(isBlank4(*str)) ++str;
		int len=cs_length(str);
		while(len && isBlank4(str[len-1])) --len;
		str[len]=0;
		return(str);
		}

	static inline bool isIniNote(int cc) { return(cc==';' || cc=='#'); }

	static int iniNumber(char *str) {
		int kind='I';
		if (*str=='-') ++str;
		if (*str=='0') ++str;
		else { if (!cc_is09(*str)) return(0); while(cc_is09(*str)) ++str; }
		if (*str=='.') {
			++str; kind='R';
			if (!cc_is09(*str)) return(0);
			while(cc_is09(*str)) ++str;
			}
		if (*str=='e' || *str=='E') {
			++str; kind='R';
			if (*str=='-' || *str=='+') ++str;
			if (!cc_is09(*str)) return(0);
			while(cc_is09(*str)) ++str;
			}
		return(*str ? 0 : kind);
		}

	static Obj iniTyped(char *str) {
		if (cs_exactCap("true",str))  return Bool_Value(1);
		if (cs_exactCap("false",str)) return Bool_Value(0);
		int kind=iniNumber(str);
		if (kind=='I') {
			char *digits=str+(*str=='-'),*most="18446744073709551615";
			int len=cs_length(digits),max=cs_length(most);
			if (len<max || (len==max && strcmp(digits,most)<=0)) return Huge2_FromString(str);
			}
		if (kind=='R') {
			double value=coda_strtod(str,0);
			if (value-value==0) return Real_Value(value);
			}
		return Char_Value(str);
		}

	static Obj iniValue(Self self,char *str) {
		int len=cs_length(str),quote=(*str);
		if (len>1 && (quote=='\"' || quote=='\'') && strchr(str+1,quote)==str+len-1) {
			str[len-1]=0;
			return Char_Value(str+1);
			}
		return(hasFlag(INI_Typed) ? iniTyped(str) : Char_Value(str));
		}

	static pointer iniCount(Self self) {
		if (++_ nodes>INI_MAX_NODES) abortP("more than %d nodes",(int)INI_MAX_NODES);
		return(self);
		}

	static void iniFlush(Self self) {
		if (_ key) Dict_take(_ section,_ key,iniValue(self,_ value));
		_ key=0;
		}

	static pointer iniMore(Self self,char *str) {
		int len=cs_length(str);
		if ((huge)(_ end-_ value)+_ blanks+1+len+8>Memory_alocO_max())
			abortP("the value of '%.40s' is too large, the limit is %lld.",_ key,Memory_alocO_max()-8);
		for(++_ blanks;_ blanks;--_ blanks) *_ end++='\n';
		memmove(_ end,str,len+1); _ end+=len;
		return(self);
		}

	static pointer iniHeader(Self self,char *str) {
		char *end=strchr(str,']'); if (!end) abortP("no ']' after the section name");
		char *rest=iTrim(end+1);
		if (*rest && !isIniNote(*rest)) abortP("unexpected text '%.20s' after the section name",rest);
		*end=0; char *name=iTrim(str+1);
		if (!*name) abortP("a section must have a name");
		Obj old=Dict_sub(_ top,name);
		if (old && !isa_(old,Dictionary)) abortP("'%.40s' is already a key, so it can't be a section",name);
		if (!old) {
			if (!iniCount(self)) return(0);
			old=newO(Dictionary); Dict_take(_ top,name,old);
			}
		_ section=(Dictionary)old;
		return(self);
		}

	static pointer iniLine(Self self,char *str,huge len) {
		if (len+8>Memory_alocO_max())
			abortP("line of %lld bytes is too large, the limit is %lld.",len,Memory_alocO_max()-8);
		for(huge j=0;j<len;++j) {
			int cc=(uchar)str[j];
			if ((cc<0x20 && cc!='\t') || cc==0x7F) abortP("control character 0x%02x",cc);
			}
		if (uc_faults(str)) abortP("Non-UTF8 text");

		char *line=str; while(isBlank4(*str)) ++str;
		int indent=str-line; str=iTrim(str);
		if (!*str) { ++_ blanks; return(self); }
		if (isIniNote(*str)) return(self);
		if (_ key && indent>_ indent) return iniMore(self,str);
		iniFlush(self); _ blanks=0;
		if (*str=='[') return iniHeader(self,str);

		char *value=strchr(str,'='); if (!value) abortP("no '=' after '%.40s'",str);
		*value++=0;
		char *key=iTrim(str); if (!*key) abortP("no key before the '='");
		if (hasFlag(PLIST_Strict) && Dict_sub(_ section,key)) abortP("Strict: '%.40s' is already defined",key);
		if (!iniCount(self)) return(0);
		_ key=key; _ indent=indent;
		_ value=iTrim(value); _ end=_ value+cs_length(_ value);
		return(self);
		}

Obj INI_FromBlock(int count,pointer block,uhuge flags) {
	if (!block || count<0) OAbort("Null data!");
	if ((flags&~PLIST_KNOWN) || (PList_formats(flags) && !(flags&PLIST_INI)))
		OAbort("bad flags 0x%llx for INI.",flags);

	char *text=block;
	if (count>=2 && (0==cs_blockCmp(text,"\xFF\xFE",2) || 0==cs_blockCmp(text,"\xFE\xFF",2)))
		OAbort("UTF-16 INI text: convert the file to UTF-8 first.");
	if (count>=3 && 0==cs_blockCmp(text,BOMx3,3)) { text+=3; count-=3; }
	while(count>0 && !text[count-1]) --count;

	cleanC Char copy=allocC((size_t)count+1);
	cs_blockCopy(copy,text,count); copy[count]=0;

	Self self=alocS(sizeat(Self));
		_ flags=flags;
	cleanO Dictionary top=newO(Dictionary); _ top=top; _ section=top;

	char *str=copy,*last=copy+count;
	while(str<last) {
		char *end=memchr(str,'\n',last-str); if (!end) end=last;
		char *next=end+1;
		if (end<last && end>str && end[-1]=='\r') --end;
		*end=0; ++_ lno;
		if (!iniLine(self,str,end-str)) return(0);
		str=next;
		}
	iniFlush(self);
	PList_set_lastLoadType(PLIST_INI);
	return keepO(top);
	}

Obj INI_Load(char *file,uhuge flags) { return CodaP_Loader(file,flags,INI_FromBlock); }

