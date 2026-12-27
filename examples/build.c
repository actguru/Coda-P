// Build a property list in code and save it as XML
// cc build.c -lcoda-p -lcoda-c -o build

	#include <coda-p.h>

static Dict sample_book(void) {
	Dict book=newO(Dict);
	Dict_set( book,"title",    Os("Moby Dick"));     // a constant string, never freed
	Dict_take(book,"pages",    Huge_Value(635));     // 'take' gives the new object away,
	Dict_take(book,"price",    Real_Value(12.5));    // 'set' would keep a second reference
	Dict_take(book,"inPrint",  Bool_Value(true));
	Dict_take(book,"published",DateString_Value("1851-10-18T00:00:00Z"));
	Dict_take(book,"cover",    Data_NewBlock(0,4,"\x89PNG"));

	Array tags=newO(Array);
		Array_add(tags,Os("whales"));
		Array_add(tags,Os("sea"));
	Dict_take(book,"tags",tags);
	return(book);
	}

int main() {
	cleanO Dict book=sample_book();
	if (!CodaP_toStream(stdout,book,PLIST_Apple)) { fprintf(stderr,"print: %s\n",OError()); return(1); }
	if (!CodaP_save("book.plist",book,PLIST_Apple)) { fprintf(stderr,"save: %s\n",OError()); return(1); }
	return(0);
	}

/* OUTPUT:
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
	<key>title</key><string>Moby Dick</string>
	<key>pages</key><integer>635</integer>
	<key>price</key><real>1.2500000000000000e+01</real>
	<key>inPrint</key><true/>
	<key>published</key><date>1851-10-18T00:00:00Z</date>
	<key>cover</key>
	<data>iVBORw==</data>
	<key>tags</key>
	<array>
		<string>whales</string>
		<string>sea</string>
	</array>
</dict>
</plist>
*/
