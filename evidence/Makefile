# Evidence harnesses: AROSC defect reproduction
#
# These harnesses compile the VERBATIM AROS libc sources on the host:
#   - compiler/fmtprintf/fmtprintf.c + fmtprintf_pre.c   (printf engine)
#   - prot_u2a() from compiler/crt/posixc/chmod.c        (chmod mapping)
#   - __prot_a2u() from compiler/crt/posixc/__stat.c     (stat mapping)
#   - the O_CREAT protection gate from compiler/crt/posixc/__fdesc.c
# and empirically demonstrate the two failure families of the
# python27-aros port:
#   Family A - libc float formatting        (arosc_printf_harness)
#   Family B - POSIX file semantics         (arosc_filesem_harness)
#
# Run: make all && make check
# fmtprintf.c/fmtprintf_pre.c are unmodified copies from the AROS tree
# (AROS ab5b5b9f "Copyright (C) 1995-2026" checkout); stubinc/dos/bptr.h
# is a host stub for the one AmigaDOS header the engine needs.

CC      ?= gcc
CFLAGS  ?= -O2 -Wall

all: harness filesem

harness: arosc_printf_harness.c fmtprintf.c fmtprintf_pre.c
	$(CC) $(CFLAGS) -I. -Istubinc -o harness arosc_printf_harness.c -lm

filesem: arosc_filesem_harness.c
	$(CC) $(CFLAGS) -o filesem arosc_filesem_harness.c

results: harness filesem
	./harness   > arosc_printf_results.txt 2>&1 || true
	./filesem   > arosc_filesem_results.txt 2>&1 || true

check: results
	@echo "--- Family A (printf engine) ---"; cat arosc_printf_results.txt
	@echo "--- Family B (file semantics) ---"; cat arosc_filesem_results.txt
	@grep -q "REPRODUCED" arosc_printf_results.txt && \
	 grep -q "REPRODUCED" arosc_filesem_results.txt && \
	 echo "BOTH FAMILIES REPRODUCED (expected on non-AROS-conformant engine)" || \
	 echo "note: engines agree with libc"

.PHONY: all results check
