"""Regression tests for the AROS port of CPython 2.7.

These tests encode the two failure families that were root-caused during
the python27-aros port work (see TEST_REPORT.md in the port repository):

  Family A - libc float formatting:
      repr()/str()/"%f" of floats and float() parsing must be routed
      through Python's bundled David Gay dtoa, never through the AROSC
      printf engine (compiler/fmtprintf/fmtprintf.c), whose float
      conversions are not C99-conformant (%a unimplemented, "+inf"/"NaN"
      spellings, >17 significant digits truncated to zeros).

  Family B - POSIX file semantics:
      open(O_CREAT, mode) must apply `mode` faithfully - AROSC's open()
      applies the creation mode only when the umask-filtered mode still
      contains the owner-write bit (the gate in
      compiler/crt/posixc/__fdesc.c), so read-only creation modes would
      be silently dropped and os.stat() would report the AmigaDOS default
      (0700).  Modules/posixmodule.c works around this on AROS by
      following up with chmod().

The tests are platform-independent and run green on POSIX hosts (where
the underlying libc is conformant), proving that the guards do not
change behaviour elsewhere; on AROS they fail loudly if either family
regresses (e.g. someone re-enables PY_NO_SHORT_FLOAT_REPR or drops the
posix_open() chmod follow-up).
"""

import math
import os
import stat
import sys
import unittest
from test import test_support

TESTFN = test_support.TESTFN


class FloatFormattingTests(unittest.TestCase):
    """Family A: every float round-trip must be exact and C99-shaped."""

    def test_repr_shortest_roundtrip(self):
        for x in (0.1, 0.2, 0.3, 1.1, 1e16, 1e308, 1e-308,
                  5e-324,  # denormal
                  ):
            self.assertEqual(float(repr(x)), x)
            self.assertEqual(float(unicode(x)), x)

    def test_high_precision_fixed_formatting(self):
        # AROSC prints 0.100000000000000010000000000000 (17 significant
        # digits, then zeros); the dtoa path must give the exact digits.
        self.assertEqual('%.30f' % 0.1,
                         '0.100000000000000005551115123126')
        self.assertEqual('%.25f' % 3.1415926535897931159979635,
                         '3.1415926535897931159979635')

    def test_high_precision_scientific_formatting(self):
        self.assertEqual('%.22e' % 6.02e23,
                         '6.0199999999999999580570e+23')

    def test_inf_nan_spellings(self):
        # AROSC prints "+inf" for +infinity (even without '+') and
        # "NaN"; Python's own spellings must be "inf" and "nan".
        inf = 1e400 * 1e400  # not float('inf': parsing is tested below
        self.assertEqual(repr(inf), 'inf')
        self.assertEqual(repr(-inf), '-inf')
        self.assertEqual(str(inf), 'inf')
        self.assertEqual('%f' % inf, 'inf')
        self.assertEqual('%f' % -inf, '-inf')
        self.assertEqual('%g' % inf, 'inf')

    def test_float_parsing(self):
        for s, v in [('inf', float('inf')), ('INF', float('inf')),
                     ('-inf', -float('inf')), ('Infinity', float('inf')),
                     ('1e-324', 0.0), ('1e309', float('inf')),
                     ('1.1', 1.1), ('.5', 0.5), ('5.', 5.0)]:
            self.assertEqual(float(s), v, s)
        self.assertTrue(math.isnan(float('nan')))
        # correctly-rounded parse (AROSC strtod is a big-integer
        # implementation; keep it honest):
        self.assertEqual(float('1.0000000000000000000000001'), 1.0)


class PosixFileSemanticsTests(unittest.TestCase):
    """Family B: creation modes and stat() must round-trip."""

    def setUp(self):
        self.fname = TESTFN
        self._saved_umask = None
        if hasattr(os, 'umask') and sys.platform != 'win32':
            self._saved_umask = os.umask(0)

    def tearDown(self):
        if self._saved_umask is not None:
            os.umask(self._saved_umask)
        if os.path.exists(self.fname):
            try:
                os.chmod(self.fname, 0777)
            except OSError:
                pass
            os.unlink(self.fname)

    def test_open_ocreat_mode_roundtrip(self):
        # AROSC's open() drops the creation mode when it lacks the
        # owner-write bit (the S_IWUSR gate in __fdesc.c) - the
        # posix_open() follow-up chmod() in this port restores it.
        # umask is cleared in setUp() so the expectation is exact on
        # every platform.
        for mode in (0600, 0400, 0444, 0644, 0666):
            if os.path.exists(self.fname):
                os.chmod(self.fname, 0777)
                os.unlink(self.fname)
            fd = os.open(self.fname, os.O_CREAT | os.O_RDWR, mode)
            os.close(fd)
            self.assertEqual(stat.S_IMODE(os.stat(self.fname).st_mode),
                             mode)

    def test_chmod_roundtrip(self):
        for mode in (0600, 0400, 0444, 0644, 0666, 0700):
            if os.path.exists(self.fname):
                os.chmod(self.fname, 0777)
                os.unlink(self.fname)
            fd = os.open(self.fname, os.O_CREAT | os.O_RDWR, 0600)
            os.close(fd)
            os.chmod(self.fname, mode)
            got = stat.S_IMODE(os.stat(self.fname).st_mode)
            self.assertEqual(got, mode)
            os.chmod(self.fname, 0777)

    def test_rename_replaces_existing_target(self):
        # AROSC rename() implements POSIX replace semantics through
        # delete-then-rename (non-atomic but observable-correct).
        data = 'nobody expects the spanish inquisition'
        with open(self.fname, 'w') as f:
            f.write(data)
        victim = self.fname + '.victim'
        with open(victim, 'w') as f:
            f.write('x' * 32)
        try:
            os.rename(self.fname, victim)
            with open(victim) as f:
                self.assertEqual(f.read(), data)
            self.assertFalse(os.path.exists(self.fname))
        finally:
            for p in (self.fname, victim):
                if os.path.exists(p):
                    os.unlink(p)

    def test_remove_open_file(self):
        # POSIX allows unlinking an open file (last-close semantics).
        with open(self.fname, 'w') as f:
            f.write('tmp')
            if sys.platform != 'win32':
                os.unlink(self.fname)
                self.assertFalse(os.path.exists(self.fname))
        if os.path.exists(self.fname):
            os.unlink(self.fname)


def test_main():
    test_support.run_unittest(
        FloatFormattingTests,
        PosixFileSemanticsTests,
    )


if __name__ == '__main__':
    test_main()
