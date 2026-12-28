/*
 * AROSC printf-engine harness (host build).
 *
 * Compiles the REAL AROS libc formatting engine
 *   (compiler/fmtprintf/fmtprintf_pre.c + compiler/fmtprintf/fmtprintf.c)
 * on the host and compares it against the host's C99-conforming libc
 * printf.  Demonstrates the exact defects that make up the
 * "libc float formatting" failure family for the Python 2.7 / AROS port.
 *
 * The AROS engine is included verbatim; only the AROS build macros
 * (FMTPRINTF_*) and the AmigaDOS bptr header are stubbed for the host.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <limits.h>
#include <math.h>
#include <float.h>
#include <ctype.h>
#include <wchar.h>

/* ---- AROS type stubs (i386-aros / x86_64-aros are LP64/ILP32 hosts) --- */
typedef unsigned short UWORD;
typedef unsigned long  ULONG;
typedef unsigned long long UQUAD;

/* dos/bptr.h stub: BPTR is a long, BADDR strips the tag bit */
#include <dos/bptr.h>

/* Build-flag: the non-static stdc build enables full specifiers */
#define FULL_SPECIFIERS

/* FMTPRINTF macro block copied from compiler/crt/stdc/__vcformat.c lines
   27-51 (verbatim, with the locale hook simplified to a constant ".") */
#define FMTPRINTF_TYPE          char
#define FMTPRINTF_UTYPE         unsigned char
#define FMTPRINTF_WIDE          0
#define FMTPRINTF_MB
#define FMTPRINTF_STR(str)      str
#define FMTPRINTF_STRLEN(str)   strlen(str)
static const char *__stdc_char_decimalpoint = (const char *)".";
#define FMTPRINTF_DECIMALPOINT  __stdc_char_decimalpoint
#define FMTPRINTF_ISDIGIT(c)    isdigit(c)
#define FMTPRINTF_TOLOWER(c)    tolower(c)
#define FMTPRINTF_OUT(c,ctx)  do                            \
                { if((*outc)((unsigned char)(c),data)==EOF) \
                    return outcount;                        \
                  outcount++;                               \
                }while(0)

#include "fmtprintf_pre.c"

/* The engine body is included INSIDE a function, exactly as
   compiler/crt/stdc/__vcformat.c does it (fmtprintf.c declares the
   function-local `outcount` and operates on `args`). */
int __vcformat(void *data, int (*outc)(int, void *),
              const char *format, va_list args)
{
#include "fmtprintf.c"
    return outcount;
}

/* Driver: same outc callback shape as AROSC's __vcformat callers */
static int sink(int c, void *data)
{
    char **p = (char **)data;
    *(*p)++ = (char)c;
    return 1;
}

/* Format through the AROS engine */
static const char *aros_sprintf(const char *fmt, ...)
{
    static char buf[4096];
    char *p = buf;
    va_list ap;
    va_start(ap, fmt);
    __vcformat(&p, sink, fmt, ap);
    va_end(ap);
    *p = '\0';
    return buf;
}

/* Format through the host libc (reference C99 behaviour) */
static const char *libc_sprintf(const char *fmt, ...)
{
    static char buf[4096];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    return buf;
}

int main(void)
{
    int fails = 0;

#define CHECK(fmt, val) do {                                        \
        double _v = (val);                                          \
        const char *a = aros_sprintf(fmt, _v);                      \
        const char *g = libc_sprintf(fmt, _v);                      \
        if (strcmp(a, g) != 0) {                                    \
            fails++;                                                \
            printf("AROS : %-8s %-24s => %s\n", fmt, #val, a);     \
            printf("C99  : %-8s %-24s => %s\n\n", "", "", g);       \
        }                                                           \
    } while (0)

    printf("== AROSC printf engine vs. C99 libc (defect hunt) ==\n\n");

    /* A1: infinities / NaN representation */
    CHECK("%f", 1.0/0.0);
    CHECK("%f", -1.0/0.0);
    CHECK("%f", -(0.0/0.0));

    /* A2: more than 17 significant digits must be exact */
    CHECK("%.30f", 0.1);
    CHECK("%.25f", 3.141592653589793116);
    CHECK("%.22e", 6.02e23);

    /* A3: %a / %A hex-float conversion (TODO in AROS source) */
    CHECK("%a", 1.5);
    CHECK("%A", 255.75);

    /* A4: rounding of ties and %g/%e corner cases */
    CHECK("%.0f", 0.5);
    CHECK("%.0f", 1.5);
    CHECK("%.0f", 2.5);
    CHECK("%.3e", 9.9995);
    CHECK("%.17g", 0.1);
    CHECK("%g", 100000.0);
    CHECK("%g", 1000000.0);
    CHECK("%.10g", 1234567890.0);
    CHECK("%.0g", 0.1);
    CHECK("%#.0f", 1.0);

    /* A5: exponents at the 3-digit boundary */
    CHECK("%e", 1.0e-100);
    CHECK("%e", 1.0e100);
    CHECK("%.2e", 5.0e-320);        /* denormal boundary */

    /* Some plain sanity cases that should pass */
    CHECK("%f", 1.5);
    CHECK("%.2f", 2.675);
    CHECK("%g", 0.1);

    printf("%s (%d mismatches)\n",
           fails ? "== FAILURE FAMILY A REPRODUCED ==" : "engine agrees with libc",
           fails);
    return fails ? 1 : 0;
}
