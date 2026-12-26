# FDiff - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
#
#   make            FDIFF.PRG (68000) and FDIFF030.PRG (68030 to 68060)
#   make test       runs test/run.py on the simulated Atari
#   make spide      spide/FDIFF.PRG, for SpriNTtoMac: keyboard control and the looks of other systems
#   make clean
#
# FDiff is a SpIDE project. It is built with spcc and spasm from the spasm
# project beside this folder (SPASM to change that), so that all it needs is
# this computer's C compiler. FDIFF.PRJ opens in SpIDE on the Atari too.

SPASM  ?= ../spasm
PYTHON ?= python3
BIN     = $(abspath $(SPASM))/bin
LIB     = $(abspath $(SPASM))/lib
SRC     = $(wildcard *.C *.H *.FRM *.IMG) FDIFF.PRJ
STACK   = 32768
PRGS    = FDIFF.PRG FDIFF030.PRG

all: $(PRGS)

FLAGS_FDIFF    =
FLAGS_FDIFF030 = -m68030

%.PRG: $(SRC) $(wildcard $(LIB)/*.c $(LIB)/*.h)
	@$(MAKE) -s -C $(SPASM) tools library
	@mkdir -p build/$*
	@cp $(SRC) build/$*/
	cd build/$* && $(BIN)/spform "-L$(LIB)" FDIFF.PRJ
	cd build/$* && $(BIN)/spcc $(FLAGS_$*) @BUILD.RSP
	$(BIN)/spasm -quiet -nosym -DSTACK=$(STACK) -Ftos -tos-flags=7 -o $@ build/$*/BUILD.S
	@ls -l $@

test: all
	$(PYTHON) -W ignore test/run.py "$(abspath $(SPASM))" FDIFF.PRG
	EMU_CPU=68030 $(PYTHON) -W ignore test/run.py "$(abspath $(SPASM))" FDIFF030.PRG


# for SpriNTtoMac: a 68030, everything with the keyboard, and the looks of other systems (Theme...). It has the same name as the other one
SPIDE = spide/FDIFF.PRG
SPIDE_CPU = 68030
.PHONY: spide
spide: $(SPIDE)
$(SPIDE): $(SRC) $(wildcard $(LIB)/*.c $(LIB)/*.h)
	@$(MAKE) -s -C $(SPASM) tools library
	@mkdir -p build/spide spide
	@cp $(SRC) build/spide/
	cd build/spide && $(BIN)/spform "-L$(LIB)" -with=hints,keyboard,themes,looks,glass FDIFF.PRJ
	cd build/spide && $(BIN)/spcc -m$(SPIDE_CPU) @BUILD.RSP
	$(BIN)/spasm -quiet -nosym -DSTACK=$(STACK) -Ftos -tos-flags=7 -o $@ build/spide/BUILD.S
	@ls -l $@

clean:
	rm -rf build $(PRGS)

