/* quickstart.c: build, save and reload a property list with Coda-P.
   cc quickstart.c -lcoda-p -lcoda-c -o quickstart */
#include <coda-p.h>
#include <stdio.h>

int main(void) {
	/* 1. Load text. Flags 0 = accept any format and the most lenient parsing. */
	char *text = "{ name: 'Green Tea', cups: 3, caffeine: 0.5, hot: true, // JSON5 is accepted\n"
	             "  tags: ['tea', 'green'], when: null }";
	cleanO Obj plist = CodaP_FromBlock((int)strlen(text), text, 0);
	if (!plist) { fprintf(stderr, "load failed: %s\n", OError()); return 1; }

	/* 2. Look inside. */
	printf("top is a %s with %d keys\n", kindO(plist), (int)Dictionary_count(plist));
	Obj cups = Dictionary_subKey(plist, "cups");
	printf("cups is a %s\n", kindO(cups));

	/* 3. Save the same plist in several formats (PLIST_ObjectStream is added for you by the *_save functions). */
	if (!CodaP_save("tea.json",  plist, PLIST_Json | JSON_Pretty)) fprintf(stderr, "json: %s\n", OError());
	if (!CodaP_save("tea.plist", plist, PLIST_Apple))              fprintf(stderr, "apple: %s\n", OError());
	if (!CodaP_save("tea.bplist",plist, PLIST_Binary))             fprintf(stderr, "binary: %s\n", OError());

	/* 4. Load a file back. The format is sniffed, and Stricter refuses sloppy input. */
	cleanO Obj again = CodaP_Load("tea.bplist", PLIST_Stricter);
	if (!again) { fprintf(stderr, "reload failed: %s\n", OError()); return 1; }
	printf("reloaded %s from binary (format bit 0x%llx)\n", kindO(again), (unsigned long long)PList_lastLoadType());
	return 0;
}
