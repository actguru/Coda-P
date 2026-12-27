// Load YAML and print it as TOML, NeXTSTEP text and JSON
// cc formats.c -lcoda-p -lcoda-c -o formats

	#include <coda-p.h>

	static char *yaml=
		"title: Trip       # comments are not kept\n"
		"days: 3\n"
		"start: 2026-06-01T09:00:00Z\n"
		"stops:\n"
		"  - { city: Rome,  nights: 2 }\n"
		"  - { city: Siena, nights: 1 }\n";

static bool print_as(char *name,Obj plist,uhuge flags) {
	printf("=== %s\n",name);
	bool ok=CodaAny_toStream(stdout,plist,flags); // the CodaAny_ functions know all formats
	if (!ok) fprintf(stderr,"%s: %s\n",name,OError());
	printf("\n");
	return(ok);
	}

int main() {
	cleanO Obj plist=Yaml_FromBlock(cs_length(yaml),yaml,0);
	if (!plist) { fprintf(stderr,"yaml: %s\n",OError()); return(1); }

	bool ok=print_as("TOML",plist,PLIST_Toml);
	ok&=print_as("NeXTSTEP",plist,PLIST_NextStep); // here every number and date is text
	ok&=print_as("JSON",plist,PLIST_Json|JSON_Pretty);
	return(ok ? 0 : 1);
	}

/* OUTPUT:
=== TOML
title = "Trip"
days = 3
start = 2026-06-01T09:00:00Z

[[stops]]
city = "Rome"
nights = 2

[[stops]]
city = "Siena"
nights = 1

=== NeXTSTEP
// !$*UTF8*$!
{
	title = Trip;
	days = 3;
	start = "2026-06-01T09:00:00Z";
	stops = (
		{
			city = Rome;
			nights = 2;
		},
		{
			city = Siena;
			nights = 1;
		},
	);
}

=== JSON
{
  "title" : "Trip",
  "days" : 3,
  "start" : {"CF$Date":"2026-06-01T09:00:00Z"},
  "stops" : [
    {
      "city" : "Rome",
      "nights" : 2
      },
    {
      "city" : "Siena",
      "nights" : 1
      }
    ]
  }

*/
