// Read settings from a file, with a default for each one that is missing or wrong
// cc settings.c -lcoda-p -lcoda-c -o settings
// ./settings [file]

	#include <coda-p.h>

	static char *sample=
		"name = \"web server\"\n"
		"port = 8080\n"
		"verbose = \"yes\"      # wrong, a string\n";

static void wrong(char *key,Obj obj,char *want) {
	fprintf(stderr,"setting '%s' is a %s, not a %s: using the default\n",key,kindO(obj),want);
	}

static huge get_int(Dict dict,char *key,huge value) {
	Obj obj=Dict_sub(dict,key); if (!obj) return(value);
	if (isa_(obj,Huge)) return(*(Huge)obj);     // integers always load as Huge
	wrong(key,obj,"number"); return(value);
	}

static bool get_bool(Dict dict,char *key,bool value) {
	Obj obj=Dict_sub(dict,key); if (!obj) return(value);
	if (isa_(obj,Bool)) return(*(Bool)obj);
	wrong(key,obj,"bool"); return(value);
	}

static char* get_string(Dict dict,char *key,char *value) {
	Obj obj=Dict_sub(dict,key); if (!obj) return(value);
	if (isa_(obj,Char)) return(obj);            // belongs to dict, do not free
	wrong(key,obj,"string"); return(value);
	}

int main(int argc,char **argv) {
	cleanO Obj plist=( argc>1 ? CodaAny_Load(argv[1],0)
		: Toml_FromBlock(cs_length(sample),sample,0) );
	if (!plist) { fprintf(stderr,"settings: %s\n",OError()); return(1); }
	if (!isa_(plist,Dictionary)) { fprintf(stderr,"settings: the top is a %s\n",kindO(plist)); return(1); }

	printf("name    = %s\n",  get_string(plist,"name","none"));
	printf("port    = %lld\n",get_int(   plist,"port",80));
	printf("timeout = %lld\n",get_int(   plist,"timeout",30));
	printf("verbose = %s\n",  get_bool(  plist,"verbose",false) ? "true" : "false");
	return(0);
	}

/* OUTPUT:
setting 'verbose' is a Char, not a bool: using the default
name    = web server
port    = 8080
timeout = 30
verbose = false
*/
