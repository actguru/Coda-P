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
	#define QVersion	"4.1"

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

	#define hasFlag(bitflag) (self->flags & (bitflag))
	#define hasFlag2(bitflag) (     flags & (bitflag))

	#define PLIST_MAX_SHARE 60000

	enum { UTF8max=0x10FFFF, };

	enum { MAX_PLEVEL=100 };

Obj CLIst_leafToClass(char *xmltag);
bool CList_leafClass(Obj obj);
int PList_cdata_move(char *dest,char *sour,int remain,int *bytes);
Obj PLIst_leafToClass(char *xmlkind,bool apple);
bool PList_leafClass(Obj obj,bool apple);
bool PList_stringDecode(char *string,int *errPos);
char* PList_stringEncode(int bufsize,char *buffer,char *a,Char *extra,bool amp38);
Obj Unique_obj(Obj uniquer,Obj obj,bool *isadup,uhuge flags);
int white_comm_skip(int pos,int count,pointer block,bool skipcomm);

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
	int ival=strtol(str,0,10);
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
	float fval=strtof(str,&end);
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

Char $(ToString) { return Char_F("%.8e",*self); }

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
 	if (self[1]==(-1)) return Char_F("-%llu",(uhuge)0 - (uhuge)*self);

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
	if (len<=16) return Huge_Value( (huge)strtoull(str,0,16) );

	char hihex[20]; int hilen=len-16;
	cs_blockCopy(hihex,str,hilen); hihex[hilen]=0;

	Huge self=newOC(Huge,2);
	self[1]=(huge)strtoull(hihex,0,16);
	self[0]=(huge)strtoull(str+hilen,0,16);
	return(self);
	}

