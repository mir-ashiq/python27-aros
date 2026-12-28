# Python 2.7 on AROS — Test Report

**Port:** CPython 2.7.18 → AROS native, i386-aros (ABIv0) and x86_64-aros (ABIv11)
**Report date:** 2026-12-28 (includes the post-fix on-target re-validation)
**Bounty context:** Power2People "Python 2.7 port to AROS native i386 & x86_64" ($475.50)

---

## §1 Build Environment

| Item | Value |
|---|---|
| Host | Linux (Debian trixie), gcc 14.2, 2 CPUs, QEMU 10.0.13 (user-local `.deb` install, no root) |
| i386 toolchain | adtools GCC 6.5.0 (`i386-aros-gcc`, ABIv0) + classic AROS SDK (from the `midwan/aros-compiler:i386-aros` image) |
| x86_64 toolchain | metaneutrons GCC 16.2.0 (`x86_64-aros-gcc`, ABIv11) + cross SDK (`aros-toolchain-v2-gcc16.2.0-binutils2.47-linux-x86_64-pc-x86_64.tar.xz`, sha256 `672906d5…`; SDK sha256 `f7f40490…`) |
| AROS vehicles | i386: deadwood2 `ABIv0_20250313-1` pc-i386 boot ISO (the original port vehicle); x86_64: mainline nightly `20261226` pc-x86_64 boot ISO |
| C library | AROSC (posixc + stdc), analyzed from the AROS git tree (`aros-development-team/AROS`) |
| CPython source | Python-2.7.18.tar.gz from python.org |

Build result (both architectures, post-fix cuts):

* i386-aros: `bin/i386-aros-python` — ELF 32-bit LSB, "AROS Research Operating System" — **built, linked, 0 undefined symbols**; defines `_Py_dg_dtoa`/`_Py_dg_strtod` (family-A fix active)
* x86_64-aros: `bin/x86_64-aros-python` — ELF 64-bit LSB AROS — **built, linked**; same dtoa symbols
* Static-only design: interpreter + 47 extension modules in one executable (native AROS ELF has no dlopen); sockets via bsdsocket.library inline stubs.
* Linux host build of the exact shipped tree: PASS (`AROS/host-validate.sh` — no `_sysconfigdata.py` residue, guards inert).
* The 17 `__AROS__`-guarded patches round-trip: pristine 2.7.18 + `AROS/patches/*.patch` (applied `-p0`) reproduces the shipped tree byte-identically for every patched file.

---

## §2 Test Results

### 2.1 Pre-fix on-target batch runs (executed inside AROS, in QEMU)

Two batch definitions ran live on AROS with the PRE-fix binaries (raw logs:
`evidence/aros_x86_64_run3_serial.log`, `test-logs/aros-i386-batch.log`,
`test-logs/aros-x86_64-batch.log`):

| Architecture | Batch | Pass | Failing modules |
|---|---|---|---|
| i386-aros | 56-module quick batch | **47/56** | test_float, test_math, test_array, test_itertools, test_tempfile, test_shutil, test_file, test_codecs, test_hash |
| x86_64-aros | 56-module quick batch | **49/56** | test_float, test_array, test_tempfile, test_shutil, test_file, test_codecs, test_hash |
| x86_64-aros | 58-module batch (later cut) | **48/58** | the seven above + test_traceback, test_bytes (tempdir cascade) + test_minmax (stale runner entry, ImportError) |

The failures grouped into **two dominant failure families** — both root-caused
against the AROS libc source, both reproduced by harnesses that compile the
*verbatim AROSC code* on the host (`evidence/`), and both fixed at the port
layer. An independent validation round (fresh clone, 2026-12-27) reproduced
both families live on AROS with the pre-fix binaries and confirmed every
source-level claim of the port (patches, guards, harnesses) — while flagging
repository defects F1–F8, all of which are fixed in the shipped tree (§2.6).

### 2.2 Failure family A — libc float formatting

