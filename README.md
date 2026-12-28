# Python 2.7.18 for native AROS — i386 (ABIv0) + x86_64 (ABIv11)

A port of CPython 2.7.18 to **native AROS**, built for both bounty
architectures with real AROS cross toolchains, **executed on real AROS
in QEMU on both architectures**, and — after the two libc failure
families were root-caused and fixed — **re-executed on real AROS with
the post-fix binaries** (see `test-logs/` and `TEST_REPORT.md`).

Built binaries (in `bin/`):

| Target | Toolchain | Binary |
|---|---|---|
| i386-aros (ABIv0) | adtools GCC 6.5.0 | `bin/i386-aros-python` — `ELF 32-bit LSB … version 1 (AROS Research Operating System)` |
| x86_64-aros (ABIv11) | metaneutrons GCC 16.2.0 | `bin/x86_64-aros-python` — `ELF 64-bit LSB … (AROS …)` |

Both shipped binaries are **post-fix cuts**: they define `_Py_dg_dtoa`
/ `_Py_dg_strtod` (the bundled David Gay dtoa — family-A fix) and the
`posix_open()` chmod follow-up (family-B fix).

## Quick facts

- **Static-only build**: native AROS ELF has no dlopen, so the
  interpreter + 47 extension modules are one executable
  (`AROS/Setup.aros` is the module list, frozen in
  `Modules/config-aros.c`).
- **Sockets work**: bsdsocket.library is driven through its inline-stub
  model with a single interpreter-owned `SocketBase`
  (`Modules/arosglue.c`), opened at startup — no stub-library auto-open
  crash, clean ImportError when no network stack runs. RoadShow RS_*
  resolver API (`getaddrinfo`, `getnameinfo`, `inet_pton/ntop`) enabled
  on the modern SDK; classic i386 SDK uses CPython's getaddrinfo
  emulation.
- **No autoconf**: `AROS/pyconfig-aros.h` is hand-written and every
  HAVE_* is backed by compile/link probes against the real SDKs
  (`AROS/port-notes.md` documents the evidence).
- **Float formatting never touches the libc printf**: the pyconfig
  enables the bundled dtoa (`DOUBLE_IS_LITTLE_ENDIAN_IEEE754`) and
  `Python/pystrtod.c` fails the build (`#error`) if that ever regresses
  (AROSC's printf drops `-0.0`'s sign, prints `+inf`, truncates >17
  significant digits — root-caused and reproduced in `evidence/`).
- **Amiga-style install**: `Python/python` + `Python/Lib/` on any
  volume — getpath resolves via `PROGDIR:` (`PYTHONHOME` overridable).
- **Inert on hosted platforms**: the 17 source patches are `__AROS__`
  guarded (or additive new files); the same tree still builds a working
  Linux python (verified with Debian gcc 14.2, zero test regressions
  vs pristine 2.7.18 — `AROS/host-validate.sh`).

## Layout

```
(this repository = CPython 2.7.18 tree + the applied port overlay)
AROS/                    the port overlay
  pyconfig-aros.h        pyconfig for both arches (probe-derived)
  Setup.aros             static module list
  Makefile.aros          build description (no configure)
  host-validate.sh       host-side validation of the whole port
  patches/*.patch        17 unified diffs vs pristine 2.7.18
  BUILD.md               how to build (both toolchains, exact recipes)
  port-notes.md          probe methodology + findings
  TEST_REPORT.md         build evidence + skip analysis + fixes
  autorun.py             runtime verification batch
evidence/                AROSC defect harnesses (verbatim libc sources)
mmakefile.src             AROS contrib integration
bin/i386-aros-python      the built i386 interpreter
bin/x86_64-aros-python    the built x86_64 interpreter
test-logs/                build logs, probe logs, QEMU serial evidence
```

`AROS/patches/` — the 17 diffs vs pristine 2.7.18 (apply with
`patch -p0`, in any order): `Include-osdefs`, `Lib-posixpath`,
`Lib-tempfile`, `Lib-test-aros-semantics` (new file),
`Lib-sysconfig-aros`, `Modules-getpath`, `Modules-main`,
`Modules-posixmodule`, `Modules-posixmodule-chmod`,
`Modules-selectmodule`, `Modules-socketmodule`, `Modules-termios`,
`Modules-timemodule`, `Python-pystrtod-aros`, `Python-pythonrun`,
`Python-random`, `Python-sysmodule`.

## Build

See `AROS/BUILD.md`. Short version with any AROS cross toolchain:

```sh
make -f AROS/Makefile.aros TARGET=x86_64-aros \
     AROS_CC=<path>/x86_64-aros-gcc AROS_SDK=<sdk-root> \
     AROS_SYSROOT=<sdk-root> \
     ZLIB_LIB=<sdk>/lib/libz.static.a
```

## Runtime status — read this

Both binaries have been executed on real AROS under QEMU
(remastered Live-CD ISOs, `AUX:` serial + vvfat `PYDISK:` log volumes —
all raw logs in `test-logs/`):

- **Pre-fix binaries** (float formatting and POSIX file semantics still
  routed through the AROSC libc): x86_64 49/56, i386 47/56 module
  batches; the two failure families root-caused, reproduced by the
  `evidence/` harnesses and fixed at the port layer.
- **Post-fix binaries** (this tree, family fixes + the sysconfig guard):
  the on-target semantics probe is **34/34 green on both architectures**
  (family A: negative zero, dtoa digits, inf/nan spellings; family B:
  O_CREAT modes, tempfile machinery). The ten-module family batch:
  x86_64 **5/10** and i386 **4/10** with `test_float` passing on x86_64
  and 40/41 cases passing on i386 (one residual shortest-repr edge case
  of the classic 32-bit x87 build) — the exact pre-fix `'0' != '-0'`
  on-target failure is gone. The remaining batch failures are the
  documented non-portables (`mmap` not built; residual POSIX-semantics
  cases with per-test tracebacks in the logs) — full table in
  `TEST_REPORT.md` §2.5.

The per-test skip analysis for `Lib/test/` with AROS-specific reasons
is in `TEST_REPORT.md`. `AROS/host-validate.sh` reproduces the
host-side half in minutes (host build, differential tests, the
`test_aros_semantics` regression suite, `__AROS__` syntax checks).

## Thanks / prior art

The live Python 3.13.5 AROS port in `aros-development-team/contrib`
(`development/python/`) independently corroborates the module
exclusion philosophy (no fork-dependent modules, static-only); this
repo's `mmakefile.src` is modelled on that one.

## Licensing

The CPython-derived code in this tree is under the Python Software
Foundation license (see `LICENSE`), unchanged. The AROS-specific code
of the port -- `Modules/arosglue.c`, `Modules/aros_glue.h`,
`Modules/arosmodule.c`, `Modules/config-aros.c`, the `AROS/` build
files, and `mmakefile.src` -- is released under the AROS Public
License (APL) 1.1 (see `LICENSE-AROS`), as required by the
Power2People bounty terms.
