// Convert a property list: any format in (INI only by its suffix), the format of the new file's suffix out
// cc convert.c -lcoda-p -lcoda-c -o convert
// ./convert settings.yaml settings.json

	#include <coda-p.h>

	static struct { char *suffix; uhuge flags; } formats[]={
		{ ".plist",  PLIST_Apple },
		{ ".coda",   PLIST_Coda_C },
		{ ".bplist", PLIST_Binary },
		{ ".json",   PLIST_Json|JSON_Pretty },
		{ ".yaml",   PLIST_Yaml },
		{ ".yml",    PLIST_Yaml },
		{ ".toml",   PLIST_Toml },
		{ ".pbxproj",PLIST_NextStep },
		{ ".c",      PLIST_CSource },
		};

static uhuge flags_forFile(char *file) {
	char *dot=strrchr(file,'.'); if (!dot) return(0);
	for(size_t j=0;j<sizeof(formats)/sizeof(*formats);++j)
		if (cs_exact(dot,formats[j].suffix)) return(formats[j].flags);
	return(0);
	}

int main(int argc,char **argv) {
	if (argc!=3) { fprintf(stderr,"usage: convert <from> <to>\n"); return(2); }
	uhuge flags=flags_forFile(argv[2]);
	if (!flags) { fprintf(stderr,"%s: which format is that?\n",argv[2]); return(2); }

	char *dot=strrchr(argv[1],'.');
	bool ini=(dot && cs_exact(dot,".ini"));   // INI is never found from the contents
	cleanO Obj plist=CodaAny_Load(argv[1],ini ? PLIST_INI : 0);
	if (!plist) { fprintf(stderr,"%s: %s\n",argv[1],OError()); return(1); }
	if (!CodaAny_save(argv[2],plist,flags)) { fprintf(stderr,"%s: %s\n",argv[2],OError()); return(1); }
	return(0);
	}