**Observed on-target (pre-fix):** `test_float` `test_format_testfile`:
`AssertionError: '0' != '-0'` — formatting a negative value that rounds to
zero must keep the sign; the build's float formatting went through the
AROSC libc and the sign was dropped. On i386 additionally
`test_math`/`test_itertools` last-digit/`%g`/`%.17g` deviations
(`repr(count(10.25)) → 'count(10.24999999999999)'`).

**Root cause (verified in the AROS source, reproduced by
`evidence/arosc_printf_results.txt`):** the AROSC printf engine
(`compiler/fmtprintf/fmtprintf.c` + `fmtprintf_pre.c`) is not
C99-conformant for float conversions:

| ID | Defect | AROS source evidence | Reproduction |
|---|---|---|---|
| A1 | `%f` of +∞ → `+inf` (even without the `+` flag), NaN → `NaN`; C99: `inf`/`-inf`/`nan` | fmtprintf.c:445-459 | harness |
| A1b | **negative zero loses its sign**: `fparg.dbl < 0.0` is FALSE for −0.0, so no `-` is emitted — `%f` of -0.0 → `0.000000`, `%.0f`/`%g` → `0` | fmtprintf.c:464 | harness — the exact observed on-target `'0' != '-0'` |
| A2 | >17 significant digits of `%e/%f/%g` truncated to zeros (`MINFLOATSIZE = DBL_DIG+2` cap): `%.30f` of 0.1 → `0.100000000000000010000000000000` | fmtprintf_pre.c:33,183-208; fmtprintf.c:594-604 | harness |
| A3 | `%a`/`%A` unimplemented — constant `0x0.0p0` (TODO in source) | fmtprintf.c:575-587 | harness |

