# Coda-P examples.  Run from this folder:   make            build and run them all
#                                           make walk       build and run one of them
#                                           make programs   only build them
#                                           make clean
# Nothing has to be installed: Coda-P comes from the folder above, and Coda-C is found with
# CODAC=<folder holding coda-c.c and coda-c.h>  (default ../../Coda-C).   CC=<compiler>.
# The programs, and the files they save, go in build/.

CODAC ?= ../../Coda-C
CC    ?= cc
CFLAGS += -std=gnu17 -g -O1 -Wall -I.. -I$(CODAC)
LIBS   = -lm
BUILD  = build
PROGRAMS = quickstart build settings launches walk convert formats datesdata inmemory csource

.PHONY: all programs clean $(PROGRAMS)
all: $(PROGRAMS)
programs: $(addprefix $(BUILD)/,$(PROGRAMS))

$(PROGRAMS): %: $(BUILD)/%
	@echo "=== $@ $(ARGS_$@)"
	@cd $(BUILD) && ./$@ $(ARGS_$@)
	@echo

# convert needs two file names: it converts the file that quickstart saves
convert: quickstart
ARGS_convert = tea.json tea.yaml

$(BUILD)/coda-c.o: $(CODAC)/coda-c.c $(CODAC)/coda-c.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@
$(BUILD)/coda-p.o: ../coda-p.c ../coda-p.h $(CODAC)/coda-c.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@
$(addprefix $(BUILD)/,$(PROGRAMS)): $(BUILD)/%: %.c $(BUILD)/coda-p.o $(BUILD)/coda-c.o
	$(CC) $(CFLAGS) $^ -o $@ $(LIBS)

clean:
	rm -rf $(BUILD)
