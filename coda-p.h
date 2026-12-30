#pragma once
/* www.coda-c.com  coda-p.h  Version 4.5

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

	#include <coda-c.h>

	#include <stdarg.h>
	#include <stddef.h>

	typedef unsigned long long uhuge;

	#define $FORMAT34     __attribute__((format (coda_printf, 3, 4)))

	#if __has_attribute(fallthrough)
		#define $FALLTHRU  __attribute__((fallthrough))
	#else
	  	#define $FALLTHRU
	#endif

enum {
	PLIST_Coda_C       = 1ULL<< 0,
	PLIST_Apple        = 1ULL<< 1,
	PLIST_Binary       = 1ULL<< 2,
	PLIST_Json         = 1ULL<< 3,
	PLIST_Yaml         = 1ULL<< 4,
	PLIST_Toml         = 1ULL<< 5,
	PLIST_NextStep     = 1ULL<< 6,
	PLIST_CSource      = 1ULL<< 7,
	PLIST_INI          = 1ULL<< 8,
	PLIST_FORMATS      = 0xFFFFULL,

	PLIST_Strict       = 1ULL<<16,
	PLIST_NoTrailing   = 1ULL<<17,
	PLIST_UnsortedDict = 1ULL<<18, /* deprecate 12/26/2026 will do nothing. */
	JSON_Pretty        = 1ULL<<19,
	PLIST_SortKeys     = 1ULL<<20,
	PLIST_Stricter     = ( PLIST_Strict | PLIST_NoTrailing ),
	PLIST_COMMON       = 0xFFULL<<16,

	PLIST_NL4Leafs     = 1ULL<<24,
	PLIST_AddComputer  = 1ULL<<25,
	PLIST_Amp38        = 1ULL<<26,
	PLIST_NoEncoding   = 1ULL<<27,
	PLIST_NoDoctype    = 1ULL<<28,
	PLIST_NoPVersion   = 1ULL<<29,
	PLIST_XMLOPTS      = 0xFFULL<<24,

	JSON_HTML          = 1ULL<<32,
	JSON_NoEscapeSlash = 1ULL<<33,
	JSON5_NoEscLF      = 1ULL<<34,
	PLIST_JSONOPTS     = 0xFFULL<<32,

	BINARY_NoComp      = 1ULL<<40,
	BINARY_MaxComp     = 1ULL<<41,
	PLIST_BINOPTS      = 0xFULL<<40,

	PLIST_ObjectStream = 1ULL<<44,
	INI_Typed          = 1ULL<<45,
	YAML_AllDocs       = 1ULL<<46,
	NextStep_Strings   = 1ULL<<47,
	PLIST_OTHEROPTS    = 0x7FULL<<44,

	PLIST_ChunkShift   = 51,
	PLIST_ChunkMask    = 0xFFFULL<<51,

	PLIST_ITUNES       = ( PLIST_AddComputer | PLIST_Amp38 ),

	PLIST_KNOWN        = ( PLIST_Coda_C | PLIST_Apple | PLIST_Binary | PLIST_Json
	                     | PLIST_Yaml | PLIST_Toml | PLIST_NextStep | PLIST_CSource | PLIST_INI
	                     | PLIST_Strict | PLIST_NoTrailing | PLIST_UnsortedDict | JSON_Pretty | PLIST_SortKeys
	                     | PLIST_NL4Leafs | PLIST_AddComputer | PLIST_Amp38
	                     | PLIST_NoEncoding | PLIST_NoDoctype | PLIST_NoPVersion
	                     | JSON_HTML | JSON_NoEscapeSlash | JSON5_NoEscLF
	                     | BINARY_NoComp | BINARY_MaxComp
						 | PLIST_ObjectStream | INI_Typed | YAML_AllDocs
						 | NextStep_Strings
	                     | PLIST_ChunkMask ),
	};

#define PList_chunk_set(n)   ((uhuge)((n)&0xFFF)<<PLIST_ChunkShift)
#define PList_chunk(f)       ((int)(((uhuge)(f)>>PLIST_ChunkShift)&0xFFF))

#define PList_formats(f)     ((uhuge)(f)&PLIST_FORMATS)
#define PList_oneFormat(f)   ( PList_formats(f) && !(PList_formats(f)&(PList_formats(f)-1)) )
#define PList_hasReserved(f) ( ((uhuge)(f)&~(uhuge)PLIST_KNOWN)!=0 )

