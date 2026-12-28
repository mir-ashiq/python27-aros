# Building Python 2.7.18 for native AROS

Two supported toolchains; everything below was executed and is the exact
recipe that produced the shipped binaries.

## Layout of the port

```
<tree>/                     CPython 2.7.18 + 17 __AROS__-guarded patches
  AROS/pyconfig-aros.h      hand-written pyconfig for both arches
  AROS/Setup.aros           static module list (also frozen in
                            Modules/config-aros.c)
  AROS/Makefile.aros        build description (no autoconf used)
  AROS/build-aros.sh         driver: installs pyconfig, invokes make
  mmakefile.src            AROS contrib integration (contrib-tree entry point)
  AROS/patches/*.patch      the 17 unified diffs vs pristine 2.7.18
  AROS/autorun.py           automated verification batch (writes
                            PYWORK:py-verify.log)
  Modules/arosglue.c        owner of the single SocketBase
  Modules/arosmodule.c      'aros' integration module
  Modules/config-aros.c     static module table
  Modules/aros_glue.h       glue contract
```

## A. x86_64-aros (ABIv11)

1. Toolchain: metaneutrons `aros-toolchains` release v0.2.0
   `aros-toolchain-v2-gcc16.2.0-binutils2.47-linux-x86_64-pc-x86_64.tar.xz`
   + `aros-sdk-gcc16.2.0-pc-x86_64.tar.xz`.
2. The gcc driver looks for its sys-root under its own install prefix;
   after extracting both tarballs into one directory `cross/`:
   ```sh
   ln -sf $(pwd)/cross/sdk/lib/*      cross/toolchain/x86_64-aros/lib/
   mkdir -p cross/toolchain/x86_64-aros/sys-root
   ln -sfn $(pwd)/cross/sdk/include  cross/toolchain/x86_64-aros/sys-root/include
   ln -sfn $(pwd)/cross/sdk/lib       cross/toolchain/x86_64-aros/sys-root/lib
   ```
   (this is what `AROS/build-aros.sh` assumes by default; the SDK's
   static libraries then resolve at link time through the driver's own
   search path).
3. Build:
   ```sh
   AROS/build-aros.sh x86_64-aros     # or: env overrides below
   ```
   Equivalent direct invocation (the driver only adds the pyconfig
   install step):
   ```sh
   cp AROS/pyconfig-aros.h Include/pyconfig.h
   make -f AROS/Makefile.aros TARGET=x86_64-aros \
        AROS_CC=<...>/x86_64-aros-gcc \
        AROS_SDK=<...>/sdk \
        AROS_SYSROOT=<...>/sdk \
        ZLIB_LIB=<...>/sdk/lib/libz.static.a
   ```
4. Output: `build-x86_64-aros/python` — a single static executable
   (`ELF 64-bit LSB … version 1 (AROS Research Operating System)`).
   The post-fix binary defines `_Py_dg_dtoa`/`_Py_dg_strtod` (the
   bundled dtoa is compiled in — the family-A fix).

## B. i386-aros (ABIv0, classic)

1. Toolchain: any classic adtools i386-aros cross-compiler, e.g. the
   `midwan/aros-compiler:i386-aros` Docker image (GCC 6.5.0). From the
   image, the toolchain lives in `/opt/aros-toolchain` and the SDK in
   `/opt/aros-build/bin/linux-i386/AROS/Development`.
2. Pass the SDK root as sys-root and make sure `collect-aros` can find
   `i386-aros-ld` (inside Docker this is automatic; outside, either put
   the toolchain's bin dir on PATH or patch the hardcoded tool paths in
   `collect-aros` — see `AROS/port-notes.md` "i386 toolchain notes").
3. Build:
   ```sh
   make -f AROS/Makefile.aros TARGET=i386-aros \
        AROS_CC=<...>/i386-aros-gcc \
        AROS_SDK=<...>/AROS/Development \
        AROS_SYSROOT=<...>/AROS/Development \
        ZLIB_LIB=<...>/AROS/Development/lib/libz.a
   ```
4. Output: `build-i386-aros/python` (`ELF 32-bit LSB … AROS`), with the
   same dtoa symbols as the x86_64 build.

## C. Inside an AROS contrib tree (mmakefile.src)

Drop the tree under `contrib/development/python27` of an AROS source
checkout and build the `development-python27` target; the mmakefile calls
`AROS/Makefile.aros` with `AROS_SDK=` so the compiler's in-tree defaults
apply. This path was format-checked against live contrib mmakefile.src
files but not executed against a full AROS source tree (not present in
the build sandbox; see TEST_REPORT §3.1).

## D. Install layout on the AROS machine

```
Python/python        the interpreter (from build-<target>/python)
Python/Lib/...       the CPython 2.7.18 Lib/ tree, verbatim
```

The interpreter finds its library relative to the running binary via the
`PROGDIR:` pseudo-volume (`Modules/getpath.c`, `__AROS__` block), so a
self-contained `Python/` directory works from any volume; `PYTHONHOME`
overrides it as usual.

## Flag rationale (AROS/Makefile.aros)

- `-std=gnu89` — 2.7 predates C99-by-default; gcc >= 14 would otherwise
  reject it; implicit-function-declaration stays a warning (2.7 relies on
  some).
- `-fno-lto` — AROS `collect-aros` in these toolchains does not accept LTO
  here (probed; it errors with `may not be used without -shared`).
- `-fno-builtin` — keeps `&func` probes honest and avoids builtin
  assumptions about the AROS libc.
- `-fwrapv -fno-strict-aliasing` — CPython's usual requirements.
- `-D__CONFIG_ROADSHOW__` — enables the RS_* inline stubs (getaddrinfo
  family) in the x86_64 SDK's `<defines/bsdsocket.h>`.
- `-D_XOPEN_SOURCE` — unlocks `ino_t` and friends in AROS headers
  (`features.h` maps `_XOPEN_SOURCE` to `__USE_XOPEN`).
- `-include sys/cdefs.h` — `__BEGIN_DECLS` for the posixc headers on the
  classic i386 SDK.
