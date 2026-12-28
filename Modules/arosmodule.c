/* Copyright (C) 2026 mir-ashiq. All rights reserved.
 *
 * AROS-specific code of the python27-aros port. Released under the
 * AROS Public License (APL) 1.1 -- see LICENSE-AROS at the repository
 * root. The CPython-derived portions of this tree remain under the
 * Python Software Foundation license (see LICENSE).
 */
/* arosmodule.c -- Python 2.7 'aros' module --------------------------------
 *
 * A thin, dependency-free module exposing AROS environment facts that the
 * port's test-suite and users need:
 *
 *   aros.version()      -> AROS version string (from the exec library base)
 *   aros.library(name)   -> is <name> currently open? (bool)
 *   aros.socket_library -> True if bsdsocket.library is available
 *   aros.arch           -> 'i386' or 'x86_64'
 *   aros.abiversion     -> 0 or 11
 *
 * Importing `aros` also triggers PyAROS_NetInit() so that simply importing
 * it makes the socket layer usable.
 */

#include "Python.h"
#include "aros_glue.h"

#if defined(__AROS__)

#include <proto/exec.h>
#include <exec/execbase.h>            /* SysBase for version info           */

static PyObject *aros_version(PyObject *self, PyObject *noargs)
{
    char buf[64];
    /* exec.library's library node carries the AROS version */
    snprintf(buf, sizeof(buf), "AROS %d.%d",
             (int)SysBase->LibNode.lib_Version,
             (int)SysBase->LibNode.lib_Revision);
    return PyString_FromString(buf);
}

static PyObject *aros_library(PyObject *self, PyObject *args)
{
    char *name;
    struct Library *base;

    if (!PyArg_ParseTuple(args, "s:library", &name))
        return NULL;
    base = OpenLibrary((CONST_STRPTR)name, 0);
    if (base != NULL) {
        CloseLibrary(base);
        Py_RETURN_TRUE;
    }
    Py_RETURN_FALSE;
}

static PyObject *aros_socket_library(PyObject *self, PyObject *noargs)
{
    if (PyAROS_NetInit() == 0)
        Py_RETURN_TRUE;
    Py_RETURN_FALSE;
}

static PyObject *aros_get_arch(PyObject *self, PyObject *noargs)
{
#if defined(__i386__)
    return PyString_FromString("i386");
#elif defined(__x86_64__)
    return PyString_FromString("x86_64");
#else
    return PyString_FromString("unknown");
#endif
}

static PyObject *aros_get_abi(PyObject *self, PyObject *noargs)
{
#if defined(__i386__)
    return PyInt_FromLong(0);
#else
    return PyInt_FromLong(11);
#endif
}

static PyMethodDef aros_methods[] = {
    {"version",        aros_version,        METH_NOARGS,
     "Return the AROS version string."},
    {"library",         aros_library,       METH_VARARGS,
     "library(name) -> bool: True if the named Amiga library can be opened."},
    {"socket_library",  aros_socket_library, METH_NOARGS,
     "socket_library() -> bool: True if bsdsocket.library is open/able."},
    {NULL, NULL, 0, NULL}
};

PyDoc_STRVAR(aros_doc,
"AROS-specific integration module for the Python 2.7 port.\n\n"
"Provides AROS version and library availability information.\n");

void initaros(void)
{
    PyObject *m;

    /* make the socket stack usable the moment we exist */
    (void)PyAROS_NetInit();

    m = Py_InitModule3("aros", aros_methods, aros_doc);
    if (m == NULL)
        return;

    PyModule_AddStringConstant(m, "arch",
#if defined(__i386__)
        "i386"
#elif defined(__x86_64__)
        "x86_64"
#else
        "unknown"
#endif
        );
    PyModule_AddIntConstant(m, "abiversion",
#if defined(__i386__)
        0
#else
        11
#endif
        );
    PyModule_AddStringConstant(m, "platform", "aros");
}

#endif /* __AROS__ */
