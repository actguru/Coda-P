// Load a file, change it, and save it again: count the launches of a program
// cc launches.c -lcoda-p -lcoda-c -o launches

	#include <coda-p.h>
	#include <time.h>
	#include <errno.h>

	static char *file="launches.json";
	enum { KEEP=3 };                                // how many dates to keep

static Obj load_orNew(void) {
	FILE *is=fopen(file,"rb");
	if (is) { fclose(is); return CodaP_Load(file,0); }
	if (errno==ENOENT) return newO(Dictionary);      // first launch
	return Error_F("%s",strerror(errno));            // there, but not readable: do not replace it
	}

int main() {
	cleanO Obj plist=load_orNew();
	if (!plist) { fprintf(stderr,"%s: %s\n",file,OError()); return(1); }
	if (!isa_(plist,Dictionary)) { fprintf(stderr,"%s: not a dictionary\n",file); return(1); }

	Obj old=Dict_sub(plist,"count");
	huge count=( old && isa_(old,Huge) ? *(Huge)old : 0 )+1;
	Dict_take(plist,"count",Huge_Value(count));      // replaces the old object and frees it

	Array dates=Dict_sub(plist,"dates");
	if (!dates || !isa_(dates,Array)) {
		dates=newO(Array); Dict_take(plist,"dates",dates); // plist owns it, still ours to use
		}
	time_t now=time(0);
	Array_take(dates,DateString_FromGmtime(gmtime(&now)));
	while(Array_count(dates)>KEEP) Array_removeAt(dates,0);

	if (!CodaP_save(file,plist,PLIST_Json|JSON_Pretty)) { fprintf(stderr,"%s: %s\n",file,OError()); return(1); }
	printf("launch %lld\n",count);
	return(0);
	}

/* OUTPUT, the third time:
launch 3
*/
