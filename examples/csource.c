// Turn a property list into C source, to build defaults into a program
// cc csource.c -lcoda-p -lcoda-c -o csource
// ./csource > defaults.c

	#include <coda-p.h>

	static char *json="{ color:'blue', size:12, fonts:['Menlo','Courier'] }";

int main() {
	cleanO Obj plist=Json_FromBlock(cs_length(json),json,0);
	if (!plist) { fprintf(stderr,"json: %s\n",OError()); return(1); }
	if (!CSource_toStream(stdout,plist,"defaults",0)) { fprintf(stderr,"csource: %s\n",OError()); return(1); }
	return(0);
	}

/* Compile defaults.c into your program, which then needs no file to load:

	Obj defaults(void);
	...
	cleanO Dict dict=defaults();    // a new copy for each call
*/
