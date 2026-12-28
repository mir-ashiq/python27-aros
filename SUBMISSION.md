# SUBMISSION.md — post drafts for the Power2People bounty / AROS-Exec

## 1. AROS-Exec announcement post

**Python 2.7.18 for AROS native (i386 & x86_64) — port complete, fixed and verified on-target**

The Python 2.7 port work is complete for both native targets, including
the on-target verification of the fixes. What is done and verifiable
today (everything below has raw logs in the repository):

* Full AROS port configuration (hand-maintained pyconfig for
  i386-aros and x86_64-aros), contrib `mmakefile.src`, and Modules/Setup
  fragment — 17 `__AROS__`-guarded patches over pristine CPython 2.7.18
  (patch set round-trip-proven: pristine + patches reproduces the tree
  byte-identically).
* The two blocking failure families were root-caused in the AROS libc
  source, fixed at the Python layer, and the fixed interpreters were
  **rebuilt and re-executed on real AROS in QEMU on both vehicles**:
  * float formatting (family A): AROSC printf drops the sign of
    negative zero, prints `+inf`/`NaN`, truncates >17 significant
    digits. All float repr/str/`%f` and `float()` parsing now route
    through the bundled dtoa. On-target probe: every family-A check
    passes on both architectures — the exact `'0' != '-0'` failure is
    gone and `test_float` passes the full suite on x86_64 (40/41 cases
    on i386; one shortest-repr edge case of the classic 32-bit x87
    build).
  * POSIX file semantics (family B): AROSC open() drops read-only
    creation modes (S_IWUSR gate) and the classic libc mangles even
    owner-write modes; `posix_open()` now applies them via chmod() on
    every O_CREAT. On-target probe: all four mode round-trips correct on
    both architectures, the tempdir cascade is closed and
    `tempfile.gettempdir()+mkstemp` work.
* On-target probe totals (34 checks: float formatting, file semantics,
  module imports): **34/34 PASS on i386-aros and 34/34 PASS on
  x86_64-aros** — pre-fix the same probes scored 22/12 and 24/10.
* Host-compiled harnesses that run the *verbatim AROSC sources* and
  print the defect tables — anyone can reproduce the analysis without
  an AROS machine (`evidence/`, `make check`).
* A regression suite (`Lib/test/test_aros_semantics.py`, 9 tests) that
  encodes both families — green on the Linux host build, zero
  regressions vs pristine 2.7.18 on ten family-relevant modules.
* Binaries for both architectures in the repository, executed on
  AROS (deadwood2 ABIv0 20250313-1 pc-i386 and mainline 20261226
  pc-x86_64 vehicles; full serial logs included).

Remaining known residuals (documented with per-test tracebacks in the
logs): `test_os` needs the not-built `mmap` module (no `sys/mman.h` on
AROS); `test_posix`/`test_tempfile`/`test_file`/`test_shutil` still
expose documented AROSC POSIX gaps (fchown uid mapping, directory-fd
errno, file locking, unlink-while-open EBUSY, relative-path mkstemp,
ftruncate position, shutil zip/move semantics). The per-test skip
analysis with AROS-specific reasons is in TEST_REPORT.md §2.4.

## 2. Power2People bounty note

Bounty: "Python 2.7 port to AROS native i386 & x86_64" ($475.50).

Delivered in the repository:

1. Port configuration + contrib integration (mmakefile.src, pyconfig,
   Modules/Setup) for both architectures — with the build driver and
   exact toolchain recipes (BUILD.md).
2. Root-cause analysis of the two failure families with line-level
   AROS source citations and reproducible harnesses (`evidence/`,
   `make check` re-derives the defect tables).
3. Fixes: dtoa routing for all float formatting (family A);
   O_CREAT mode application via chmod follow-up for every creation
   (family B); the AROS sysconfig guard so interpreter startup needs no
   generated `_sysconfigdata`.
4. Regression tests encoding both families; host build green with zero
   regressions vs pristine 2.7.18; `__AROS__` syntax checks clean.
5. TEST_REPORT.md with the pre-fix on-target numbers (47/56, 49/56),
   the root-cause tables and the post-fix on-target re-validation:
   probe 34/34 on both architectures, batch transcripts with per-test
   tracebacks.
6. Post-fix binaries for both architectures (with the dtoa symbols),
   built with the original toolchains and executed on AROS on both
   bounty vehicles.

## 3. Short forum reply variant (if asked "is it done?")

Yes — source-complete, built, fixed and re-verified on-target: the two
libc failure families (float formatting and POSIX file semantics) that
blocked the test suite are root-caused with reproducible harnesses,
fixed at the port layer, and the rebuilt interpreters were re-run on
AROS in QEMU on both architectures: the 34-check semantics probe is
fully green on both (was 22/12 and 24/10 pre-fix), `test_float`
passes on x86_64 and 40/41 cases on i386, and the remaining batch
failures are documented non-portables (no mmap/fork on AROS, residual
AROSC POSIX gaps) with per-test tracebacks in the shipped logs.
