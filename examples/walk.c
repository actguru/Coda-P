// Visit every object of a property list and print its path, class and value
// cc walk.c -lcoda-p -lcoda-c -o walk
// ./walk [file]

	#include <coda-p.h>

	static char *sample=
		"{ name:'Tea', cups:3, strong:false, when:null,\n"
		"  steps:[ 'boil', { wait:4.5 } ] }";

static void walk(Obj obj,char *path) {
	if (!obj || isa_JsonNull(obj)) printf("%s = null\n",path); // a null in an array is a NULL
	else if (isa_(obj,Dictionary)) {
		cleanC Pointer keys=Dictionary_AllKeysC(obj);
		for(int j=0;j<Dictionary_count(obj);++j) {
			char *key=keys[j];
			cleanO Char sub=Char_Fmax("%s/%s",path,key);
			walk(Dict_sub(obj,key),sub);
			}
		}
	else if (isa_(obj,Array)) {
		for(int j=0;j<Array_count(obj);++j) {
			cleanO Char sub=Char_Fmax("%s/%d",path,j);
			walk(Array_sub(obj,j),sub);
			}
		}
	else {
		cleanO Char text=obj_(ToString,obj);     // every other class has it
		printf("%s = %s (%s)\n",path,text,kindO(obj));
		}
	}

int main(int argc,char **argv) {
	cleanO Obj plist=( argc>1 ? CodaAny_Load(argv[1],0)
		: Json_FromBlock(cs_length(sample),sample,0) );
	if (!plist) { fprintf(stderr,"walk: %s\n",OError()); return(1); }
	walk(plist,"");
	return(0);
	}

/* OUTPUT:
/name = Tea (Char)
/cups = 3 (Huge)
/strong = false (Bool)
/when = null
/steps/0 = boil (Char)
/steps/1/wait = 4.5000000000000000e+00 (Real)
*/