#ifndef PLIST_NO_STATIC_ASSERTS
	_Static_assert(PLIST_COMMON   == (0xFFULL<<16),"common group");
	_Static_assert((PLIST_FORMATS & PLIST_COMMON)==0,"groups overlap");
	_Static_assert(((PLIST_COMMON|PLIST_XMLOPTS|PLIST_JSONOPTS|PLIST_BINOPTS|
		PLIST_OTHEROPTS|PLIST_ChunkMask|PLIST_FORMATS) & (1ULL<<63))==0,"bit 63 must stay unused");
	_Static_assert((PLIST_XMLOPTS & PLIST_JSONOPTS)==0 && (PLIST_JSONOPTS & PLIST_BINOPTS)==0 &&
		(PLIST_BINOPTS & PLIST_OTHEROPTS)==0 && (PLIST_OTHEROPTS & PLIST_ChunkMask)==0,"groups overlap");
	_Static_assert((PLIST_KNOWN & ~(PLIST_FORMATS|PLIST_COMMON|PLIST_XMLOPTS|PLIST_JSONOPTS|
		PLIST_BINOPTS|PLIST_OTHEROPTS|PLIST_ChunkMask))==0, "a known flag lies outside its group");
#endif

CodaClassDef(Bool,_Bool,Root);
CodaClassDef(Data,void,Root);
CodaClassDef(DateString,char,Char);
CodaClassDef(Float,float,Root);
CodaClassDef(Huge,huge,Root);
CodaClassDef(HugeUID,huge,Huge);
CodaClassDef(Int4,int4,Root);
CodaClassDef(Real,double,Root);
CodaClassDef(Short,short,Root);
	#define Bool_count Root_get_count
	#define Data_count Root_get_count
 #define Float_count Root_get_count
	#define Huge_count Root_get_count
	#define Int4_count Root_get_count
	#define Error_F(...) OErrorSet(Char_F(__VA_ARGS__))
	#define OAbort(...) return(Error_F(__VA_ARGS__))
	#define Real_count Root_get_count
	#define Short_count Root_get_count
int Data_base64decode(char *dp,int dlen,char *sp,int slen);
int Data_base64encode(char *dp,int dlen,char *sp,int slen,int addpad);
Bool Bool_Value(bool value);
Data Data_NewBlock(Data self,int count,pointer address);
DateString DateString_Value(char *string);
DateString DateString_FromGmtime(struct_tm *when);
struct_tm* DateString_toGmtime(DateString self);
pointer Gmtime_check(struct_tm *self);
Float Float_Value(float value);
Float Float_NewBlock(Float self,int count,pointer address);
Huge Huge_Value(huge value);
Huge Huge_NewBlock(Huge self,int count,pointer address);
Char Huge2_ToString(Huge self);
Huge Huge2_FromString(char *string);
HugeUID HugeUID_Value(huge value);
Int4 Int4_Value(int4 value);
Int4 Int4_NewBlock(Int4 self,int count,pointer address);
int Int4_length(Int4 self);
Void JsonNull_Value(void);
bool isa_JsonNull(Obj obj);
Obj OErrorSet(Obj $CONSUMED obj);
Obj OErrorObject(void);
Char OError(void);
Real Real_Value(double value);
Real Real_NewBlock(Real self,int count,pointer address);
Short Short_Value(short value);
Short Short_NewBlock(Short self,int count,pointer address);
int Short_length(Short self);
	extern ConstChar sig_oPrintf;
	extern ConstChar sig_oWrite;
	extern ConstChar sig_oPutc;
	extern ConstChar sig_oGetc;
	extern ConstChar sig_oRead;
	extern ConstChar sig_oTell;
CodaClassDef(FileMem,struct FileMem_,Root);
	typedef int  $FORMAT23 OSig(oPrintf)(Obj obj,char *format,...) ;
	typedef int  OSig(oWrite)(Obj obj,pointer buffer,int length) ;
	typedef int  OSig(oPutc)(Obj obj,int cc) ;
	typedef int  OSig(oGetc)(Obj obj) ;
	typedef int  OSig(oRead)(Obj obj,pointer buffer,int length) ;
	typedef huge OSig(oTell)(Obj obj) ;