Huge Huge2_FromString(char *string) {
	char *str=string;
	while(cc_isWhite(*str)) ++str;
	bool neg=0; int cc=(*str);
	if (cc=='+') { ++str;        }
	ei (cc=='-') { ++str; neg=1; }
	cc=(*str);     if (!cc) OAbort("empty <integer> value");
	if (cc=='+' || cc=='-') OAbort("Multiple signs for <integer>");
	if (cc=='0' && (str[1]=='x' || str[1]=='X')) {
		if (neg) OAbort("Negative Hex value?");
		return Huge2_FromHex(str+2);
		}
	char *end=0; errno=0;
	uhuge uval=strtoull(str,&end,10);
	if (errno) OAbort("Bad Value or Range for <integer>");
	if (end) {
		while(cc_isWhite(*end)) ++end;
		cc=(*end);
		if (cc) OAbort("Extra chars after <integer> 0x%02x",cc);
		}
	if (uval & (1ULL<<63)) {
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
	double dval=strtod(str,&end);
	if (errno==ERANGE && dval>-1.0 && dval<1.0) errno=0;
	if (errno) OAbort("BAD Value or Range for <double>");
	if (end) {
		while(cc_isWhite(*end)) ++end;
		int cc=(*end);
		if (cc) OAbort("Extra chars after <real> 0x%02x",cc);
		}
	return Real_Value(dval);
	}

Char $(ToString) { return Char_F("%.16e",*self); }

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

method$(int,oWrite,pointer buf,int len) {
	if (len<0 || (len>0 && !buf)) {
		Error_F("%s; bad length %d (buf %p)",__func__,len,buf);
		return(-1);
		}
	if (len==0) return(0);
	if ((huge)_ bufPos + len >  ofile_Buf_Size) _$(flush);
	if ((huge)_ bufPos + len <= ofile_Buf_Size) { cs_blockCopy(_ buffer + _ bufPos,buf,len); _ bufPos+=len; }
	else {
		const int omax=(int)Memory_alocO_max();
		const char *src=buf; int left=len;
		while(left>0) {
			int part=(left<omax ? left : omax);
			Data data=Data_NewBlock(0,part,(pointer)src);
			if (!data) { _ tellsize+=(len-left); return(-1); }
			Array_takeObject(_ array,data);
			src+=part; left-=part;
			}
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
		int lno,pos,blobNel,iLevel;
		char a[ALEN+16];
		bool apple;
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
					while(1) { ncc=ptr_getCc(self); if (ncc=='\n' || ncc==EOF) break; }
					cc='\n';
					}
				}
			if (!cc_isWhite(cc)) abortP("Token start bad cc %d.",cc);
			}
		int p=0; bool restart=0;
		while(1) {
			cc=ptr_getCc(self); if (cc==EOF) abortP("EOF reading Token.");
			if (cc=='>') break;
			if (cc<=32 && killspace) continue;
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
		"?xml version=\"1.0\" encoding=\"UTF-8\"?",
		"!DOCTYPE plist PUBLIC",
		"!DOCTYPE codalist SYSTEM",
		NULL};

	static pointer ptrLoadTop(Self self) {
		if (!ptrToken(self,2)) return(0);
		if (cs_prefix("?xml",_ a)) {
			if (!cs_exact(plistParts4[0],_ a)) 	abortP("wrong 1st token: xml version.");
			if (!ptrToken(self,2)) return(0);
			}
		if (cs_prefix("!DOC",_ a)) {
			if (cs_prefix(plistParts4[1],_ a)) 	;
			ei (cs_prefix(plistParts4[2],_ a)) 	;
			else abortP("wrong 2nd token lhs: DOCTYPE plist | DOCTYPE codalist.");
			if (!ptrToken(self,2)) return(0);
			}
		if (cs_prefix("plist",_ a)) 	{ _ apple=1; }
		ei (cs_exact("codalist",_ a)) 	{ _ apple=0; }
		else abortP("wrong 3rd token: plist | codalist.(%s)",_ a);

		return(self);
		}

	static pointer ptrStringDecode(Self self,char *buffer) {
		int errpos=0;
		if (!PList_stringDecode(buffer,&errpos)) {
			abortP("StringDecode(%-8.8s) error.",_ a+errpos);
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
	static pointer ptrLoadDict(Self self,Dictionary dict) {
		while(1)	{
			if (!ptrToken(self,0)) return(0);
			if (cs_exact(_ a,"/dict")) break;
			if (!cs_exact(_ a,"key")) abortP("DictLoad: entries must start with <key> got <%s>",_ a);
			char key[ALEN+16];
				if (!ptrLoadKey(self,0)) return(0);
				if (_ apple && uc_faults(_ a)) abortP("Non-UTF8 dict:key(%s)",_ a);
				cs_strcopy(key,_ a);
			if (!ptrToken(self,1)) return(0);
			if (!cs_exact(_ a,"/key")) abortP("DictLoad: key ending token error </key> got <%s>",_ a);
			Obj obj=ptrLoadItem(self,0); if (!obj) return(0);
			if (obj==aNull) obj=JsonNull_Value();
			Dict_take(dict,key,obj);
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
			}
		return("OK");
		}
	static void decLevel(const void *vp) {
		Self self=(*(Self*)vp);
		--_ iLevel;
		}
	static void SelfNOP(Self junk) { (void)junk; }

	static Obj ptrLoadItem(Self self,char *ender) {
		if (++_ iLevel>MAX_PLEVEL) OAbort("too many levels(%d). Circular?",_ iLevel);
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
					return(uuu);
					}
				ei (cs_exact("CF$Null",key->word) && isa_(key->item,Bool)) {
					freeO(dict);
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
			if (!ptrLoadKey(self,0)) return(0);
			cleanO Keyword kkk=Keyword_Value(_ a,0);
			if (!ptrToken(self,1)) return(0);
			if (*_ a!='/' || !cs_exact(_ a+1,"keyword"))
				abortP("Keyword: end token </%s> got <%s>","keyword",_ a);
			Obj obj=ptrLoadItem(self,0); if (!obj) return(0);
			if (OResponds(obj,set_name)) {
				obj_(set_name,obj,kkk->word);
				if (isa_(obj,Array) && cs_exact(kkk->word,Os_Set)) Array_toaSet(obj);
				return(obj);
				}
			kkk->item=obj;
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

Obj PList_FromBlock(int count,pointer block,uhuge flags) {

	if (flags&~PLIST_KNOWN) OAbort("bad flags 0x%llx for XML.",flags);

	if (!block) OAbort("Null data!");

	if (count>=3 && 0==cs_blockCmp(block,BOMx3,3)) { block=(char *)block+3; count-=3; }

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

	static CDictionary PListClassDict=0;

	static void PList_leafs_init() {
		if (!PListClassDict) {
			static bool once=1;
			if (once) { once=0; Global_objectAddress(&PListClassDict); }

			PListClassDict=newO(CDictionary);
			}
		}

	static CDictionary PList_leafs() {
		PList_leafs_init();
		if (Dictionary_count(PListClassDict)==0) {
			void **vpp=0;
			for(int j=0;0!=(vpp=table[j]);++j) {
				Obj cobj=(*vpp); Assert_(cobj);
				Char str=obj_(xmlTag,cobj); Assert_(str);
				Dict_set(PListClassDict,str,cobj);
				}
			}
		return PListClassDict;
		}

Obj PLIst_leafToClass(char *xmlkind,bool apple) {
	Obj ret=Dict_sub(PList_leafs(),xmlkind);
	if (apple || ret) return(ret);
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

$boot(PList) { PList_leafs_init(); }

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
			sprintf(buffer+k,"&%s",key);
			k+=cs_length(key)+1;
			}
		}
	buffer[k]=0;
	return(buffer);
	}

	#define BLEN (4096+4096)
	typedef struct PLPTR2_ {
		int  iLevel;
		uhuge flags;
		huge nodes;
		char b[BLEN+16];
		oPrintf oprintf;
		Obj stream;
		} *PLPTR2;
	#undef  Self
	#define Self PLPTR2

	#define ePrintf(...) self->oprintf(self->stream,__VA_ARGS__)

	static pointer saveItem(Self self,Obj obj,int isArray,int indent) ;

Obj PList_toStream(Obj stream,Obj container,uhuge flags) {

	if ((flags&~PLIST_KNOWN) || PList_fmtBad(flags,PLIST_Apple|PLIST_Coda_C)
		|| (flags&(PLIST_Apple|PLIST_Coda_C))==(PLIST_Apple|PLIST_Coda_C))
			OAbort("bad flags 0x%llx for XML.",(uhuge)flags);

	oPrintf oprintf=(pointer)fprintf;
	if (hasFlag2(PLIST_ObjectStream)) {
		oprintf=OResponds(stream,oPrintf);
		if (!oprintf) OAbort("stream does not respond to: %s",sig_oPrintf);
		}
	if (!stream)  OAbort("Void stream?");
	Self self=alocS(sizeat(Self));
		_ flags=flags;
		_ oprintf=oprintf;
		_ stream=stream;

	if (!hasFlag(PLIST_NoEncoding))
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

	static pointer autoName(Self self,Obj container) {
		if (!hasFlag(PLIST_Apple) && OResponds(container,get_name)) {
			Char name=obj_(get_name,container);
			if (name && *name) {
				if (!PList_stringEncode(BLEN,_ b,name,0,0)) return(0);
				ePrintf("<keyword>%s</keyword>",_ b);
				}
			}
		return(self);
		}

	static pointer plist3Array(Self self,Array container,int indent) {
		if (Array_isaSet(container) && hasFlag(PLIST_Strict) && hasFlag(PLIST_Apple)) {
			OAbort("Strict: <Set> not allowed in Apple PList as <array>.");
			}
		indentEqn(self,indent);
		autoName(self,container);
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
		autoName(self,container);
		int j,nel=Dictionary_get_count(container);
		if (nel==0) { ePrintf("<%s/>\n","dict"); return(self); }
		ePrintf("<%s>\n","dict");
		cleanO Pointer vector=Dictionary_AllKeys(container);
		if (!hasFlag(PLIST_UnsortedDict)) pointer_sort2(vector,nel,strcmp);
		for(j=0;j<nel;++j) {
			char *cp=vector[j];
			Obj obj=Dictionary_keywordFromWord(cp)->item;
			if (!PList_stringEncode(BLEN,_ b,cp,0,0)) return(0);
			indentEqn(self,indent);
			ePrintf("\t<key>%s</key>",_ b);
			if (hasFlag(PLIST_Apple) && uc_faults(_ b))
				OAbort("Non-UTF8 Dict Key(%s)",_ b);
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
			if (!PList_stringEncode(BLEN,_ b,kkk->word,0,0)) return(0);
			  else {
				ePrintf("\t<keyword>%s</keyword>",_ b);
				if (!saveItem(self,kkk->item,0,indent)) return(0);
				}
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

	typedef struct PLPTR3_ { uchar* blob; int blobNel; Trailer ender; Obj *cache; unsigned int *uses; } *PLPTR3;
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

	static struct tm *bpGmtime(const time_t *clock,struct tm *out) {
	#if _WIN32
		return gmtime_s(out,clock) ? 0 : out;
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

			k=getint(args+(nel+j)*refWidth,refWidth);
			if (k>=numObjects) abortF("BP: Dict: Obj range error %llu/%llu.",k,numObjects);
			Obj obj=bplistObject(self,(int)k,level,0); if (!obj) return(0);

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

	static void *bplistObject(Self self,int idx,int level,bool isakey) {
		if (level>=MAX_PLEVEL) abortF("BPO; too many levels, %d",level);
		huge off=getoffset(self,idx);

		uchar *cp=(unsigned char *)_ blob+off;
		uchar mark= *cp++;
		uchar nib1= mark & 0xF0;
		uchar nib2= mark & 0x0F;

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
		if (isakey && nib1!=MarkerASCII && nib1!=MarkerUnicode16)
			abortF("BPO; dict key !ASCII,!UTF 0x%02x",mark);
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
				cleanC Char raw=allocC(((size_t)nel+1)*2);
				unsigned short *u16=(unsigned short*)raw;
				for(uhuge j=0;j<nel;++j) u16[j]=(unsigned short)((cp[2*j]<<8)|cp[2*j+1]);
				u16[nel]=0;

				int faults=0; Char ustr=u2_ToUc(u16,(int)nel,&faults);
 				if (faults)	{ freeO(ustr); abortF("UTF-16[%d] -> UTF-8 failed, %d faults.",(int)nel,faults); }
				return(ustr); }

			case MarkerASCII:
				{ if (!bpFits(self,cp,nel,1)) abortF("BPO: ASCII[%llu] runs past the object area.",nel);
				if (nel+1 > omax) abortF("BPO: ASCII[%llu] exceeds the object size limit.",nel);
				Char retstr=newOC(Char,(int)nel+1);
				cs_blockCopy(retstr,cp,nel);
				return(retstr); }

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

				if (!(dval>=-63145526400.0 && dval<=252423993599.0)) abortF("BPO; date out of range.");
				time_t clock=(time_t)llround(dval)+delta_1970_2001;
				struct tm tmbuf; struct tm *when=bpGmtime(&clock,&tmbuf);
				if (!when) abortF("BPO; bad gmtime.");
				return DateString_FromGmtime(when); }

			case MarkerData:
				if (!bpFits(self,cp,nel,1)) abortF("BPO: data[%llu] runs past the object area.",nel);
				if (nel > omax) abortF("BPO: data[%llu] exceeds the object size limit.",nel);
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

	typedef struct PLPTR4_ { Obj stream; huge outTell; oWrite owrite; } *PLPTR4;
	#undef Self
	#define Self PLPTR4

	static pointer ewrite(Self self,pointer buffer,int len) {
		if (len!=_ owrite(_ stream,buffer,len)) OAbort("stream write error?");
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
	if (level>MAX_PLEVEL) { Error_F("too many levels(%d). Circular?",level); return(EOF); }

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
		cleanO Pointer vector=Dictionary_AllKeys(container);
		int nnn=Pointer_count(vector);
		if (!hasFlag2(PLIST_UnsortedDict)) pointer_sort2(vector,nnn,strcmp);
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

	if (PList_knownFmtBad(flags,PLIST_Binary)) OAbort("bad flags 0x%llx for Apple Binary.",flags);

	Self self=alocS(sizeat(Self));
		_ stream=stream;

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

			cleanO Pointer vector=Dictionary_AllKeys(obj);
			int nnn=Pointer_count(vector);
			if (!(flags & PLIST_UnsortedDict)) pointer_sort2(vector,nnn,strcmp);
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

static Array Unique_array(Obj uniquer,Obj obj) {
	Char kind=kindO(obj);
	Array list=Dict_sub(uniquer,kind);
	if (!list) { list=newO(Array); Dict_take(uniquer,kind,list); }
	return(list);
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

	if (isChar || isHuge) {
		Dictionary dict=Unique_dict(uniquer,obj);
		if (isChar) return Unique_lookup(dict,(char *)obj,obj,isadup);
		int hsz=sizeO(obj);
		cleanC Char hex=allocC(2*(size_t)hsz+1);
		for(int j=0;j<hsz;++j) snprintf(hex+2*j,3,"%02x",((uchar *)obj)[j]);
		return Unique_lookup(dict,hex,obj,isadup);
		}

	Array list=Unique_array(uniquer,obj);
	Pointer ptr=Array_rawAddress(list);
	int objsize=sizeO(obj);
	int nel=Array_count(list);
	for(int jj=0;jj<nel;++jj) {
		pointer prev= ptr[jj];
		if (obj==0) {
			if (prev==0) return(prev);
			}
		else if (prev) {
			int prevsize=sizeO(prev);
			if (prevsize==objsize) {
				if (0==cs_blockCmp(prev,obj,objsize)) return(prev);
				}
			}
		}
	Array_addObject(list,obj);
	*isadup=0; return(obj);
	}

void Json_data2os(oPrintf jprintf,pointer stream,char *str,uhuge flags) {
	int chunk=PList_chunk(flags);
	if (chunk && (chunk<4 || chunk>4095)) chunk=72;

	if (!chunk) { jprintf(stream,"%s",str); return; }

	int len=cs_length(str);
	char buf[chunk+1];
	for(int j=0;j<len;++j) {
		int mod=j%chunk;
		if (mod==0) jprintf(stream,"\n");
		buf[mod]=str[j];
		if (mod==chunk-1 || j==len-1) {
			buf[mod+1]=0;
			jprintf(stream,"%s",buf);
			}
		}
	}

	#include <math.h>
	#include <errno.h>

	#define ALEN 4096

	typedef struct PLPTR5_ {
		unsigned char* blob;
		int lno,pos,blobNel,iLevel;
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

	static int jsn_ltSize(Self self,int thequote) {
		int backs=0;
		for(int j=_ pos; j< _ blobNel;++j) {
			int cc= _ blob[j];
			if (cc==thequote && (backs&1)==0) return(j - _ pos);
			if (cc=='\\') ++backs;
			  else        backs=0;
			}
		return(EOF);
		}

	static inline bool ishexchar(int cc) {
		return ( (cc>='0' && cc<='9') || (cc>='a' && cc<='f') || (cc>='A' && cc<='F') ) ;
		}

	static pointer gethex4(Self self,int *cpointptr) {
		char buf[8];
		for(int j=0;j<4;++j) {
			int cc=jsn_getCc(self); if (cc==EOF) abortP("EOF Hex[%d]",j);
			if (!ishexchar(cc)) abortP("Bad Hex[%d]= #%d",j,cc);
			buf[j]=cc;
			}
		buf[4]=0;
		*cpointptr=(int)strtoll(buf,0,16);
		return(self);
		}

	static pointer jsnLoadKey(Self self,Char *extra,int thequote) {
		int cc,p=0;
		int size=jsn_ltSize(self,thequote); if (size==EOF) abortP("EOF loading KEY.");
		if ((huge)size+8 > Memory_alocO_max())
			abortP("string of %d bytes is too large, the limit is %lld.",size,(long long)Memory_alocO_max()-8);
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
				ei (cc=='u') {
					int cpoint=0; if (!gethex4(self,&cpoint)) return(0);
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
								int lowsur=0; if (!gethex4(self,&lowsur)) return(0);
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
					if (p+4>=size) abortP("String too large. %d (extra %p) Never?",p,extra);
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
			if (key==kComma || key==kColon || !isa_(key,Char)) abortP("Bad Dictionary key?");

			cleanO Obj colon=jsnLoadItem(self,0,0); if (!colon) return(0);
			if (colon!=kColon) abortP("Dict: missing colon?");

			cleanO Obj obj=jsnLoadItem(self,0,0); if (!obj) return(0);
			Dict_set(dict,key,obj);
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
				if (strict && afterComma) OAbort("Array: comma before the closing bracket.");
				break;
				}
			if (obj==kComma) {
				if (strict && (nitems==0 || afterComma)) OAbort("Array: unexpected comma.");
				afterComma=true;
				continue;
				}
			if (obj==kColon) OAbort("Colon in array?");
			if (strict && nitems>0 && !afterComma) OAbort("Array: missing comma.");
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
			double dval=strtod(string,&end);
			if (*end) abortP("'%s' is not a number",string);
			if (errno==ERANGE && dval>-1.0 && dval<1.0) errno=0;
			if (errno) abortP("'%s' is out of range for a double",string);

			char buf[64]; snprintf(buf,sizeof(buf),"%.17g",dval);
			if (!isfinite(dval) || cc_inString('.',buf) || cc_inString('e',buf) || cc_inString('E',buf))
				return Real_Value(dval);
			return Huge2_FromString(buf);
 			}
		return Huge2_FromString(string);
		}
		Data Data_FromString(Data self,char *string);
		DateString DateString_FromString(DateString self,char *str);

	static bool nameCc(int cc,bool notfirst) {
		cc&=0xFF;
		if (cc>127 && cc!=0xFF) return(1);
		if ( (cc>='a' && cc<='z') || (cc>='A' && cc<='Z') || cc=='_' || cc=='$') return(1);
		if (notfirst && (cc>='0' && cc<='9') ) return(1);
		return(0);
		}

	static void jsndecLevel(const void *vp) {
		Self self=(*(Self*)vp);
		--_ iLevel;
		}
	static void jsnSelfNOP(Self junk) { (void)junk; }

	static Obj jsnLoadItem(Self self,char *ender,bool top) {
		if (++_ iLevel>MAX_PLEVEL) OAbort("too many levels(%d). Circular?",_ iLevel);
		const $CLEANUP(jsndecLevel) Self selfcopy= self;
			jsnSelfNOP(selfcopy);

		int cc=jsn_getCc(self);
		while(cc==32 || cc=='\t' || cc=='\r' || cc=='\n') cc=jsn_getCc(self);
		if (cc==EOF) abortP("End of File?");

		if (ender && *ender==cc) return(ender);

		if (cc=='{') {
			Dictionary dict=newO(Dictionary);
			if (!jsnLoadDict(self,dict)) { freeO(dict); return(0); }

			if (Dictionary_count(dict)==1 && !hasFlag(PLIST_Strict)) {
				Keyword key=Dictionary_scan(dict);
				if (cs_exact("CF$UID",key->word) && isa_(key->item,Huge)) {
					Huge rrr=key->item;
					HugeUID uuu=HugeUID_Value( *rrr );
					freeO(dict);
					return(uuu);
					}
				ei (cs_exact("CF$Date",key->word) && isa_(key->item,Char)) {
					Obj ret=DateString_FromString(0,key->item);
					freeO(dict);
					return(ret);
					}
				ei (cs_exact("CF$Data",key->word) && isa_(key->item,Char)) {
					Obj ret=Data_FromString(0,key->item);
					freeO(dict);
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
			return ptrNumber(self);
			}

		if (nameCc(cc,0)) {
			char name[512+2]={cc};
			int j=0;
			for(j=1;j<(int)sizeof(name)-1;++j) {
				cc=jsn_getCc(self); if (cc==EOF) break;
				if (!nameCc(cc,1)) { jsn_ungetCc(self,1); break; }
				name[j]=cc;
				}
			name[j]=0;
			if (j>=(int)sizeof(name)-1) {
				int nx=jsn_getCc(self);
				if (nx!=EOF) {
					jsn_ungetCc(self,1);
					if (nameCc(nx,1)) abortP("unquoted name is longer than %d characters",(int)sizeof(name)-2);
					}
				}
			if (cs_exact(name,"true"))  return Bool_Value(1);
			if (cs_exact(name,"false")) return Bool_Value(0);
			if (cs_exact(name,"null"))  return JsonNull_Value();
			if (hasFlag(PLIST_Strict)) abortP("unquoted string '%s' (strict JSON needs double quotes)",name);
			if (top) OAbort("unquoted string as only/top object? (%s)",name);
			return Char_Value(name);
			}

		if (cc=='/') {
			if (hasFlag(PLIST_Strict)) abortP("comments are not allowed in strict JSON");
			cc=jsn_getCc(self);
			bool toeol=(cc=='/');
			if (!toeol && cc!='*') abortP("Comment start? Slash with out Slash or asterisk.");
			int stars=0;
			while(1) {
				cc=jsn_getCc(self); if (cc==EOF) break;
				if (toeol && cc=='\n') break;
				if (!toeol) {
					if (stars && cc=='/') break;
					if (cc=='*') ++stars;
					  else         stars=0;
					}
				}
			return jsnLoadItem(self,ender,top);
			}

		abortP("Bad char: 0x%02x?",cc);
		}

	static bool jsnTrailingOk(Self self) {
		_ pos=white_comm_skip(_ pos,_ blobNel,_ blob,!hasFlag(PLIST_Strict) );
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
	if (obj==kComma || obj==kColon) OAbort("Json: ',' or ':' where a value was expected.");

	if (obj) {
		if (hasFlag(PLIST_NoTrailing) && !jsnTrailingOk(self)) return(0);
		PList_set_lastLoadType(PLIST_Json);
		}
	return keepO(obj);
	}

static int json_encodedLength(char *a) {
	int len=0;
	for(int j=0;a[j];++j) {
		int cc=a[j]&0xFF;
		if (cc=='/' || cc=='\\' || cc=='\"') len+=2;
		ei (cc<32) len+=6;
		else ++len;
		}
	return(len);
	}

char* Json_stringEncode(int bufsize,char *buffer,char *a,Char *extra,uhuge flags) {
	bool noes=hasFlag2(JSON_NoEscapeSlash);
	bool html=hasFlag2(JSON_HTML);
	bool nelf=hasFlag2(JSON5_NoEscLF);
	bufsize-=4;
	if (extra) {
		int size=json_encodedLength(a)+1;
		if (size>bufsize) { bufsize=size; buffer=alocO(size); *extra=buffer; }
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
				if (k+6>=bufsize) OAbort("%s; Overflow %d.",__func__,k);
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
		huge nodes;
		uhuge flags;
		char b[BLEN+16];
		oPrintf oprintf;
		Obj stream;
		} *PLPTR6;
	#undef  Self
	#define Self PLPTR6

	#define ePrintf(...) self->oprintf(self->stream,__VA_ARGS__)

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

	oPrintf oprintf=(pointer)fprintf;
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
			ePrintf("%.17g",rval);
			}
		ei (isa_(obj,Huge)) ePrintf("%s",aa);
		ei (isa_(obj,Data)) {
			if (hasFlag(PLIST_Strict)) OAbort("Strict: <data> is not supported in JSON.");
			ePrintf("{\"CF$Data\":\"");
			if (hasFlag(JSON_Pretty) && hasFlag(JSON5_NoEscLF))
				Json_data2os(_ oprintf,_ stream,aa,_ flags);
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
		int j,nel=Dictionary_get_count(container);
		cleanO Pointer vector=Dictionary_AllKeys(container);
		if (!hasFlag(PLIST_UnsortedDict)) pointer_sort2(vector,nel,strcmp);
		for(j=0;j<nel;++j) {
			if (j) { ePrintf(","); pretty("\n"); }
			char *cp=vector[j];
			Obj obj=Dictionary_keywordFromWord(cp)->item;
			if (!Json_stringEncode(BLEN,_ b,cp,0,_ flags)) return(0);
			jsn_indentEqn(self);
			if (!jprints(self,_ b)) return(0);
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
	huge formats=hasFlag2(PLIST_FORMATS);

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
				while((cc=getCc())!=EOF && cc!='\n') ;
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
		Char hunk=Char_F("%.*s",p,string);
		Array_takeObject(array,hunk);
		string+=(p+cs_length(delimiter));
		}
	Array_takeObject(array,Char_Value(string));
	return(array);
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
	Array_set_name(array,path);
	struct dirent *dirfile;
	while(0!=(dirfile=readdir(dir1))) {
		char *file=dirfile->d_name;
		if (file[0]=='.' && (!file[1] || (file[1]=='.' && !file[2]))) continue;
		Array_takeObject(array,Char_Value(file));
		}
	closedir(dir1);
	return array;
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
	return strtod(string,0);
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

