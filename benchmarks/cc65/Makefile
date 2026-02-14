CURDIR := $(shell pwd)
BINDIR := $(CURDIR)/bin
TOPDIR := $(CURDIR)/..

CC65 = /opt/homebrew/bin/cl65
CC65TARGET = -t none --cpu 65C02 -DCC65 -D__FLOAT_MISSING -D__MATHH_MISSING -D__LDIV_MISSING
CC65CONFIG = -C $(CURDIR)/f256k.cfg
CC65LIB = $(CURDIR)/lib/f256_lichking_only.lib
CC65PERFOPTS = -Oisr --static-locals
CC65SIZEOPTS = -O --static-locals

BIN2PGZ = python3 $(TOPDIR)/bin2pgz.py

version:
	@echo ""
	@echo "Collecting version information of cc65 ..."
	@echo "----------------------------------------------------------------------"

	$(CC65) --version > "cc65.version" 2>&1
	@echo "$$(cat cc65.version | awk '{print $$2}')" > "cc65.version"

	@date +"%Y-%m-%d %H:%M:%S" > "cc65.date"

build-perf:
	CC65OPTS="$(CC65PERFOPTS)" SUFFIX=cc65p $(MAKE) build

build-size:
	CC65OPTS="$(CC65SIZEOPTS)" SUFFIX=cc65s $(MAKE) build

build:
	@echo ""
	@echo "Building $(PRG) for $(SUFFIX) ..."
	@echo "----------------------------------------------------------------------"

	@mkdir -p "$(BINDIR)"

	$(CC65) $(CC65OPTS) $(CC65TARGET) $(CC65CONFIG) \
		"$(SRCDIR)/$(PRG).c" $(LIBS) $(EXTRA) \
		"$(CURDIR)/write.c" \
		$(CC65LIB) \
		-o "$(BINDIR)/$(PRG)-$(SUFFIX).bin" \
		-m "$(BINDIR)/$(PRG)-$(SUFFIX).map"

	$(BIN2PGZ) "$(BINDIR)/$(PRG)-$(SUFFIX).bin" "$(BINDIR)/$(PRG)-$(SUFFIX).pgz"

clean:
	@echo ""
	@echo "Cleaning cc65 ..."
	@echo "----------------------------------------------------------------------"

	@$(RM) -rf "$(BINDIR)"