Data Array_ToData(Array array);
Data Data_FromFile(char *path);
bool File_protocol(Obj obj);
FileMem FileMem_Open(Data optional);
Array FileMem_array(FileMem self);
void FileMem_flush(FileMem self);
Data FileMem_ToData(FileMem self);
void CList_addLeaf(char *xmltag,Obj cobj);
huge PList_lastLoadType(void);
void PList_set_lastLoadType(huge flag);
Obj PList_FromBlock(int count,pointer block,uhuge flags);
Obj PList_toStream(Obj stream,Obj container,uhuge flags);
void pointer_sort(pointer base,int nel,void *IfunVVC,void *context);
void pointer_sort2(pointer base,int nel,void *IfunVV);
Obj ABin_FromBlock(int count,pointer block,uhuge flags);
Obj ABin_toStream(Obj stream,Obj container,uhuge flags);
Obj Json_FromBlock(int count,pointer block,uhuge flags);
Obj Json_toStream(Obj stream,Obj container,uhuge flags);
Obj CSource_toStream(Obj stream,Obj container,char *name,uhuge flags);
Char CSource_funName(char *file);
Obj CSource_save(char *file,Obj cntr,char *name,uhuge flags);
uhuge CodaAny_Detect(int count,pointer block);
Obj CodaAny_FromBlock(int count,pointer block,uhuge flags);
Obj CodaAny_Load(char *file,uhuge flags);
Obj CodaAny_toStream(Obj stream,Obj container,uhuge flags);
Obj CodaAny_save(char *file,Obj cntr,uhuge flags);
Obj INI_FromBlock(int count,pointer block,uhuge flags);
Obj INI_Load(char *file,uhuge flags);
Obj NextStep_toStream(Obj stream,Obj container,uhuge flags);
Obj NextStep_save(char *file,Obj cntr,uhuge flags);
Obj NextStep_FromBlock(int count,pointer block,uhuge flags);
Obj NextStep_Load(char *file,uhuge flags);
Obj Toml_toStream(Obj stream,Obj container,uhuge flags);
Obj Toml_save(char *file,Obj cntr,uhuge flags);
Obj Toml_FromBlock(int count,pointer block,uhuge flags);
Obj Toml_Load(char *file,uhuge flags);
Obj Yaml_toStream(Obj stream,Obj container,uhuge flags);
Obj Yaml_save(char *file,Obj cntr,uhuge flags);
Obj Yaml_FromBlock(int count,pointer block,uhuge flags);
Obj Yaml_Load(char *file,uhuge flags);
Obj CodaP_saver(char *file,Obj container,uhuge flags,Obj (*toStream)(Obj stream,Obj container,uhuge flags));
Obj ABin_save(char *file,Obj cntr,uhuge flags);
Obj PList_save(char *file,Obj cntr,uhuge flags);
Obj Json_save(char *file,Obj cntr,uhuge flags);
Obj CodaP_toStream(Obj stream,Obj container,uhuge flags);
Obj CodaP_save(char *file,Obj cntr,uhuge flags);
Obj CodaP_Loader(char *file,uhuge flags,Obj (*FromBlock)(int count,pointer block,uhuge flags));
Obj PList_Load(char *file,uhuge flags);
Obj Json_Load(char *file,uhuge flags);
Obj ABin_Load(char *file,uhuge flags);
Obj CodaP_FromBlock(int count,pointer block,uhuge flags);
Obj CodaP_Load(char *file,uhuge flags);
	#define defer_call(fun,ptr) $CLEANUP(defer_call_cleanup) \
		pointer OBind1_2M(defer_,__LINE__)[2]={fun,ptr}; \
		defer_NOP(OBind1_2M(defer_,__LINE__))
	#define codaInfo(...) CODA_Zx(CodaInfoValue,ToInfo,__VA_ARGS__)
	#define codaValue(...) CODA_Zx(CodaEqualsValue,ToContainer,__VA_ARGS__)
