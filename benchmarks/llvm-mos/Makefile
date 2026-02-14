CURDIR := $(shell pwd)
BINDIR := $(CURDIR)/bin

CLANG = "$(CURDIR)/../../../f256/f256dev/llvm-mos/bin/mos-f256-clang"
CLANGTARGET = -DLLVM -D__MATHH_MISSING
CLANGPERFOPTS = -O2 -flto -fnonreentrant
CLANGSIZEOPTS = -Os -flto -fnonreentrant

version:
	@echo ""
	@echo "Collecting version information of llvm ..."
	@echo "----------------------------------------------------------------------"

	@$(CLANG) --version | grep "clang version" | awk '{print $$3}' > "llvm.version" 2>&1

	@date +"%Y-%m-%d %H:%M:%S" > "llvm.date"

build-perf:
	$(MAKE) CLANGOPTS="$(CLANGPERFOPTS)" SUFFIX=llvmp build

build-size:
	$(MAKE) CLANGOPTS="$(CLANGSIZEOPTS)" SUFFIX=llvms build

build:
	@echo ""
	@echo "Building $(PRG) for $(SUFFIX) ..."
	@echo "----------------------------------------------------------------------"

	@mkdir -p "$(BINDIR)"

	$(CLANG) $(CLANGTARGET) $(CLANGOPTS) "$(SRCDIR)/$(PRG).c" $(LIBS) $(EXTRA) "$(CURDIR)/posix_stubs.c" -o "$(BINDIR)/$(PRG)-$(SUFFIX).pgz"

clean:
	@echo ""
	@echo "Cleaning llvm ..."
	@echo "----------------------------------------------------------------------"

	@$(RM) -rf "$(BINDIR)"
