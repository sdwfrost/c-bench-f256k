CURDIR := $(shell pwd)

INCLUDE = cc65,llvm,o64

export SRCDIR = $(CURDIR)/src

BENCH_LIBS = "$(SRCDIR)/f256_timer.c" "$(SRCDIR)/out.c" "$(SRCDIR)/main.c"
BENCH_CRC_LIBS = "$(SRCDIR)/f256_timer.c" "$(SRCDIR)/out.c" "$(SRCDIR)/main.c" "$(SRCDIR)/crc_data.c"
TEST_LIBS = "$(SRCDIR)/f256_timer.c" "$(SRCDIR)/test.c"

all:
	$(MAKE) version
	$(MAKE) build-all

build-all:
	$(MAKE) build-aes256
	$(MAKE) build-crc16
	$(MAKE) build-crc32
	$(MAKE) build-crc8
	$(MAKE) build-dhrystone
	$(MAKE) build-fact
	$(MAKE) build-pi
	$(MAKE) build-pow
	$(MAKE) build-puff2
	$(MAKE) build-sieve
	$(MAKE) build-sieve-bit
	$(MAKE) build-test-math
	$(MAKE) build-test-stdio-print
	$(MAKE) build-test-stdlib
	$(MAKE) build-test-string

aes256:
	$(MAKE) build-aes256
build-aes256:
	PRG=aes256 LIBS='$(BENCH_CRC_LIBS)' $(MAKE) build

crc8:
	$(MAKE) build-crc8
build-crc8:
	PRG=crc8 LIBS='$(BENCH_CRC_LIBS)' $(MAKE) build

crc16:
	$(MAKE) build-crc16
build-crc16:
	PRG=crc16 LIBS='$(BENCH_CRC_LIBS)' $(MAKE) build

crc32:
	$(MAKE) build-crc32
build-crc32:
	PRG=crc32 LIBS='$(BENCH_CRC_LIBS)' $(MAKE) build

dhrystone:
	$(MAKE) build-dhrystone
build-dhrystone:
	PRG=dhrystone LIBS='$(BENCH_LIBS)' $(MAKE) build

fact:
	$(MAKE) build-fact
build-fact:
	PRG=fact LIBS='$(BENCH_LIBS)' $(MAKE) build

pi:
	$(MAKE) build-pi
build-pi:
	PRG=pi LIBS='$(BENCH_LIBS)' $(MAKE) build

pow:
	$(MAKE) build-pow
build-pow:
	PRG=pow LIBS='$(BENCH_LIBS)' EXCLUDE="cc65" $(MAKE) build

puff2:
	$(MAKE) build-puff2
build-puff2:
	PRG=puff2 LIBS='$(BENCH_LIBS)' $(MAKE) build

sieve:
	$(MAKE) build-sieve
build-sieve:
	PRG=sieve LIBS='$(BENCH_LIBS)' $(MAKE) build

sieve-bit:
	$(MAKE) build-sieve-bit
build-sieve-bit:
	PRG=sieve_bit LIBS='$(BENCH_LIBS)' $(MAKE) build

test-math:
	$(MAKE) build-test-math
build-test-math:
	PRG=test_math LIBS='$(TEST_LIBS)' $(MAKE) build

test-stdio-print:
	$(MAKE) build-test-stdio-print
build-test-stdio-print:
	PRG=test_stdio_print LIBS='$(TEST_LIBS)' $(MAKE) build

test-stdlib:
	$(MAKE) build-test-stdlib
build-test-stdlib:
	PRG=test_stdlib LIBS='$(TEST_LIBS)' $(MAKE) build

test-string:
	$(MAKE) build-test-string
build-test-string:
	PRG=test_string LIBS='$(TEST_LIBS)' $(MAKE) build

version:
	@if echo "$(INCLUDE)" | grep -q "cc65" && ! echo "$(EXCLUDE)" | grep -q "cc65" ; then \
		$(MAKE) -C cc65 version; \
	fi

	@if echo "$(INCLUDE)" | grep -q "llvm" && ! echo "$(EXCLUDE)" | grep -q "llvm" ; then \
		$(MAKE) -C llvm-mos version; \
	fi

	@if echo "$(INCLUDE)" | grep -q "o64" && ! echo "$(EXCLUDE)" | grep -q "o64" ; then \
		$(MAKE) -C oscar64 version; \
	fi

build:
	@if echo "$(INCLUDE)" | grep -q "cc65" && ! echo "$(EXCLUDE)" | grep -q "cc65" ; then \
		$(MAKE) -C cc65 build-perf; \
		$(MAKE) -C cc65 build-size; \
	fi

	@if echo "$(INCLUDE)" | grep -q "llvm" && ! echo "$(EXCLUDE)" | grep -q "llvm" ; then \
		$(MAKE) -C llvm-mos build-perf; \
		$(MAKE) -C llvm-mos build-size; \
	fi

	@if echo "$(INCLUDE)" | grep -q "o64" && ! echo "$(EXCLUDE)" | grep -q "o64" ; then \
		$(MAKE) -C oscar64 build-perf; \
		$(MAKE) -C oscar64 build-size; \
	fi

clean-all:
	$(MAKE) clean

clean:
	@if echo "$(INCLUDE)" | grep -q "cc65" && ! echo "$(EXCLUDE)" | grep -q "cc65" ; then \
		$(MAKE) -C cc65 clean; \
	fi

	@if echo "$(INCLUDE)" | grep -q "llvm" && ! echo "$(EXCLUDE)" | grep -q "llvm" ; then \
		$(MAKE) -C llvm-mos clean; \
	fi

	@if echo "$(INCLUDE)" | grep -q "o64" && ! echo "$(EXCLUDE)" | grep -q "o64" ; then \
		$(MAKE) -C oscar64 clean; \
	fi