void Array_sort(Array array,void *IcmpfunVVC,void *context);
void Array_sort2(Array array,void *IcmpfunVV);
Array Char_Split(char* string,char* delimiter);
Obj PList_getPath(Obj root,const char *path);
bool PList_takePath(Obj root,const char *path,Obj $CONSUMED obj);
bool PList_removePath(Obj root,const char *path);
void defer_call_cleanup(void *vp);
void defer_NOP(void *vp);
Array file_Folder(char *path);
char *file_folder_name(Array array);
int file_getCs(FILE *f,char *s,int mx);
Char ToInfo(Obj obj);
void CodaInfoValue(char *var,Char $CONSUMED value);
void CodaEqualsValue(char *var,Char $CONSUMED value);

#if CODA_C_RAW & 1
	typedef pointer (*UcEncoder)(pointer ptr,int4 value,pointer context);
int u2_codes(pointer u2str);
int u2_count(pointer u2str,int codes);
int u2_scan(pointer u2str,int countOrNeg1,int codes,int *counter,int *faults);
pointer u2_encode(pointer ptr,int4 value,pointer context);
pointer u4_encode(pointer ptr,int4 value,pointer context);
int uc_codes(char* ustr);
int uc_count(char *ustr,int codes);
int uc_scan(char *ustr,int lenOrNeg1,int codes,int *counter,int *faults);
pointer uc_encode(pointer ptr,int4 value,pointer context);
int uc_faults(char *ustr);
Obj uN_Convert(int isizeN,UcEncoder encoder,pointer context,pointer uNstr,int countOrNeg1,int *faults);
Short uc_ToU2(char *u1str,int countOrNeg1,int *faults);
Int4 uc_ToU4(char *u1str,int countOrNeg1,int *faults);
Char u2_ToUc(pointer u2str,int countOrNeg1,int *faults);
Int4 u2_ToU4(pointer u2fstr,int countOrNeg1,int *faults);
Char u4_ToUc(pointer u4str,int countOrNeg1,int *faults);
Short u4_ToU2(pointer u4str,int countOrNeg1,int *faults);
	#define cc_inString(c,str) ((-1)!=cc_pos(c,str))
	#define cs_inString(key,str) ((-1)!=cs_pos(key,str))
	#define cs_sort strcmp
	#define file_lsType(path) file_typeCode(path,1)
	#define file_type(path)   file_typeCode(path,0)
	#define file_putc(os,cc)  fputc(cc,os)
	#define file_read(is,buf,nel)  fread( buf,1,nel,is)
	#define file_write(os,buf,nel) fwrite(buf,1,nel,os)
bool cc_isCap(int c);
bool cc_isLow(int c);
bool cc_isAlpha(int c);
bool cc_is09(int c);
bool cc_isWhite(int c);
int cc_toCap(int c);
int cc_toLow(int c);
int cc_pos(char c,const char *str);
int cc_posCap(char c,const char *str);
int cc_revPos(char c,const char *str);
int cc_count(char c,char *str);
double coda_strtod(const char *str,char **end);
float coda_strtof(const char *str,char **end);
uhuge coda_strtoull(const char *str,char **end,int base);
int $FORMAT34 coda_snprintf(char *buf,size_t size,const char *format,...);
bool cs_prefix(const char *key,const char *str);
bool cs_prefixCap(const char *key,const char *str);
void cs_copy(char *dest,const char *sour);
bool cs_exactCap(const char *str1,const char *str2);
int cs_pos(const char *key,const char *str);
int cs_posCap(const char *key,const char *str);
int4 cs_toInt4(const char *string);
double cs_toReal(const char *string);
char* cs_cap(char *str);
char* cs_low(char *str);
void cs_ccChange(char *str,char f,char t);
void cs_reverse(char *a);
int cs_rmc(char *a,char c);
int cs_sortCap(const char *s1,const char *s2);
bool cs_suffix(const char *key,const char *str);
bool cs_suffixCap(const char *key,const char *str);
void cs_rightTrim(char *str);
void cs_leftTrim(char *str);
void cs_trim(char *str);
huge file_size(char *path);
huge file_time(char *path);
int file_typeCode(char *path,bool reportlinks);
#endif

#if !(CODA_C_RAW & 2) && (_WIN32 || __APPLE__ || __linux__) /* CODA_C_RAW==2 SUPRESS */
	#include <stdlib.h>
	$DEPRECATED double strtod(const char *str,char **end);
	$DEPRECATED float  strtof(const char *str,char **end);
#endif

