// Dates and binary data: make them, save them as JSON, load them and read them back
// cc datesdata.c -lcoda-p -lcoda-c -o datesdata

	#include <coda-p.h>
	#include <time.h>

int main() {
	time_t when=1000000000;                            // or time(0) for now
	unsigned char bytes[]={ 0xCA,0xFE,0x00,0x01 };     // any bytes, NUL too

	cleanO Dict dict=newO(Dict);
	Dict_take(dict,"date",DateString_FromGmtime(gmtime(&when))); // dates are always UTC
	Dict_take(dict,"data",Data_NewBlock(0,sizeof(bytes),bytes));

	// JSON has neither type, so they are written as { "CF$Date" : ... } and { "CF$Data" : ... }
	cleanO FileMem mem=FileMem_Open(0);
	if (!Json_toStream(mem,dict,JSON_Pretty|PLIST_ObjectStream)) { fprintf(stderr,"save: %s\n",OError()); return(1); }
	cleanO Data json=FileMem_ToData(mem);
	if (!json) { fprintf(stderr,"save: %s\n",OError()); return(1); }
	fwrite(json,1,Data_count(json),stdout); printf("\n");

	// loading turns them back into a DateString and a Data
	cleanO Obj again=Json_FromBlock(Data_count(json),json,0);
	if (!again) { fprintf(stderr,"load: %s\n",OError()); return(1); }

	Obj date=Dict_sub(again,"date");
	struct_tm *tm=( date && isa_(date,DateString) ? DateString_toGmtime(date) : 0 );
	if (tm) printf("year %d, month %d, day %d\n",tm->tm_year+1900,tm->tm_mon+1,tm->tm_mday);

	Obj data=Dict_sub(again,"data");
	if (data && isa_(data,Data)) {
		unsigned char *cp=data;
		printf("%d bytes:",Data_count(data));
		for(int j=0;j<Data_count(data);++j) printf(" %02x",cp[j]);
		printf("\n");
		}
	return(0);
	}

/* OUTPUT:
{
  "date" : {"CF$Date":"2001-09-09T01:46:40Z"},
  "data" : {"CF$Data":"yv4AAQ=="}
  }

year 2001, month 9, day 9
4 bytes: ca fe 00 01
*/