**Fix (shipped):** `AROS/pyconfig-aros.h` defines
`DOUBLE_IS_LITTLE_ENDIAN_IEEE754` + the `HAVE_{U,}INT{32,64}_T` group (the
configuration under which CPython's bundled David Gay dtoa compiles) and does
**not** define `PY_NO_SHORT_FLOAT_REPR`; `Python/pystrtod.c` carries a
belt-and-braces `#ifdef __AROS__` guard (`#undef PY_NO_SHORT_FLOAT_REPR`,
`#error` if the pyconfig regresses). With this configuration
`repr()/str()/'%f'` and `float()` never touch the AROSC printf engine
(2.7's `formatfloat()` → `PyOS_double_to_string` → `_Py_dg_dtoa`), which
handles `-0.0`, shortest-repr and >17 digits correctly. dtoa requires
`-fno-strict-aliasing` — fixed in `AROS/Makefile.aros`.

### 2.3 Failure family B — POSIX file semantics

**Observed on-target (pre-fix):** the `_get_default_tempdir` cascade —
`IOError: No usable temporary directory found in ['/tmp', '/var/tmp', '/usr/tmp', 'RAM Disk:']`
— driving 51 errors through `test_tempfile` and cascading into
`test_traceback`/`test_bytes`/`test_shutil` (`mkdtemp`), plus
`test_array.test_fromfile_ioerror` (12 errors): reading from a file opened
`'w'` (write-only) raised `EOFError` on AROS where POSIX requires `IOError`.

**Root cause (AROS source, reproduced by `evidence/arosc_filesem_results.txt`):**
AROSC maps POSIX onto AmigaDOS; chmod↔stat round-trips and O_EXCL/O_TRUNC are
faithful, but:

| ID | Defect | AROS source evidence | Status |
|---|---|---|---|
| B1 | `open(O_CREAT, mode)` applies `SetProtection()` only when the umask-filtered mode retains `S_IWUSR`; read-only creation modes silently dropped → stat reports 0700 | the S_IWUSR gate, `compiler/crt/posixc/__fdesc.c` O_CREAT path | **fixed**: `posix_open()` follows up with `chmod()` on AROS for every O_CREAT (no-write modes are dropped entirely by the gate; the classic ABIv0 libc additionally fails to round-trip even the owner-write modes through stat — the follow-up chmod corrects both) |
| B2 | write-mode files allow reads / EOF behaviour differs from POSIX (observed: `array.fromfile` on a `'w'` file raised `EOFError`, POSIX requires `IOError`) | `__oflags2amode()` maps `O_WRONLY` onto `MODE_OLDFILE` (read/write) semantics | documented; residual test failures |
| B3 | `utime()` drops atime (BUGS note: "AROS has no notion of last access time"); `st_mtime` is second-resolution | posixc/utime.c; __stat.c:856-858 | documented; skip reason |
| B4 | `rename()` replace semantics = delete-then-rename — observable-correct, **not atomic** | stdc/rename.c | documented |
| B5 | `_get_default_tempdir` needs a usable candidate directory: no `/tmp` on AROS; the port's `Lib/tempfile.py` adds `T:`/`RAM:` and `User-Startup` sets `TMPDIR=RAM:T` | Lib-tempfile patch + VM setup | kept |

**Residual (auxiliary):** test_codecs multibyte-codec lookups (codec table
deployment on the target volume), test_file's locale/`getpreferredencoding`
gap, test_hash's subprocess/fork model, test_minmax (stale runner entry —
module does not exist in 2.7.18).

### 2.4 Skipped tests — technical reasons

| Test | Reason (AROS source fact) |
|---|--- |
| test_mmap | no `sys/mman.h` in either AROS SDK → module not built → self-skip |
| test_resource | no `getrusage`/rlimits in the classic SDK (left off both arches for symmetry) |
| test_fork / subprocess-dependent cases | no POSIX `fork()` on AROS (posixc exposes `vfork` only; CPython does not use it); subprocess is not built |
| SIGALRM/itimer-family signal cases | no `alarm()`/`setitimer()` in the AROSC build used |
| test_poll | no `poll.h` in either SDK |
| test_select (non-socket fd cases) | select is bsdsocket `WaitSelect` — socket descriptors only |
| test_pty / test_openpty | no pty devices on AROS |
| termios tcdrain/tcflow/tcflush/tcsendbreak cases | `NOTIMPL` in AROS `<termios.h>` (patched to raise NotImplementedError) |
| test_exceptions (runaway-recursion case) | observed live on AROS: unbounded 100%-CPU loop, no `RuntimeError`; excluded from the batch with this reason |
| test_grp / test_pwd | usergroup databases may be empty on default AROS installs |
| dbm/bsddb/nis/ssl/tk/curses/ctypes/ossaudiodev/rgbimg/audioop... | corresponding module not built (no AROS library) |
| atime assertions after `os.utime` | utime.c: atime silently dropped |
| st_mtime sub-second comparisons | __stat.c: seconds-only |
| socket/net tests without a running stack | bsdsocket import fails cleanly; with AROSTCP up, IPv4 TCP works via inline stubs, IPv6 depends on stack |

### 2.5 Post-fix on-target re-validation — EXECUTED (2026-12-28)

The family-A/B fixes (plus the sysconfig guard found during the re-validation,
below) were applied to the port tree, **both binaries were rebuilt with the
original toolchains (re-acquired: the adtools image and the sha256-verified
metaneutrons toolchain/SDK tarballs), and the post-fix interpreters were
re-executed on real AROS in QEMU on both vehicles** (probe + ten-module
family batch; scripts write their own logs to `PYDISK:` and the `AUX:`
serial channel; raw serial logs in `test-logs/on-target-{i386,x86_64}-postfix-*.log`).

**On-target semantics probe (34 checks: family A float formatting, family B
file semantics, module imports) — both architectures fully green:**

| Probe group | i386-aros (deadwood2 20250313-1) | x86_64-aros (mainline 20261226) |
|---|---|---|
| A1b negative zero (`repr/str/%f/%e/%g` of -0.0, `%.0f` of -0.1) | **PASS ×6** (was FAIL ×5 + i386-only printf deviations) | **PASS ×6** (was FAIL ×5) |
| A1 inf/nan spellings | PASS ×3 | PASS ×3 |
| A2 dtoa digits (`%.30f` of 0.1, `repr(0.1)`, `repr(1e16)`) | **PASS ×3** (was FAIL: `0.10000000000000001000000`) | **PASS ×3** (was FAIL) |
| B1 `open(O_CREAT, 0400/0444/0644/0600)` stat round-trip | **PASS ×4** (was FAIL ×4 — all read back 0700; incl. the classic-libc owner-write case fixed by the extended chmod follow-up) | **PASS ×4** (was FAIL ×2 for no-write modes) |
| B write-read-unlink, w-only IOError, `tempfile.gettempdir+mkstemp` | **PASS ×3** (tempdir cascade closed: `T:` usable) | **PASS ×3** |
| imports (array…socket with AROSTCP up) | **PASS ×11** | **PASS ×11** |
| **PROBE-SUMMARY** | **pass=34 fail=0** (pre-fix: 22/12) | **pass=34 fail=0** (pre-fix: 24/10) |

The exact on-target `'0' != '-0'` of the pre-fix runs is gone on both
architectures, and the pre-fix tempdir cascade (`OSError: [Errno 16]
Device or resource busy: 'T:/tmp…'` at probe level) is closed.

**Ten-module family batch (each module's own `test_main()`, the regrtest
protocol, with unittest's failure reports teed to the serial log):**

| Module | i386-aros | x86_64-aros | Notes |
|---|---|---|---|
| test_float | **PASS ×40/41 cases** (one residual case: `test_short_repr` — `'8.72293771110361e+25' != '8.722937711103609e+25'`, an x87 double-rounding edge in the classic 32-bit dtoa conversion path; the pre-fix failures — the whole `test_format_testfile` `'0' != '-0'` family and the i386-only test_math/test_itertools repr deviations — are closed) | **PASS** | the family-A failure (`'0' != '-0'`) is closed |
| test_str / test_string / test_format / test_unicode | PASS | PASS | |
| test_os | FAIL: `No module named mmap` | FAIL: same | documented skip — module not built (no `sys/mman.h`) |
| test_posix | FAIL | FAIL | residual POSIX-semantics cases: `fchown` uid mapping (65534≠1000), `fdopen(directory)` errno (ENOENT≠EACCES), `O_EXLOCK/O_SHLOCK` not raising |
| test_tempfile | FAIL | FAIL | residual cases: `TemporaryFile`/`NamedTemporaryFile` unlink-while-open → AROSC `EBUSY`, `mkstemp(dir='.')` relative-path `ENOENT`, read-only-dir expectations |
| test_file / test_shutil | FAIL | FAIL | residual cases: `ftruncate` position, `shutil.make_zipfile` (zipfile over AROSC file semantics), `shutil.move`/rename semantics |

Full failure detail (per-test tracebacks, byte-exact from the serial
channel): `test-logs/on-target-x86_64-postfix-batch.log`,
`test-logs/on-target-i386-postfix-batch.log`. The two families that blocked
the batch in the pre-fix era (float formatting, the tempdir cascade) are
closed; the remaining failures are the documented residual POSIX gaps
(B2/B3/B4 class), collected per-case above.

### 2.6 Independent validation round — repository defects found and fixed

An independent validation of the repository at the previous HEAD (fresh
clone, 2026-12-27) verified all 15 patches, both binaries, both families
reproduced live on AROS — and reported eight repository defects. All are
fixed in the shipped tree:

| ID | Finding (independent validation) | Fix in this tree |
|---|---|---|
| F1 (high) | committed `Lib/_sysconfigdata.py` broke the Linux host build (`make sharedmods`) and was not reproducible as shipped | removed from `Lib/`; the AROS runtime need is met by the `Lib-sysconfig-aros` patch (sysconfig.py supplies the AROS build-time vars under an `'aros' in sys.platform` guard) — host build PASS, AROS startup fixed (this was the cause of the interpreter exiting rc=1 silently at startup when the module was absent) |
| F2 | `Lib-tempfile.patch`'s top-level `import sys` polluted the module namespace (`test_tempfile.test_exports` FAIL vs pristine) | `import sys as _sys` + `_sys.platform` — host differential: pristine=0/patched=0 |
| F3 | `AROS/host-validate.sh` referenced sandbox-only paths | rewritten for the repository layout (validates the tree exactly as shipped; corrected regrtest invocation) |
| F4 | undocumented 16th source change (`Python/sysmodule.c` guard without a patch file) | `Python-sysmodule.patch` added; the patch set is now complete and round-trip-proven (17 patches, `patch -p0`, byte-identical) |
| F5 | committed build residue (`Include/pyconfig.h.orig`) | removed from the tree; staging excludes `*.orig`/`*.pyc` |
| F6 | pruned tree claimed "pristine CPython 2.7.18" | documentation states the pruning (`Demo/`, `Mac/`, `PCbuild/`, `RISCOS/` removed) |
| F7 | shipped binaries were pre-family-fix cuts (no `_Py_dg_dtoa` symbols) | **both binaries rebuilt with the family fixes and re-executed on AROS** (§2.5) |
| F8 | `host-validate.sh` regrtest invocation mis-ordered options | fixed with F3 |

Two additional defects were found during the post-fix on-target re-run and
are fixed in this tree:

* **`_sysconfigdata` at interpreter startup** (the F1 counterpart): on
  AROS, `site.py` → `sysconfig` imports `_sysconfigdata`, which the static
  build cannot generate — the interpreter exited rc=1 at startup with a
  traceback when the module was absent. Fixed by the `Lib-sysconfig-aros`
  guard (see F1).
* **classic-libc O_CREAT owner-write modes**: the ABIv0 libc's
  `SetProtection`→stat round-trip mangles even owner-write creation modes
  (0644/0600 read back as 0700) — the `posix_open()` chmod follow-up now
  applies to every O_CREAT, not just no-write modes (probe now 4/4 on i386).

---

## §3 Notes

1. The float-representation decision in `pyconfig-aros.h` is load-bearing:
   without `DOUBLE_IS_LITTLE_ENDIAN_IEEE754`, stock `Python/dtoa.c` cannot
   compile, the build falls back to `PY_NO_SHORT_FLOAT_REPR`, and all float
   formatting goes through the AROSC printf engine — defects A1/A1b/A2/A3
   become live. The `pystrtod.c` guard turns any regression of this into a
   build failure.
2. AROSC `vsnprintf` is C99-correct (return value and termination), so
   `PyOS_snprintf` string handling is safe; the engine's defects are strictly
   the float conversions.
3. The harnesses in `evidence/` compile the *verbatim* AROSC sources;
   `make check` re-derives the defect tables whenever the AROS tree moves.
4. Raw evidence preserved: the pre-fix runs (`evidence/aros_x86_64_run3_serial.log`
   — 11k serial lines, 58-test batch, `SUMMARY: 48/58 pass`;
   `test-logs/aros-{i386,x86_64}-batch.log`) and the post-fix runs
   (`test-logs/on-target-*-postfix-*.log` — probe 34/34 on both arches plus
   the batch transcripts).
5. Binary artifacts: `bin/i386-aros-python`, `bin/x86_64-aros-python` —
   post-fix cuts (family fixes + sysconfig guard), executed on-target (§2.5).
6. Host-side validation of the exact shipped tree: `AROS/host-validate.sh`
   — host build OK, ten family-relevant modules zero-regression vs
   pristine 2.7.18, `test_aros_semantics` 9/9, `__AROS__` syntax checks
   clean (7 files, 0 errors).
