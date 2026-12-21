# Coda-P man pages.  Run from this folder.
#
#   make man       regenerate the pages (man3/*.3coda-p) from ../coda-p.h and entries.txt, check that every
#                  example compiles and prints what its entry says, update ../docs/REFERENCE.md and pack the
#                  pages into coda-p-man3.txtar (plain text, diffs in git).  Needs python3, gcc and Coda-C. Maintainers only.
#   make check     regenerate into a scratch folder and fail if the committed txtar or REFERENCE.md is stale,
#                  or if a name declared in coda-p.h has no entry
#   make install   unpack the txtar into $(DESTDIR)$(PREFIX)/share/man (needs only awk)
#   make uninstall remove what install put there
#   make clean     remove the scratch folders
#
# Add-on (the names coda-p.h declares only under #if CODA_C_RAW, documented in entries-raw.txt):
#   make man-raw / check-raw / install-raw / uninstall-raw    same as above, for coda-p-raw-man3.txtar and ../docs/REFERENCE-RAW.md.
#   'make install' never installs the add-on; run 'make install-raw' as well if you want those pages.
#
# Coda-C is found with CODAC=<folder holding coda-c.h and coda-c.c> (default ../../Coda-C).
# The date in the pages is the date of the last commit that touched ../coda-p.h or entries.txt, so regenerating
# with no change gives the same text.  'make check' ignores the .Dd date lines.  Set EPOCH=<seconds> to override.

.PHONY: default man check install uninstall clean man-raw check-raw install-raw uninstall-raw

HEADER  = ../coda-p.h
CSRC    = ../coda-p.c
ENTRIES = entries.txt
ARCHIVE = coda-p-man3.txtar
REFERENCE = ../docs/REFERENCE.md
# The add-on: pages for the opt-in names, the ones coda-p.h declares only when CODA_C_RAW is defined.
RAWENTRIES = entries-raw.txt
RAWARCHIVE = coda-p-raw-man3.txtar
RAWREFERENCE = ../docs/REFERENCE-RAW.md
RAWBUILD   = build-raw
BUILD   = build
CHECKDIR= build-check
CODAC  ?= ../../Coda-C

PREFIX ?= /usr
MANDIR ?= $(PREFIX)/share/man
PYTHON ?= python3
MKDIR  ?= mkdir -p

EPOCH ?= $(shell git log -1 --format=%ct -- $(HEADER) $(ENTRIES) 2>/dev/null)
ifeq ($(EPOCH),)
EPOCH := $(shell date +%s)
endif

# Compiling and running every example takes a while; 'make check EXAMPLES=' skips that.
EXAMPLES ?= --check-examples $(CODAC)/coda-c.c $(CSRC) --coda-c-dir $(CODAC)

MANGEN = SOURCE_DATE_EPOCH=$(EPOCH) $(PYTHON) mangen.py --header $(HEADER) --entries $(ENTRIES) --coverage $(EXAMPLES)

default:
	@echo "targets: man  check  install  uninstall  clean   (see the top of this file)"
	@echo "add-on (CODA_C_RAW names):  man-raw  check-raw  install-raw  uninstall-raw"

man: $(ENTRIES) $(HEADER) mangen.py
	rm -rf $(BUILD)
	$(MANGEN) --out $(BUILD) --txtar $(ARCHIVE)
	cp $(BUILD)/REFERENCE.md $(REFERENCE)

check:
	rm -rf $(CHECKDIR) && $(MKDIR) $(CHECKDIR)
	$(MANGEN) --out $(CHECKDIR)/fresh --txtar $(CHECKDIR)/fresh.txtar
	diff -I '^\.Dd ' $(CHECKDIR)/fresh.txtar $(ARCHIVE) \
		|| { echo "$(ARCHIVE) is stale: run 'make man'"; exit 1; }
	diff $(CHECKDIR)/fresh/REFERENCE.md $(REFERENCE) \
		|| { echo "$(REFERENCE) is stale: run 'make man'"; exit 1; }
	rm -rf $(CHECKDIR)
	@echo "man pages are up to date"

# ---- Add-on: pages for the names coda-p.h declares only under #if CODA_C_RAW (cs_cap, Char_Split, Array_sort, ...).
# They are opt-in, so 'make man' leaves them out.  RAWGEN builds the same way, with examples compiled -DCODA_C_RAW=1.
RAWGEN = SOURCE_DATE_EPOCH=$(EPOCH) $(PYTHON) mangen.py --header $(HEADER) --entries $(RAWENTRIES) --known $(ENTRIES) --raw --coverage $(EXAMPLES)

man-raw: $(RAWENTRIES) $(ENTRIES) $(HEADER) mangen.py
	rm -rf $(RAWBUILD)
	$(RAWGEN) --out $(RAWBUILD) --txtar $(RAWARCHIVE)
	cp $(RAWBUILD)/REFERENCE.md $(RAWREFERENCE)

check-raw:
	rm -rf $(CHECKDIR) && $(MKDIR) $(CHECKDIR)
	$(RAWGEN) --out $(CHECKDIR)/fresh --txtar $(CHECKDIR)/fresh.txtar
	diff -I '^\.Dd ' $(CHECKDIR)/fresh.txtar $(RAWARCHIVE) \
		|| { echo "$(RAWARCHIVE) is stale: run 'make man-raw'"; exit 1; }
	diff $(CHECKDIR)/fresh/REFERENCE.md $(RAWREFERENCE) \
		|| { echo "$(RAWREFERENCE) is stale: run 'make man-raw'"; exit 1; }
	rm -rf $(CHECKDIR)
	@echo "raw man pages are up to date"

install-raw: $(RAWARCHIVE)
	$(MKDIR) $(DESTDIR)$(MANDIR)/man3
	awk -v d="$(DESTDIR)$(MANDIR)" '/^-- .* --$$/ { if (out) close(out); out = d "/" substr($$0, 4, length($$0) - 6); next } out { print > out }' $(RAWARCHIVE)

uninstall-raw:
	sed -n 's|^-- \(.*\) --$$|$(DESTDIR)$(MANDIR)/\1|p' $(RAWARCHIVE) | xargs rm -f

# Split the archive on its "-- name --" lines. The text before the first marker is a comment.
install: $(ARCHIVE)
	$(MKDIR) $(DESTDIR)$(MANDIR)/man3
	awk -v d="$(DESTDIR)$(MANDIR)" '/^-- .* --$$/ { if (out) close(out); out = d "/" substr($$0, 4, length($$0) - 6); next } out { print > out }' $(ARCHIVE)

uninstall:
	sed -n 's|^-- \\(.*\\) --$$|$(DESTDIR)$(MANDIR)/\\1|p' $(ARCHIVE) | xargs rm -f
	-rmdir $(DESTDIR)$(MANDIR)/man3 2>/dev/null

clean:
	rm -rf $(BUILD) $(RAWBUILD) $(CHECKDIR)
