# Coda-P tests.  Run from this folder:   make          build and run everything (about a minute)
#                                         make quick    skip the long fuzz run
#                                         make clean
# Coda-C is found with CODAC=<folder holding coda-c.c and coda-c.h>  (default ../../Coda-C).
# The tests are built with AddressSanitizer and UBSan, so any memory error or undefined behavior fails the run.
# SAN= turns the sanitizers off (they are off on Windows, where gcc does not have them).   FUZZ=<seconds> sets the fuzz time (default 20).   CC=<compiler>.
# V=1 shows the compiler commands.  NO_COLOR=1 turns off colored PASS/FAIL.  Each program prints one PASS or FAIL line; the last line says how the whole run went.

CODAC ?= ../../Coda-C
ifeq ($(OS),Windows_NT)
SAN   ?=
endif
SAN   ?= -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer $(SAN_CLANG)
CC    ?= cc
# clang's UBSan "function" check rejects Coda-C's virtual calls (function pointers cast to another
# type).  gcc does not know the flag, so only clang gets it (this includes Apple's cc).
ifneq ($(findstring clang,$(shell $(CC) --version 2>/dev/null)),)
SAN_CLANG = -fno-sanitize=function
endif
FUZZ  ?= 20
CFLAGS += -std=gnu11 -g -O1 -Wall -Wextra -Wno-unused-function -Wno-unused-parameter $(SAN) -I.. -I$(CODAC)
LIBS   = -lm -lpthread
TESTS  = t_flags t_json t_xml t_bplist t_roundtrip t_limits t_misc t_utf8 t_threads t_yaml t_toml t_nextstep t_csource t_detect t_ini t_path
BUILD  = build
# Quiet by default: one short line per compile.  V=1 shows the full command.
ifeq ($(V),1)
  Q =
  ECHO_CC = @:
else
  Q = @
  ECHO_CC = @echo "  CC $(notdir $@)"
endif
GREEN = $(shell [ -t 1 ] && [ -z "$$NO_COLOR" ] && printf '\033[1;30;42m')
RED   = $(shell [ -t 1 ] && [ -z "$$NO_COLOR" ] && printf '\033[1;37;41m')
OFF   = $(shell [ -t 1 ] && [ -z "$$NO_COLOR" ] && printf '\033[0m')

.PHONY: all quick fuzz list clean
all: $(addprefix run_,$(TESTS)) list fuzz
	@echo "$(GREEN) ALL TESTS PASSED $(OFF) $(words $(TESTS)) test programs, coda-list and the fuzzer"

quick: $(addprefix run_,$(TESTS)) list
	@echo "$(GREEN) ALL TESTS PASSED $(OFF) $(words $(TESTS)) test programs and coda-list (fuzzer skipped)"

$(BUILD)/coda-c.o: $(CODAC)/coda-c.c
	@mkdir -p $(BUILD)
	$(ECHO_CC)
	$(Q)$(CC) $(CFLAGS) -c $< -o $@
$(BUILD)/coda-p.o: ../coda-p.c ../coda-p.h
	@mkdir -p $(BUILD)
	$(ECHO_CC)
	$(Q)$(CC) $(CFLAGS) -c $< -o $@
$(BUILD)/t_csource: csource_sample.c
$(BUILD)/%: %.c test.h $(BUILD)/coda-c.o $(BUILD)/coda-p.o
	$(ECHO_CC)
	$(Q)$(CC) $(CFLAGS) $< $(BUILD)/coda-p.o $(BUILD)/coda-c.o -o $@ $(LIBS)

$(BUILD)/coda-list: ../coda-list.c $(BUILD)/coda-c.o $(BUILD)/coda-p.o
	$(ECHO_CC)
	$(Q)$(CC) $(CFLAGS) $< $(BUILD)/coda-p.o $(BUILD)/coda-c.o -o $@ $(LIBS)

list: $(BUILD)/coda-list
	@ASAN_OPTIONS=detect_leaks=0 sh ./t_list.sh $(BUILD)/coda-list || { echo "$(RED) TESTS FAILED $(OFF) t_list.sh"; exit 1; }

run_%: $(BUILD)/%
	@ASAN_OPTIONS=detect_leaks=0 ./$< || { echo "$(RED) TESTS FAILED $(OFF) $*"; exit 1; }

fuzz: $(BUILD)/t_fuzz
	@ASAN_OPTIONS=detect_leaks=0 ./$< $(FUZZ) || { echo "$(RED) TESTS FAILED $(OFF) t_fuzz"; exit 1; }

clean:
	rm -rf $(BUILD)
