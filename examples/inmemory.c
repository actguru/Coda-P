// Save to memory instead of a file, to send a plist over a socket or put it in a database
// cc inmemory.c -lcoda-p -lcoda-c -o inmemory

	#include <coda-p.h>

static Data plist_ToData(Obj plist,uhuge flags) {    // NULL on error, see OError()
	cleanO FileMem mem=FileMem_Open(0);
	if (!CodaAny_toStream(mem,plist,flags|PLIST_ObjectStream)) return(0);
	return FileMem_ToData(mem);
	}

int main() {
	cleanO Dict dict=newO(Dict);
	Dict_set( dict,"user",Os("jane"));
	Dict_take(dict,"id",Huge_Value(42));

	cleanO Data json=plist_ToData(dict,PLIST_Json);
	if (!json) { fprintf(stderr,"json: %s\n",OError()); return(1); }
	printf("%.*s\n",Data_count(json),(char *)json);  // a Data has no NUL at its end

	cleanO Data binary=plist_ToData(dict,PLIST_Binary);
	if (!binary) { fprintf(stderr,"binary: %s\n",OError()); return(1); }
	printf("%d bytes as binary\n",Data_count(binary));

	cleanO Obj again=CodaP_FromBlock(Data_count(binary),binary,PLIST_Binary); // binary only
	if (!again) { fprintf(stderr,"load: %s\n",OError()); return(1); }
	Obj user=Dict_sub(again,"user");
	if (user && isa_(user,Char)) printf("user is %s\n",(char *)user);

	Dict_take(dict,"icon",Data_NewBlock(0,3,"abc"));  // strict JSON cannot hold this
	cleanO Data strict=plist_ToData(dict,PLIST_Json|PLIST_Strict);
	if (!strict) printf("refused: %s\n",OError());
	return(0);
	}

/* OUTPUT:
{"user":"jane","id":42}
65 bytes as binary
user is jane
refused: Strict: <data> is not supported in JSON.
*/
