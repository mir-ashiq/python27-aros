/* Copyright (C) 2026 mir-ashiq. All rights reserved.
 *
 * AROS-specific code of the python27-aros port. Released under the
 * AROS Public License (APL) 1.1 -- see LICENSE-AROS at the repository
 * root. The CPython-derived portions of this tree remain under the
 * Python Software Foundation license (see LICENSE).
 */
/* config-aros.c -- static module table for the AROS port of Python 2.7.18
 *
 * This is the AROS equivalent of the Modules/config.c that makesetup
 * generates from Modules/Setup on hosted platforms. The AROS build is
 * 100% static (no dlopen on native AROS ELF), so the complete built-in
 * module list is frozen here and mirrored by AROS/Setup.aros.
 *
 * Keep this table and AROS/Setup.aros in sync.
 */

#include "Python.h"

#ifdef __cplusplus
extern "C" {
#endif

/* --- core modules, compiled as part of the interpreter ------------ */
extern void PyMarshal_Init(void);
extern void initimp(void);
extern void initgc(void);
extern void init_ast(void);
extern void _PyWarnings_Init(void);

/* --- static extension modules (mirrors AROS/Setup.aros) ----------- */
extern void initposix(void);
extern void initerrno(void);
extern void initsignal(void);
extern void inittime(void);
extern void initpwd(void);
extern void initgrp(void);
extern void init_sre(void);
extern void init_codecs(void);
extern void init_symtable(void);
extern void init_weakref(void);
extern void initzipimport(void);
extern void initarray(void);
extern void init_struct(void);
extern void init_collections(void);
extern void inititertools(void);
extern void initoperator(void);
extern void initstrop(void);
extern void initcPickle(void);
extern void initcStringIO(void);
extern void init_random(void);
extern void init_bisect(void);
extern void init_heapq(void);
extern void init_functools(void);
extern void initdatetime(void);
extern void initbinascii(void);
extern void initunicodedata(void);
extern void init_io(void);
extern void initmath(void);
extern void initcmath(void);
extern void init_csv(void);
extern void init_json(void);
extern void initparser(void);
extern void init_lsprof(void);
extern void init_testcapi(void);
extern void init_md5(void);
extern void init_sha(void);
extern void init_sha256(void);
extern void init_sha512(void);
extern void initselect(void);
extern void init_socket(void);
extern void initfcntl(void);
extern void inittermios(void);
extern void initthread(void);
extern void initzlib(void);
extern void initaros(void);

struct _inittab _PyImport_Inittab[] = {

    /* These entries are here for sys.builtin_module_names */
    {"__main__", NULL},
    {"__builtin__", NULL},
    {"sys", NULL},
    {"exceptions", NULL},

    /* marshal lives in marshal.c */
    {"marshal", PyMarshal_Init},

    /* imp lives in import.c */
    {"imp", initimp},

    /* _ast lives in Python/Python-ast.c */
    {"_ast", init_ast},

    /* gc lives in gcmodule.c */
    {"gc", initgc},

    /* _warnings lives in _warnings.c */
    {"_warnings", _PyWarnings_Init},

    /* --- static extension modules ---------------------------------- */
    {"posix", initposix},
    {"errno", initerrno},
    {"signal", initsignal},
    {"time", inittime},
    {"pwd", initpwd},
    {"grp", initgrp},
    {"_sre", init_sre},
    {"_codecs", init_codecs},
    {"_symtable", init_symtable},
    {"_weakref", init_weakref},
    {"zipimport", initzipimport},
    {"array", initarray},
    {"_struct", init_struct},
    {"_collections", init_collections},
    {"itertools", inititertools},
    {"operator", initoperator},
    {"strop", initstrop},
    {"cPickle", initcPickle},
    {"cStringIO", initcStringIO},
    {"_random", init_random},
    {"_bisect", init_bisect},
    {"_heapq", init_heapq},
    {"_functools", init_functools},
    {"datetime", initdatetime},
    {"binascii", initbinascii},
    {"unicodedata", initunicodedata},
    {"_io", init_io},
    {"math", initmath},
    {"cmath", initcmath},
    {"_csv", init_csv},
    {"_json", init_json},
    {"parser", initparser},
    {"_lsprof", init_lsprof},
    {"_testcapi", init_testcapi},
    {"_md5", init_md5},
    {"_sha", init_sha},
    {"_sha256", init_sha256},
    {"_sha512", init_sha512},
    {"select", initselect},
    {"_socket", init_socket},
    {"fcntl", initfcntl},
    {"termios", inittermios},
    {"thread", initthread},
    {"zlib", initzlib},
    {"aros", initaros},

    /* Sentinel */
    {0, 0}
};

#ifdef __cplusplus
}
#endif
