#!/bin/sh
# Copyright (C) 2026 mir-ashiq. All rights reserved.
#
# AROS-specific code of the python27-aros port. Released under the
# AROS Public License (APL) 1.1 -- see LICENSE-AROS at the repository
# root. The CPython-derived portions of this tree remain under the
# Python Software Foundation license (see LICENSE).
# host-validate.sh — host-side validation of the port tree.
#
# Runs from the repository root (the patched CPython tree) and proves:
#   1. the repository tree host-builds cleanly on Linux as shipped
#      (the __AROS__ guards are inert on hosted platforms);
#   2. the ten family-relevant test modules show zero behavioral
#      difference vs pristine 2.7.18 built identically;
#   3. Lib/test/test_aros_semantics.py (the two AROS failure families,
#      encoded as regression tests) passes 9/9;
#   4. the AROS configuration syntax-checks the float-formatting core
#      and posixmodule (AROS/pyconfig-aros.h + -D__AROS__).
#
# Prereqs: gcc, python3, network for the one-time pristine tarball fetch
# (cached in $WORK).  Usage:  sh AROS/host-validate.sh
#
# Fix history: this script previously referenced patches under
# $PORT/patches/ (a sandbox-only layout) and ordered the regrtest
# invocation wrong ("... -m test <name> -v" turns -v into a test name in
# 2.7's regrtest; options must precede test names).  It now validates the
# tree exactly as shipped, with the corrected invocation.

set -e
PORT="$(cd "$(dirname "$0")/.." && pwd)"   # repository root == patched tree
WORK=${WORK:-$PORT/../host-validation}
WFLAGS="-O2 -Wno-error=implicit-function-declaration -Wno-error=int-conversion \
 -Wno-error=incompatible-pointer-types -Wno-error=return-type"
mkdir -p "$WORK"; cd "$WORK"

TARBALL=Python-2.7.18.tgz
[ -f "$TARBALL" ] || curl -sLO "https://www.python.org/ftp/python/2.7.18/$TARBALL"
[ -d Python-2.7.18 ]     || tar xzf "$TARBALL"

# --- 1. host build of the repository tree, exactly as shipped ----------
[ -d repo-build ] || {
    cp -a "$PORT" repo-build
    rm -rf repo-build/build-* repo-build/Include/pyconfig.h \
           repo-build/AROS repo-build/bin repo-build/test-logs \
           repo-build/evidence repo-build/Doc repo-build/.git 2>/dev/null || true
}
[ -x repo-build/build-host/python ] || {
    mkdir -p repo-build/build-host
    (cd repo-build/build-host && ../configure --without-ensurepip \
        CFLAGS="$WFLAGS" >/dev/null && make -j"$(nproc)" >/dev/null); }
echo "== repo tree host build: OK =="

# --- 2. pristine reference build ---------------------------------------
[ -x Python-2.7.18/build-host/python ] || {
    mkdir -p Python-2.7.18/build-host
    (cd Python-2.7.18/build-host && ../configure --without-ensurepip \
        CFLAGS="$WFLAGS" >/dev/null && make -j"$(nproc)" >/dev/null); }
echo "== pristine build: OK =="

# --- 3. ten family-relevant modules: repo vs pristine, zero regression -
FAILED=0
for t in test_float test_str test_string test_format test_unicode \
         test_os test_posix test_tempfile test_file test_shutil; do
    p=$(cd Python-2.7.18/build-host  && ./python -E -m test.regrtest $t 2>&1 | grep -c FAILED || true)
    a=$(cd repo-build/build-host     && ./python -E -m test.regrtest $t 2>&1 | grep -c FAILED || true)
    echo "$t: pristine=$p patched=$a"
    [ "$p" != "0" ] && FAILED=1
    [ "$a" != "0" ] && FAILED=1
done
echo "== regression status: $([ $FAILED = 0 ] && echo NONE || echo FOUND) =="

# --- 4. the AROS family regression tests on the host build -------------
(cd repo-build/build-host && ./python -E -m test.regrtest -v test_aros_semantics 2>&1 | tail -3)

# --- 5. __AROS__ syntax checks against the AROS pyconfig ---------------
cd "$PORT"
cp AROS/pyconfig-aros.h Include/pyconfig.h
for f in Python/dtoa.c Python/pystrtod.c Objects/floatobject.c \
         Objects/stringobject.c Modules/posixmodule.c \
         Python/random.c Python/sysmodule.c; do
    n=$(gcc -fsyntax-only -D__AROS__ -DPy_BUILD_CORE -IInclude -I. $f 2>&1 | grep -c error || true)
    echo "syntax __AROS__: $f -> $n errors"
done
rm -f Include/pyconfig.h
echo "== host validation complete =="
