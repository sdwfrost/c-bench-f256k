CURDIR := $(shell pwd)
BINDIR := $(CURDIR)/bin

OSCAR64 = "$(CURDIR)/../../../oscar64/build/oscar64"
OSCAR64TARGET = -tm=f256k -n -dOSCAR64
OSCAR64PERFOPTS = -O3
OSCAR64SIZEOPTS = -O3

version:
	@echo ""
	@echo "Collecting version information of o64 ..."
	@echo "----------------------------------------------------------------------"

	@$(OSCAR64) -v | grep "Starting oscar64" | awk '{print $$3}' > "o64.version" 2>&1

	@date +"%Y-%m-%d %H:%M:%S" > "o64.date"

build-perf:
	$(MAKE) build OSCAR64OPTS="$(OSCAR64PERFOPTS)" SUFFIX=o64p

build-size:
	$(MAKE) build OSCAR64OPTS="$(OSCAR64SIZEOPTS)" SUFFIX=o64s

build:
	@echo ""
	@echo "Building $(PRG) for $(SUFFIX) ..."
	@echo "----------------------------------------------------------------------"

	@mkdir -p "$(BINDIR)"

	$(OSCAR64) $(OSCAR64TARGET) $(OSCAR64OPTS) "$(SRCDIR)/$(PRG).c" $(LIBS) $(EXTRA) -o="$(BINDIR)/$(PRG)-$(SUFFIX).pgz"

clean:
	@echo ""
	@echo "Cleaning o64 ..."
	@echo "----------------------------------------------------------------------"

	@$(RM) -rf "$(BINDIR)"
