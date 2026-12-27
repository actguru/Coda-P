/* www.coda-c.com  coda-list.c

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
	#define QVersion	"4.4"

	#define CODA_C_RAW  1
	#include "./coda-p.h"

 	#include "./coda-p.h"

#if _WIN32
	#include <fcntl.h>
	#include <io.h>
#endif

void vi_about(bool junk);
void about(void);
void aboute(void);
void abouto(void);
huge cs_toHuge(const char* str);
Char obj_xmlTag(Obj obj);
Char obj_ToString(Obj obj);
Char obj_FromString(Obj obj,char *string);
void PList_Diag2Level2(Obj list,FILE *os,int maxlevel,bool sorted);
void PList_ShortJson(Obj list,FILE *os,int maxlevel,int maxarray,bool sorted);
Data stdin_read(void);

	typedef unsigned long long uhuge;

void vi_about(bool junk) {
	Msg_("About: coda-list (Version %s)",QVersion);
	Msg_("%s  (%s)","Coda-C Property List Utility",QWebsite);
	Msg_("-------------------------------------------------------");
	}

void about() {
	printf("\r\n\n");
	vi_about(0);
	printf("Format: coda-list [options or file] ...\n");
	printf("Options:\n");
	printf("    -h     About coda-list   ## Startup: filename=new.clist, Mode=Coda-C XML, /=<dict>\n");
	printf("    -he    About Encodings  ## arguments/commands are executed in order\n");
	printf("    -ho    About Objects    ## Note: + for flags unsets the flag\n");
	printf("\n");
	printf("    -w     Write the current file\n");
	printf("    -w:$   Write a file where '$' is the file name\n");
	printf("    -w:-   Write to <stdout>\n");
	printf("     $     Load a file where '$' is the file name\n");
	printf("     -     Load <stdin> (capture once, use many)\n");
	printf("    -f:$   Set the file name to '$'\n");
	printf("    +/%%=$  Set an object where '%%' is a Keypath and '$' is an Object\n");
	printf("    -/%%    Delete an object where '%%' is a Keypath\n");
	printf("\n");
	printf("    -v     Verbose(on): display processing messages ## +v (off)\n");
	printf("    -d     No display at end of arguments\n");
	printf("    -dn    Display at end of arguments, as JSON with long items cut\n");
	printf("    -dw    The same, if not written (default)\n");
	printf("    -dl    Display a list with object types at end of arguments\n");
	printf("    -da    Display Apple XML at end of arguments\n");
	printf("    -dc    Display Coda-C XML at end of arguments\n");
	printf("    -dj    Display JSON at end of arguments, never cut\n");
	printf("    -dy    Display YAML at end of arguments\n");
	printf("    -dt    Display TOML at end of arguments\n");
	printf("    -dx    Display NeXTSTEP text at end of arguments\n");
	printf("    -ds    Display C source at end of arguments\n");
	printf("    -l:#   Show the first # items of an array for -dn & -dw (10), -l:0 cuts nothing\n");
	printf("    -p:#   Show # levels for -dn, -dw & -dl (10)\n");
	printf("\n");
	printf("    -c     Display copyright and version information\n");
	printf("    -n     Output a newline\n");
	printf("    -i     Display info: filename, top object, & mode\n");
	printf("    -t     Test plist for all output formats\n");
	printf("    -q     Quit\n");

	printf("\n");
	}

void aboute() {
	printf("\r\n\n");
	vi_about(0);
	printf("Encoding Options:\n");
	printf("\n");
	printf("  Output File Formats\n");
	printf("    -ec  Serialize to Coda-C XML format (default)\n");
	printf("    -ea  Serialize to Apple XML format\n");
	printf("    -eb  Serialize to Apple Binary format\n");
	printf("    -ej  Serialize to JSON format\n");
	printf("    -ey  Serialize to YAML format\n");
	printf("    -et  Serialize to TOML format (the top must be a dict)\n");
	printf("    -ex  Serialize to NeXTSTEP text, as Xcode writes it (numbers become strings)\n");
	printf("    -es  Serialize to C source: a function that makes the plist (can not be loaded)\n");
	printf("         FILE.c gets the function FILE_plist(), use -es:$ for the name '$'\n");
	printf("    Note: A PList composed of a single data leaf will write raw data (not for -es)\n");
	printf("\n");
	printf("  Output Options (+ turns option off)\n");
	printf("    -pretty    Add spaces and new lines to JSON (+pretty)\n");
	printf("    -xhead     Do not Output XML Headers        (+xhead)\n");
	printf("    -xml1      Add new lines for leafs in XML   (+xml1)\n");
	printf("    -sorted    Sort Dictionary keys, also in the display (+sorted)\n");
	printf("    -noes      Do not escape slashes in JSON    (+noes)\n");
	printf("    -nocomp    Do not compress Binary output    (+nocomp)\n");
	printf("    -maxcomp   Maximize compression for Binary  (+maxcomp)\n");
	printf("    -html      Only escape / if </ for JSON     (+html)\n");
	printf("\n");
	printf("  Input Options\n");
printf("    -ini       Load the files that follow, and <stdin>, as INI. INI is not found from the contents\n");
printf("    +ini       Never load INI. By default only a file name that ends in .ini is loaded as INI\n");
printf("    -typed     INI: numbers, true and false get their own type; without it all are strings (+typed)\n");
	printf("    -strict    Follow each format's standard: JSON5 input, duplicate keys in XML and YAML,\n");
	printf("               and other extras are errors; no CF$ conversion of <uid>, <date>, & <data>\n");
	printf("    +strict    Load the extras, and convert the CF$ dictionaries (default)\n");
	printf("\n");
	}

void abouto() {
	printf("\r\n\n");
	vi_about(0);
	printf("Keypaths:\n");
	printf("    Reference an existing container by string or number for array\n");
	printf("    /key/0/key2/5\n");
	printf("  Assignments:\n");
	printf("    Use '+' to add array elements\n");
	printf("    /key/+\n");
	printf("\n");
	printf("New Object types:\n");
	printf("    array (a new container)\n");
	printf("    dict  (a new container)\n");
	printf("    true\n");
	printf("    false\n");
	printf("    null (for arrays, but not for all formats; adds nothing to a dictionary)\n");
	printf("    jsonnull (a null in a dictionary)\n");
	printf("    string:Green_Tea\n");
	printf("    int:12345  (or integer:)\n");
	printf("    uid:12345  (CF$UID)\n");
	printf("    date:1971-12-31T23:23:59Z\n");
	printf("    real:12.345\n");
	printf("    float:12.345\n");
	printf("    int128:67890:12345 (low:high)\n");
	printf("    data:BASE64.DATA.AAAA\n");
	printf("    datafile:Myfile.bin  (contents of file as Data)\n");
	printf("    textfile:Myfile.txt  (contents of file as Char)\n");
	printf("    ./FILE[:keypath] (component of plist file)\n");
	printf("    /FILE[:keypath]\n");
	printf("    :keypath (in current plist)\n");
	printf("    JSON  (a valid JSON5 string)\n");
	printf("\n");
	}

	typedef struct Self_ {
		Obj  plist;
		Char filename;
		Char funname;
		huge  filemode;
		huge  savemode;
		huge  datamode;
		int  display;
		int  verbose;
		int  nwrites;
		int  printlevel;
 		int  printarray;
		int  ini;
		Data stdinData;
		} *Self;

	static void init(Self self) {
		_ plist=newO(Dictionary);
		_ filename=Char_Value("new.clist");
		_ display=2;
		_ printlevel=EOF;
 		_ printarray=10;
		_ ini=EOF;
		_ savemode=0;
		_ filemode=PLIST_Coda_C;
		_ datamode=72;
		}

	static huge outflags(Self self) {
		return( ((_ filemode|_ savemode)&(~PLIST_ChunkMask)) | PList_chunk_set(_ datamode) );
		}

	#define inflags(self) ( outflags(self) & ~PLIST_FORMATS )

	static huge loadflags(Self self,char *file) {
		bool ini=(_ ini==EOF ? file && cs_suffixCap(".ini",file) : _ ini);
		return(inflags(self) | (ini ? PLIST_INI : 0));
		}

	static Obj savefile(Self self,char *file,huge flags) {
		if (!((flags&PLIST_CSource) && _ funname)) return CodaAny_save(file,_ plist,flags);
		return CSource_save(file,_ plist,_ funname,flags&~PLIST_CSource);
		}

	static Obj savestream(Self self,Obj stream,huge flags) {
		if (!(flags&PLIST_CSource)) return CodaAny_toStream(stream,_ plist,flags);
		cleanO Char name=(_ funname ? keepO(_ funname) : CSource_funName(_ filename));
		return CSource_toStream(stream,_ plist,name,flags&~PLIST_CSource);
		}

	static void fini(Self self) {
		if (_ display==2) _ display=(_ nwrites?0:1);
		if (_ display) {
			huge sorted=(_ savemode & PLIST_SortKeys);
			if (_ display==3) {
				if (!CodaP_toStream(stdout,_ plist,PLIST_Apple|PLIST_NoEncoding|PLIST_NoDoctype|sorted))
					Quit_("Error: %s",OError());
				}
			ei (_ display==4) {
				if (!CodaP_toStream(stdout,_ plist,PLIST_Json|JSON_Pretty|JSON_NoEscapeSlash|sorted))
					Quit_("Error: %s",OError());
				}
			ei (_ display==5) {
				if (!CodaP_toStream(stdout,_ plist,PLIST_Coda_C|PLIST_NoEncoding|PLIST_NoDoctype|sorted))
					Quit_("Error: %s",OError());
				}
			ei (_ display==10) PList_Diag2Level2(_ plist,stdout,(_ printlevel<0 ? 10 : _ printlevel),sorted!=0);
			ei (_ display>5) {
				huge modes[]={ PLIST_Yaml, PLIST_Toml, PLIST_NextStep, PLIST_CSource };
				if (!savestream(self,stdout,modes[_ display-6]|sorted))
					Quit_("Error: %s",OError());
				}
			else PList_ShortJson(_ plist,stdout,_ printlevel,_ printarray,sorted!=0);
			}
		}

	static void testplist(Self self) {
		huge modea[]={ PLIST_Coda_C, PLIST_Apple, PLIST_Binary, PLIST_Json, PLIST_Yaml, PLIST_Toml,
			PLIST_NextStep, PLIST_CSource, 0 };
		Char modes[]={"Coda-C XML", "Apple XML", "Apple Binary", "JSON", "YAML", "TOML",
			"NeXTSTEP", "C source", 0 };
		for(int j=0;modea[j];++j) {
			printf("Testing %12.12s: ",modes[j]);
			cleanO FileMem sink=FileMem_Open(0);
			if (!sink) Quit_("%s; FileMem_Open(0) Error?",__func__);
			if (!savestream(self,sink,PLIST_ObjectStream | modea[j] |
					(PLIST_Stricter & outflags(self)) ))
				 printf("%s\n",OError());
			else printf("*** OK ***\n");
			}
		}

	static void writeplist(Self self,char *file) {
		if (isa_(_ plist,Data) && !(_ filemode&PLIST_CSource)) {
			if (_ verbose) Msg_("Saving Raw Data to: %s",(file ? file : "<stdout>"));
			FILE *os=( file ? fopen(file,"wb") : stdout);
			if (!os && file) Quit_("*** can't save Data to: (%s).",file);
			int size=sizeO(_ plist);
			bool bad=(file_write(os,_ plist,size)!=(size_t)size);
			if (file ? fclose(os) : fflush(os)) bad=1;
			if (bad) Quit_("*** failed write of Data to: (%s).",(file ? file : "<stdout>"));
			}
		else {
			if (file) {
				if (!*file) Quit_("%s; no filename?",__func__);
				if (_ verbose) Msg_("Saving.: %s",file);
				if (!savefile(self,file,outflags(self)))
					Quit_("*** can't save file(%s) [%s].",file,OError());
				}
			  else {
				if (_ verbose) Msg_("Saving.: %s","<stdout>");
				if (!savestream(self,stdout,outflags(self)))
					Quit_("*** failed write to stdout [%s].",OError());
				if (fflush(stdout)) Quit_("*** failed write to stdout.");
				}
			}
		++_ nwrites;
		}

	static void setitem(Self self,char *str) ;
	static void delitem(Self self,char *str) ;

	static void loadfile(Self self,char *file) {
		if (_ verbose) Msg_("Loading: %s",file);
		freeO(_ plist);    _ plist=CodaAny_Load(file,loadflags(self,file));
		if (!_ plist) Quit_("*** can't load file(%s) [%s].",file,OError());
						   _ filemode=PList_lastLoadType();
		freeO(_ filename); _ filename=Char_Value(file);
		}

	static void loadstdin(Self self) {
		if (!_ stdinData) {
			if (_ verbose) Msg_("Loading: %s","<stdin>");
			_ stdinData=stdin_read();
			}
		freeO(_ plist); _ plist=CodaAny_FromBlock(sizeO(_ stdinData),_ stdinData,loadflags(self,0));
		if (!_ plist) Quit_("*** can't load file(%s) [%s].","<stdin>",OError());
		                   _ filemode=PList_lastLoadType();
		freeO(_ filename); _ filename=Os("stdin.clist");
		}

 int main(int argc,char **args) {
	#if _WIN32
		_setmode(_fileno(stdin),_O_BINARY); _setmode(_fileno(stdout),_O_BINARY);
	#endif
	if (argc==1) { about(); return(0); }

	Self self=alocS(sizeat(Self));
	init(self);
	for(int j=1;j<argc;++j) { char *arg=args[j];
		if (cs_exactCap("-h",arg)) about();
		ei (cs_exact("-v",arg))  _ verbose=1;
		ei (cs_exact("+v",arg))  _ verbose=0;

		ei (cs_exact("-he",arg))  aboute();
		ei (cs_exact("-ho",arg))  abouto();
		ei (cs_exact("-ec",arg))  _ filemode=PLIST_Coda_C;
		ei (cs_exact("-ea",arg))  _ filemode=PLIST_Apple;
		ei (cs_exact("-eb",arg))  _ filemode=PLIST_Binary;
		ei (cs_exact("-ej",arg))  _ filemode=PLIST_Json;
		ei (cs_exact("-ey",arg))  _ filemode=PLIST_Yaml;
		ei (cs_exact("-et",arg))  _ filemode=PLIST_Toml;
		ei (cs_exact("-ex",arg))  _ filemode=PLIST_NextStep;
		ei (cs_exact("-es",arg))  _ filemode=PLIST_CSource;
		ei (cs_prefix("-es:",arg)) {
			_ filemode=PLIST_CSource;
			freeO(_ funname); _ funname=Char_Value(arg+4);
			}

		ei (cs_exact("-e:apple",arg))  { _ filemode=PLIST_Apple; _ savemode=PLIST_NL4Leafs; _ datamode=52; }
		ei (cs_exact("-e:itunes",arg)) { _ filemode=PLIST_Apple; _ savemode=PLIST_ITUNES;   _ datamode=52; }
		ei (cs_prefix("-p:",arg)) {
			_ printlevel=cs_toInt4(arg+3);
			if (_ printlevel<0 || _ printlevel>100) _ printlevel=10;
			}
		ei (cs_prefix("-l:",arg)) {
			char *cp=arg+3;
			if (!*cp || cs_length(cp)>9) Quit_("*** bad number of items(%s)?",arg);
			for(int k=0;cp[k];++k) if (cp[k]<'0' || cp[k]>'9') Quit_("*** bad number of items(%s)?",arg);
			_ printarray=cs_toInt4(cp);
			}
		ei (cs_prefix("-S",arg)) { _ savemode=cs_toHuge(arg+2); }
		ei (cs_prefix("-D",arg)) { _ datamode=cs_toHuge(arg+2); }

		ei (cs_exact("-pretty",arg))    _ savemode |=  JSON_Pretty;
		ei (cs_exact("+pretty",arg))    _ savemode &= ~JSON_Pretty;
		ei (cs_exact("-xhead",arg))     _ savemode |=  (PLIST_NoEncoding|PLIST_NoDoctype);
		ei (cs_exact("+xhead",arg))     _ savemode &= ~(PLIST_NoEncoding|PLIST_NoDoctype);
		ei (cs_exact("-xml1",arg))      _ savemode |=  PLIST_NL4Leafs;
		ei (cs_exact("+xml1",arg))      _ savemode &= ~PLIST_NL4Leafs;
		ei (cs_exact("-sorted",arg))    _ savemode |=  PLIST_SortKeys;
		ei (cs_exact("+sorted",arg))    _ savemode &= ~PLIST_SortKeys;
		ei (cs_exact("-strict",arg))    _ savemode |=  PLIST_Strict;
		ei (cs_exact("+strict",arg))    _ savemode &= ~PLIST_Strict;
		ei (cs_exact("-ini",arg))       _ ini=1;
		ei (cs_exact("+ini",arg))       _ ini=0;
		ei (cs_exact("-typed",arg))     _ savemode |=  INI_Typed;
		ei (cs_exact("+typed",arg))     _ savemode &= ~INI_Typed;
		ei (cs_exact("-noes",arg))      _ savemode |=  JSON_NoEscapeSlash;
		ei (cs_exact("+noes",arg))      _ savemode &= ~JSON_NoEscapeSlash;

		ei (cs_exact("-nocomp",arg))    _ savemode |=  BINARY_NoComp;
		ei (cs_exact("+nocomp",arg))    _ savemode &= ~BINARY_NoComp;
		ei (cs_exact("-maxcomp",arg))   _ savemode |=  BINARY_MaxComp;
		ei (cs_exact("+maxcomp",arg))   _ savemode &= ~BINARY_MaxComp;

		ei (cs_exact("-html",arg))      _ savemode |=  JSON_HTML;
		ei (cs_exact("+html",arg))      _ savemode &= ~JSON_HTML;
		ei (cs_exact("-nelf",arg))      _ savemode |=  JSON5_NoEscLF;
		ei (cs_exact("+nelf",arg))      _ savemode &= ~JSON5_NoEscLF;

		ei (cs_exact("-c",arg)) {
			vi_about(0);
			codac_versions();
			}
		ei (cs_prefix("+/",arg)) setitem(self,arg+1);
		ei (cs_prefix("-/",arg)) delitem(self,arg+1);
		ei (cs_exact("-w",arg))  writeplist(self,_ filename);
		ei (cs_exact("-w:-",arg)) writeplist(self,0);
		ei (cs_prefix("-w:",arg)) writeplist(self,arg+3);
		ei (cs_prefix("-f:",arg)) { freeO(_ filename); _ filename=Char_Value(arg+3); }
		ei (cs_prefix("-i",arg))  {
			printf(">>> file: %s, top: %s, mode: 0x%16llx\n",_ filename,kindO(_ plist),(uhuge)outflags(self));
			}

		ei (cs_exact("-d",arg))  _ display=0;
		ei (cs_exact("-dn",arg)) _ display=1;
		ei (cs_exact("-dw",arg)) _ display=2;
		ei (cs_exact("-da",arg)) _ display=3;
		ei (cs_exact("-dj",arg)) _ display=4;
		ei (cs_exact("-dc",arg)) _ display=5;
		ei (cs_exact("-dy",arg)) _ display=6;
		ei (cs_exact("-dt",arg)) _ display=7;
		ei (cs_exact("-dx",arg)) _ display=8;
		ei (cs_exact("-ds",arg)) _ display=9;
		ei (cs_exact("-dl",arg)) _ display=10;

		ei (cs_exact("-n",arg))  printf("\n");
		ei (cs_exact("-",arg))   loadstdin(self);
		ei (cs_exact("-t",arg))  testplist(self);
		ei (cs_exact("-q",arg))  break;

		ei (cs_prefix("-",arg)) Quit_("*** unknown argument(%s)?",arg);
		ei (cs_prefix("+",arg)) Quit_(">>> unknown argument(%s)?",arg);
		else loadfile(self,arg);
		}
	fini(self);
	if (fflush(stdout) || ferror(stdout)) Quit_("*** failed write to stdout.");

	freeO(_ plist); _ plist=0;
	freeO(_ filename); _ filename=0;
	freeO(_ funname); _ funname=0;
	freeO(_ stdinData); _ stdinData=0;

	return(0);
	}

	static int driveLen(char *str) {
	#if _WIN32
		if (cc_isAlpha(*str) && str[1]==':' && str[2] && cc_inString(str[2],"/\\")) return(2);
	#endif
		return(0);
		}

		static Obj getref(char *str,Obj root);

	static Obj makeobject(Self self,char *str) {
		Obj obj=0; char *key=0;
		if (cs_exact("array",str)) obj=newO(Array);
		ei (cs_exact("dict",str)) obj=newO(Dictionary);
		ei (cs_exact("true",str)) obj=Bool_Value(1);
		ei (cs_exact("false",str)) obj=Bool_Value(0);
		ei (cs_prefix((key="string:"),str)) obj=Char_Value(str+cs_length(key));
		ei (cs_prefix((key="integer:"),str)) {
			obj=obj_FromString(Class_Huge,str+cs_length(key));
			if (!obj) Quit_("Bad Huge value: %s",OError());
			}
		ei (cs_prefix((key="int:"),str)) {
			obj=obj_FromString(Class_Huge,str+cs_length(key));
			if (!obj) Quit_("bad Huge value: %s",OError());
			}
		ei (cs_prefix((key="uid:"),str)) {
			obj=obj_FromString(Class_HugeUID,str+cs_length(key));
			if (!obj) Quit_("bad HugeUID value: %s",OError());
			}
		ei (cs_prefix((key="date:"),str)) {
			obj=obj_FromString(Class_DateString,str+cs_length(key));
			if (!obj) Quit_("bad DateString value: %s",OError());
			}
		ei (cs_prefix((key="real:"),str)) {
			obj=obj_FromString(Class_Real,str+cs_length(key));
			if (!obj) Quit_("bad Real value: %s",OError());
			}

		ei (cs_prefix((key="float:"),str)) {
			obj=obj_FromString(Class_Float,str+cs_length(key));
			if (!obj) Quit_("bad Float value: %s",OError());
			}

		ei (cs_prefix((key="int128:"),str)) {
			char *cp=str+cs_length(key);
			int pos=cc_pos(':',cp);
				if (pos==EOF) Quit_("*** object:int128 w/o ':' seperator for 2nd/high huge?");
				cleanO Char temp=Char_Value(cp);
				temp[pos]=0; cp=temp+pos+1;
			Huge hhh=newOC(Huge,2);
				hhh[0]=cs_toHuge(temp);
				hhh[1]=cs_toHuge(cp);
			obj=hhh;
			}

		ei (cs_prefix((key="data:"),str)) {
			obj=obj_FromString(Class_Data,str+cs_length(key));
			if (!obj) Quit_("bad Data: %s",OError());
			}
		ei (cs_prefix((key="datafile:"),str)) {
			char *path=str+cs_length(key);
			obj=Data_FromFile(path);
			if (!obj) Quit_("can't load file(%s): %s",path,OError());
			}

		ei (cs_prefix((key="textfile:"),str)) {
			char *path=str+cs_length(key);
			cleanO Data ooo=Data_FromFile(path);
			if (!ooo) Quit_("can't load file(%s): %s",path,OError());
			int size=sizeO(ooo);
			obj=newOC(Char,size+1);
			cs_blockCopy(obj,ooo,size);
			}

		ei (cs_exact("null",str)) obj=0;
		ei (cs_exact("jsonnull",str)) obj=JsonNull_Value();

		ei (cs_prefix((key="keyword:"),str)) {
			char *cp=str+cs_length(key);
			int pos=cc_pos(':',cp);
				if (pos==EOF) Quit_("*** object:keyword w/o ':' seperator for 'word'?");
				cleanO Char temp=Char_Value(cp);
				temp[pos]=0; cp=temp+pos+1;
			cleanO Obj ooo=makeobject(self,cp);
			obj=Keyword_Value(temp,ooo);
			}

		ei (cc_inString(*str,"./") || driveLen(str)) {
			cleanO Char file=Char_Value(str);
			int skip=driveLen(file),pos=cc_pos(':',file+skip); char *cp=0;
				if (pos!=EOF) { pos+=skip; file[pos]=0; cp=file+pos+1; }
			cleanO Obj pl2=CodaAny_Load(file,loadflags(self,file));
			if (!pl2) Quit_("*** can't load secondary file(%s) [%s].",file,OError());
			if (!cp) obj=keepO(pl2);
			  else {
				obj=getref(cp,pl2);
				if (!obj) Quit_("*** invalid file(%s) ref(%s)?",file,cp);
				keepO(obj);
				}
			}
		ei (*str==':') {
			obj=getref(str+1,_ plist);
			if (!obj) Quit_("*** invalid reference(%s)?",str+1);
			keepO(obj);
			}
		else {
			obj=CodaP_FromBlock(cs_length(str),str,inflags(self));
			if (!obj) Quit_("*** unknown object(%s) Error: %s",str,OError());
			}
		return(obj);
		}

	static Obj getwhere(Array list,int getobj,Obj root,char *diagpath) {
		int nel=Array_count(list);
		if (nel<=0) Quit_("*** getwhere; with empty array?");
		Obj where=root;
		for(int j=0;j<(getobj?nel:nel-1);++j) {
			Obj next=0; Char item=Array_sub(list,j);
			if (isa_(where,Dictionary)) next=Dict_sub(where,item);
			ei (isa_(where,Array)) {
				int cc=(*item);
				if (cc<'0' || cc>'9') Quit_("*** where; indexing array w/o bad value(%s)",item);
				int inx=cs_toInt4(item);
				int nnn=Array_count(where);
				if (inx<0 || inx>=nnn) Quit_("*** where; bad array index(%d).",inx);
				next=Array_sub(where,inx);
				}
			ei (isa_(where,Keyword)) {
				if (!cs_exact("0",item)) Quit_("*** where; indexing keyword bad value(%s), use: '0'",item);
				next= ((Keyword)where)->item;
				}
			if (getobj && j==nel-1) return(next);
			if (!next) Quit_("*** where; invalid path? (%s)",diagpath);
			ei (isa_(next,Dictionary)) ;
			ei (isa_(next,Array)) ;
			ei (isa_(next,Keyword)) ;
			else Quit_("*** where; path to non-container? (%s)",diagpath);
			where=next;
			}
		return(where);
		}

	static Obj getref(char *str,Obj root) {
		if (cs_exact("/",str)) return(root);
		if (*str!='/') Quit_("*** getref; bad component(%s) must start with slash.",str);
		cleanO Array list=Char_Split(str+1,"/");
		return getwhere(list,1,root,str);
		}

	static void setitem(Self self,char *str) {
		int pos=cc_pos('=',str);
			if (pos==EOF) Quit_("*** '+' command w/o '=' (%s)",str);
		cleanO Char temp=Char_Value(str);
		temp[pos]=0; char *val=temp+pos+1;
		Obj obj=makeobject(self,val);
		if (cs_exact("/",temp)) { freeO(_ plist); _ plist=obj; return; }
		if (*temp!='/') Quit_("*** setitem; bad component(%s) must start with slash.",temp);
		cleanO Array list=Char_Split(temp+1,"/");
		int nel=Array_count(list);
		Obj where=getwhere(list,0,_ plist,temp);
		Char last=Array_sub(list,nel-1);
		if (isa_(where,Dictionary)) {
			if (_ verbose && !obj)
				Msg_("--- null adds no key(%s) to a dictionary, use jsonnull ---",last);
			Dict_take(where,last,obj);
			}
		ei (isa_(where,Array)) {
			int nnn=Array_count(where);
			int cc=(*last);
			int inx=cs_toInt4(last);
			if (cc=='+') inx=nnn;
			ei (cc<'0' || cc>'9') Quit_("*** indexing array w/o bad value(%s)",last);
			if (inx<0 || inx>nnn) Quit_("*** bad array index(%d).",inx);
			ei (inx==nnn) Array_addObject(where,obj);
			else Array_replaceAt(where,inx,obj);
			freeO(obj);
			}
		ei (isa_(where,Keyword)) {
			if (!cs_exact("0",last)) Quit_("*** Keyword index is not '0'(%s).",last);
			Keyword kkk=where;
				freeO(kkk->item); kkk->item=obj;
			}
		else Quit_("*** assignment ref is not a container: dict,array,keyword(%s).",temp);
		}

	static void delitem(Self self,char *str) {
		if (cs_exact("/",str)) { freeO(_ plist); _ plist=newO(Dictionary); return; }
		if (*str!='/') Quit_("*** delitem; bad component(%s) must start with slash.",str);
		cleanO Array list=Char_Split(str+1,"/");
		int nel=Array_count(list);
		Obj where=getwhere(list,0,_ plist,str);
		Char last=Array_sub(list,nel-1);
		if (isa_(where,Dictionary)) {
			if (_ verbose && !Dict_sub(where,last))
				Msg_("--- can't remove undefined key(%s)? ---",last);
			Dictionary_removeKey(where,last);
			}
		ei (isa_(where,Array)) {
			int nnn=Array_count(where);
			int cc=(*last);
			int inx=cs_toInt4(last);
			if (cc<'0' || cc>'9') Quit_("*** delitem; indexing array w/o bad value(%s)",last);
			if (inx<0 || inx>=nnn) Quit_("*** delitem; bad array index(%d).",inx);
			Array_removeAt(where,inx);
			}
		ei (isa_(where,Keyword)) {
			Quit_("*** you can't remove Keyword's item, just remove the Keyword.");
			}
		else Quit_("*** referencing non-container: dict,array,keyword(%s)?",str);
		}

huge cs_toHuge(const char* str) {
	if (!str) return(0);
	cleanO Char ccc=Char_Value(str);
	cs_trim(ccc);
	if (cs_prefix("0x",ccc)) return strtoll(ccc+2,0,16);
	return strtoll(ccc,0,10);
	}

	void Version_register(char *key,char *text);

static __attribute__((constructor)) void codalist_boot() {
	Version_register(
	"coda-list",
	Os(QVersion ", " QWebsite ", Copyright (c) " QCopyYears "  Stephen M. Jones, Affero GPL 3."
	"\000"));
	}

Char obj_xmlTag(Obj obj) {
	if (!OResponds(obj,xmlTag)) OAbort("object does not respond to 'xmlTag'.");
	return obj_(xmlTag,obj);
	}

Char obj_ToString(Obj obj) {
	if (!OResponds(obj,ToString)) OAbort("object does not respond to 'ToString'.");
	return obj_(ToString,obj);
	}

Char obj_FromString(Obj obj,char *string) {
	if (!OResponds(obj,FromString)) OAbort("object does not respond to 'FromString'.");
	return obj_(FromString,obj,string);
	}

	static void indentos(FILE *os,int indent) {
		int j; for(j=0;j<indent && j<20;++j) { fprintf(os,"\t"); }
		}

	static void printLeaf(void* obj,FILE *os) {
		if (!obj) { fprintf(os,"(Null)\n"); return; }
		char *kind=obj_xmlTag(obj);
		cleanO Char aa=(kind ? ToContainer(obj) : Os("(JsonNull)"));
			if (!kind) kind=Os("Void");
		char *quots=""; if (cs_exact("string",kind)) quots="\"";
		int maxlen=60;
		if (cs_length(aa)<=maxlen)
			 fprintf(os,"%s%s%s\n",quots,aa,quots);
		else fprintf(os,"%s%.*s...%s\n",quots,maxlen,aa,quots);
		}

		 Char Dictionary_get_name(Dictionary self);
		 Char Array_get_name(Array self);
	static void plistPrint1(void* container,FILE *os,int indent,int maxlevel,bool sorted) ;
	static void* printItem(void *obj,FILE *os,int isArray,int indent,int maxlevel,bool sorted) {
		if (isa_(obj,Dictionary)) {
			Char name=Dictionary_get_name(obj); if (!name) name="";
			fprintf(os,"<%s[%d]>%s\n","dict",Dictionary_get_count(obj),name);
			if (indent+1<maxlevel) plistPrint1(obj,os,indent+1,maxlevel,sorted);
			}
		ei (isa_(obj,Array)) {
			Char name=Array_get_name(obj); if (!name) name="";
			if (Array_isaSet(obj)) name="CF$Set";
			fprintf(os,"<%s[%d]>%s\n","array",Array_get_count(obj),name);
			if (indent+1<maxlevel) plistPrint1(obj,os,indent+1,maxlevel,sorted);
			}
		else printLeaf(obj,os);
		return("OK");
		}

	static void plistPrint1(void* container,FILE *os,int indent,int maxlevel,bool sorted) {
		int isDict =isa_(container,Dictionary);
		int isArray=isa_(container,Array);
		if (!isDict && !isArray) { indentos(os,indent); printLeaf(container,os); return; }

		if (isArray) {
			int nel=Array_count(container);
			for(int j=0;j<nel;++j) {
				indentos(os,indent);
				void *obj=Array_subInt(container,j);
				printItem(obj,os,isArray,indent,maxlevel,sorted);
				}
			}
		else	{
			int nel=Dictionary_count(container);
			cleanC Pointer vector=Dictionary_AllKeysC(container);
			if (sorted) pointer_sort2(vector,nel,strcmp);
			for(int j=0;j<nel;++j) { char *cp=vector[j];
				indentos(os,indent);
				fprintf(os,"%s=",cp);
				Obj obj=Dictionary_subKey(container,cp);
				if (!obj) Quit_("%s; can't find key?",__func__);
				printItem(obj,os,isArray,indent,maxlevel,sorted);
				}
			}
		}

void PList_Diag2Level2(Obj list,FILE *os,int maxlevel,bool sorted) {
	plistPrint1(list,os,0,maxlevel,sorted);
	}

	enum { SHOW_STRING=60, SHOW_BASE64=20, SHOW_KEYS=50, SHOW_LEVELS=10, SHOW_LINE=80,
		SHOW_ALL=0x7FFFFFFF, SHOW_ALLLEVELS=100 };

	typedef struct Show_ {
		FILE *os;
		int  maxstring,maxdata,maxkeys,maxitems,maxlevel;
		bool sorted;
		} *Show;

	static int showChar(int cc,FILE *os) {
		static char from[]="\"\\\n\t\r\f\b", to[]="\"\\ntrfb";
		char *ee=(cc ? strchr(from,cc) : 0);
		if (ee)      return fprintf(os,"\\%c",to[ee-from]);
		if (cc<32)   return fprintf(os,"\\u%04X",cc);
		return fputc(cc,os);
		}

	static void showString(Show self,char *str,bool top) {
		int faults=0,total=uc_scan(str,-1,-1,0,&faults);
		if (faults) {
			fprintf(_ os,"<not UTF-8 \"");
			int size=cs_length(str),nn=(size>_ maxstring ? _ maxstring : size);
			for(int j=0;j<nn;++j) { int cc=str[j]&0xFF;
				if (cc<0x80) showChar(cc,_ os); else fprintf(_ os,"\\x%02X",cc);
				}
			fprintf(_ os,"\"");
			if (nn<size) fprintf(_ os,"... %d more bytes",size-nn);
			fprintf(_ os,">");
			return;
			}
		bool cut=(total>_ maxstring);
		int bytes=(cut ? uc_count(str,_ maxstring) : cs_length(str));
		if (cut && top) fprintf(_ os,"<");
		fprintf(_ os,"\"");
		for(int j=0;j<bytes;++j) {
			if (0==strncmp(str+j,"\xF4\x8F\xBF\xBF",4)) { fprintf(_ os,"\\u0000"); j+=3; }
			else showChar(str[j]&0xFF,_ os);
			}
		fprintf(_ os,"\"");
		if (cut) fprintf(_ os,"... %d more%s",total-_ maxstring,(top?">":""));
		}

	static void showData(Show self,Data data) {
		enum { CHUNK=48 };
		int size=sizeO(data);
		bool cut=(size>_ maxdata);
		int nn=(cut ? _ maxdata : size);
		fprintf(_ os,"{\"CF$Data\":\"");
		for(int j=0;j<nn;j+=CHUNK) {
			char buf[CHUNK*2];
			int len=Data_base64encode(buf,sizeof(buf),(char *)data+j,(nn-j<CHUNK ? nn-j : CHUNK),1);
			fprintf(_ os,"%.*s",len,buf);
			}
		fprintf(_ os,"\"");
		if (cut) fprintf(_ os,"... %d bytes",size);
		fprintf(_ os,"}");
		}

	static Char showNumber(Obj obj) {
		if (!obj || isa_JsonNull(obj)) return Char_Value("null");
		if (isa_(obj,HugeUID)) return(0);
		if (isa_(obj,Bool) || isa_(obj,Huge)) return obj_ToString(obj);
		if (isa_(obj,Real)) {
			double value=*(Real)obj; char buf[64];
			if (value-value!=0) return(0);
			for(int j=15;j<=17;++j) {
				coda_snprintf(buf,sizeof(buf),"%.*g",j,value);
				if (coda_strtod(buf,0)==value) break;
				}
			return Char_Value(buf);
			}
		return(0);
		}

	static void showItem(Show self,Obj obj,int level) ;

	static void showLeaf(Show self,Obj obj,int level) {
		cleanO Char number=showNumber(obj);
		if (number) fprintf(_ os,"%s",number);
		ei (isa_(obj,HugeUID))    fprintf(_ os,"{\"CF$UID\":%lld}",*(HugeUID)obj);
		ei (isa_(obj,DateString)) fprintf(_ os,"{\"CF$Date\":\"%s\"}",(char *)obj);
		ei (isa_(obj,Char))       showString(self,obj,level==0);
		ei (isa_(obj,Data))       showData(self,obj);
		ei (isa_(obj,Real))       fprintf(_ os,"<Real %g>",*(Real)obj);
		ei (isa_(obj,Float))      fprintf(_ os,"<Float %.9g>",*(Float)obj);
		ei (isa_(obj,Keyword)) {
			fprintf(_ os,"<Keyword ");
			showString(self,((Keyword)obj)->word,0);
			fprintf(_ os," : ");
			if (level<_ maxlevel) showItem(self,((Keyword)obj)->item,level+1);
			else fprintf(_ os,"...");
			fprintf(_ os,">");
			}
		else fprintf(_ os,"<%s>",kindO(obj));
		}

	static void showIndent(Show self,int level) { fprintf(_ os,"\n%*s",level*2,""); }

	static bool showOnOneLine(Array array,int nshow) {
		int width=0;
		for(int j=0;j<nshow;++j) {
			cleanO Char number=showNumber(Array_subInt(array,j));
			if (!number) return(0);
			width+=cs_length(number)+2;
			if (width>SHOW_LINE) return(0);
			}
		return(1);
		}

	static void showArray(Show self,Array array,int level) {
		int nel=Array_count(array);
		if (!nel) { fprintf(_ os,"[]"); return; }
		if (level>=_ maxlevel) { fprintf(_ os,"[... %d item%s]",nel,(nel==1?"":"s")); return; }
		int nshow=(nel>_ maxitems ? _ maxitems : nel);
		bool line=showOnOneLine(array,nshow);
		fprintf(_ os,"[");
		for(int j=0;j<nshow;++j) {
			if (j) fprintf(_ os,(line?", ":","));
			if (!line) showIndent(self,level+1);
			showItem(self,Array_subInt(array,j),level+1);
			}
		if (nshow<nel) {
			fprintf(_ os,(line?", ":","));
			if (!line) showIndent(self,level+1);
			fprintf(_ os,"... %d more",nel-nshow);
			}
		if (!line) showIndent(self,level);
		fprintf(_ os,"]");
		}

	static void showDict(Show self,Dictionary dict,int level) {
		int nel=Dictionary_count(dict);
		if (!nel) { fprintf(_ os,"{}"); return; }
		if (level>=_ maxlevel) { fprintf(_ os,"{... %d key%s}",nel,(nel==1?"":"s")); return; }
		int nshow=(nel>_ maxkeys ? _ maxkeys : nel);
		cleanC Pointer vector=Dictionary_AllKeysC(dict);
		if (_ sorted) pointer_sort2(vector,nel,strcmp);
		fprintf(_ os,"{");
		for(int j=0;j<nshow;++j) { char *cp=vector[j];
			if (j) fprintf(_ os,",");
			showIndent(self,level+1);
			showString(self,cp,0);
			fprintf(_ os," : ");
			showItem(self,Dictionary_subKey(dict,cp),level+1);
			}
		if (nshow<nel) {
			fprintf(_ os,",");
			showIndent(self,level+1);
			fprintf(_ os,"... %d more",nel-nshow);
			}
		showIndent(self,level);
		fprintf(_ os,"}");
		}

	static void showItem(Show self,Obj obj,int level) {
		if (isa_(obj,Dictionary)) showDict(self,obj,level);
		ei (isa_(obj,Array))      showArray(self,obj,level);
		else                      showLeaf(self,obj,level);
		}

void PList_ShortJson(Obj list,FILE *os,int maxlevel,int maxarray,bool sorted) {
	struct Show_ show={ os, SHOW_STRING, SHOW_BASE64/4*3, SHOW_KEYS, maxarray, SHOW_LEVELS, sorted };
	if (!maxarray) {
		show.maxstring=show.maxdata=show.maxkeys=show.maxitems=SHOW_ALL;
		show.maxlevel=SHOW_ALLLEVELS;
		}
	if (maxlevel>=0) show.maxlevel=(maxlevel<1 ? 1 : maxlevel);
	showItem(&show,list,0);
	fprintf(os,"\n");
	}

Data stdin_read() {

	cleanO FileMem fff=FileMem_Open(0);
	if (!fff) Quit_("%s; FileMem_Open(0) Error?",__func__);

	while(1) {
		char buffer[4096];
		int ret=file_read(stdin,buffer,sizeof(buffer));
		if (ret<1) break;
		if (obj_(oWrite,fff,buffer,ret)<0) break;
		}

	Data data=FileMem_ToData(fff);
	if (!data) Quit_("%s; FileMem_ToData() Error?",__func__);

	return(data);
	}

