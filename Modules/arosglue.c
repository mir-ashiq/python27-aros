/* Copyright (C) 2026 mir-ashiq. All rights reserved.
 *
 * AROS-specific code of the python27-aros port. Released under the
 * AROS Public License (APL) 1.1 -- see LICENSE-AROS at the repository
 * root. The CPython-derived portions of this tree remain under the
 * Python Software Foundation license (see LICENSE).
 */
/* AROS glue for the Python 2.7 port ------------------------------------
 * Owns the Amiga-style library bases Python touches (bsdsocket.library)
 * and nothing else. See Modules/aros_glue.h for the contract.
 * Compiled only for AROS targets (AROS/Makefile.aros).
 */

#if defined(__AROS__)

#include <proto/exec.h>              /* OpenLibrary/CloseLibrary           */
#include <proto/bsdsocket.h>         /* socket inline stubs + WaitSelect;
                                        declares: extern struct Library
                                        *SocketBase;                       */

#include "aros_glue.h"

/* The single definition of SocketBase for the whole interpreter.
 * Every translation unit that includes <proto/bsdsocket.h> gets the
 * extern declaration above; its inline stubs all route through this
 * one pointer, so defining it here links every socket user to us. */
struct Library *SocketBase = NULL;

int PyAROS_NetInit(void)
{
    if (SocketBase != NULL)
        return 0;
    /* version 4 = the classic Amiga bsdsocket API revision */
    SocketBase = OpenLibrary((CONST_STRPTR)"bsdsocket.library", 4);
    if (SocketBase == NULL)
        return -1;
    return 0;
}

void PyAROS_NetFini(void)
{
    if (SocketBase != NULL) {
        CloseLibrary(SocketBase);
        SocketBase = NULL;
    }
}

int PyAROS_NetUp(void)
{
    return SocketBase != NULL;
}

#endif /* __AROS__ */
