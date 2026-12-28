#!/bin/bash
# Copyright (C) 2026 mir-ashiq. All rights reserved.
#
# AROS-specific code of the python27-aros port. Released under the
# AROS Public License (APL) 1.1 -- see LICENSE-AROS at the repository
# root. The CPython-derived portions of this tree remain under the
# Python Software Foundation license (see LICENSE).
# AROS/build-aros.sh -- build driver for the Python 2.7.18 AROS port.
#
# Installs the hand-written pyconfig and invokes AROS/Makefile.aros for
# the requested target with the toolchain it finds (environment
# overrides: AROS_CC / AROS_SDK / AROS_SYSROOT / ZLIB_LIB, see below).
#
# Usage:
#   AROS/build-aros.sh <target>            # i386-aros | x86_64-aros
#   AROS/build-aros.sh x86_64-aros AROS_CC=/path/x86_64-aros-gcc \
#        AROS_SDK=/path/sdk AROS_SYSROOT=/path/sdk \
#        ZLIB_LIB=/path/sdk/lib/libz.static.a
#
# Toolchains (both verified by the port builds; see AROS/BUILD.md):
#   x86_64: metaneutrons aros-toolchains v0.2.0 (GCC 16.2) + cross SDK.
#           The driver passes AROS_SYSROOT=<sdk> so the static AROS
#           libraries resolve without populating the toolchain's own
#           /aros-toolchain/x86_64-aros/sys-root prefix.
#   i386:   classic adtools (GCC 6.5), e.g. from the
#           midwan/aros-compiler:i386-aros Docker image; outside Docker
#           patch the embedded /opt/aros-toolchain paths (equal-length
#           substitution, see AROS/port-notes.md "i386 toolchain notes").
set -u
TARGET=${1:-i386-aros}
shift $(( $# > 0 ? 1 : 0 ))

# environment overrides (KEY=VALUE arguments)
for kv in "$@"; do
    export "$kv"
done

SRCDIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$SRCDIR"

case "$TARGET" in
    i386-aros)
        AROS_CC=${AROS_CC:-/opt/aros-toolchain/i386-aros-gcc}
        AROS_SDK=${AROS_SDK:-/opt/aros-build/bin/linux-i386/AROS/Development}
        AROS_SYSROOT=${AROS_SYSROOT:-$AROS_SDK}
        ZLIB_LIB=${ZLIB_LIB:-$AROS_SDK/lib/libz.a}
        ;;
    x86_64-aros)
        AROS_CC=${AROS_CC:-cross/toolchain/x86_64-aros-gcc}
        AROS_SDK=${AROS_SDK:-cross/sdk}
        AROS_SYSROOT=${AROS_SYSROOT:-$AROS_SDK}
        ZLIB_LIB=${ZLIB_LIB:-$AROS_SDK/lib/libz.static.a}
        ;;
    *)
        echo "unknown target: $TARGET (i386-aros | x86_64-aros)" >&2
        exit 1
        ;;
esac

# install the hand-written pyconfig (no configure is used on AROS)
cp -f AROS/pyconfig-aros.h Include/pyconfig.h

make -f AROS/Makefile.aros -j"$(nproc)" TARGET="$TARGET" \
     AROS_CC="$AROS_CC" \
     AROS_SDK="$AROS_SDK" \
     AROS_SYSROOT="$AROS_SYSROOT" \
     ZLIB_LIB="$ZLIB_LIB"
