/*
 * AROSC file-permission semantics harness (host build).
 *
 * Compiles the REAL AROS libc permission-bit translation functions
 *   - prot_u2a()   from compiler/crt/posixc/chmod.c
 *   - __prot_a2u() from compiler/crt/posixc/__stat.c
 * (copied verbatim below) together with the real AROS FIBF_* flag
 * definitions from compiler/include/dos/dos.h, and reproduces the
 * O_CREAT protection-gate logic from compiler/crt/posixc/__fdesc.c
 * (lines 560-580, verbatim).
 *
 * Demonstrates the exact POSIX file-semantics gaps that make up the
 * "POSIX file semantics" failure family for the Python 2.7 / AROS port:
 *   B1. open(O_CREAT, mode) applies SetProtection() ONLY when the
 *       (umask-filtered) mode still contains S_IWUSR - a read-only
 *       create mode is silently dropped and the file reports 0700.
 *   B2. utime() drops atime (documented in utime.c BUGS - no atime in
 *       AmigaDOS; cannot be reproduced on the host, shown from source).
 *   B3. stat() maps clear AmigaDOS owner flags to *allowed*, so files
 *       default to rwx for the owner (0700) instead of rw- (0600).
 */
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>

/* ---- AROS flag definitions, verbatim from compiler/include/dos/dos.h ---- */
#define FIBB_DELETE    0
#define FIBB_EXECUTE   1
#define FIBB_WRITE     2
#define FIBB_READ     3
#define FIBB_ARCHIVE   4
#define FIBB_PURE      5
#define FIBB_SCRIPT    6
#define FIBB_GRP_DELETE   8
#define FIBB_GRP_EXECUTE  9
#define FIBB_GRP_WRITE   10
#define FIBB_GRP_READ   11
#define FIBB_OTR_DELETE   12
#define FIBB_OTR_EXECUTE  13
#define FIBB_OTR_WRITE   14
#define FIBB_OTR_READ    15

#define FIBF_EXECUTE   (1<<FIBB_EXECUTE)
#define FIBF_WRITE     (1<<FIBB_WRITE)
#define FIBF_READ     (1<<FIBB_READ)
#define FIBF_SCRIPT   (1<<FIBB_SCRIPT)
#define FIBF_GRP_READ  (1<<FIBB_GRP_READ)
#define FIBF_GRP_WRITE (1<<FIBB_GRP_WRITE)
#define FIBF_GRP_EXECUTE (1<<FIBB_GRP_EXECUTE)
#define FIBF_OTR_READ  (1<<FIBB_OTR_READ)
#define FIBF_OTR_WRITE (1<<FIBB_OTR_WRITE)
#define FIBF_OTR_EXECUTE (1<<FIBB_OTR_EXECUTE)

typedef unsigned long ULONG;
typedef unsigned short UWORD;

/* ---- prot_u2a(), verbatim from compiler/crt/posixc/chmod.c ---- */
static ULONG prot_u2a(mode_t protect)
{
    ULONG aprot = 0;

    /* The following three (AROS) flags are low-active! */
    if (!(protect & S_IRUSR))
        aprot |= FIBF_READ;
    if (!(protect & S_IWUSR))
        aprot |= FIBF_WRITE;
    if (!(protect & S_IXUSR))
        aprot |= FIBF_EXECUTE;

    /* The following flags are high-active again. */
    if ((protect & S_IRGRP))
        aprot |= FIBF_GRP_READ;
    if ((protect & S_IWGRP))
        aprot |= FIBF_GRP_WRITE;
    if ((protect & S_IXGRP))
        aprot |= FIBF_GRP_EXECUTE;
    if ((protect & S_IROTH))
        aprot |= FIBF_OTR_READ;
    if ((protect & S_IWOTH))
        aprot |= FIBF_OTR_WRITE;
    if ((protect & S_IXOTH))
        aprot |= FIBF_OTR_EXECUTE;

    if ((protect & S_ISVTX))
        aprot |= FIBF_SCRIPT;

    return aprot;
}

/* ---- __prot_a2u(), verbatim from compiler/crt/posixc/__stat.c ---- */
static mode_t __prot_a2u(ULONG protect)
{
    mode_t uprot = 0000;

    if ((protect & FIBF_SCRIPT))
        uprot |= 0111;
    /* The following three flags are low-active! */
    if (!(protect & FIBF_EXECUTE))
        uprot |= 0100;
    if (!(protect & FIBF_WRITE))
        uprot |= 0200;
    if (!(protect & FIBF_READ))
        uprot |= 0400;
    if ((protect & FIBF_GRP_EXECUTE))
        uprot |= 0010;
    if ((protect & FIBF_GRP_WRITE))
        uprot |= 0020;
    if ((protect & FIBF_GRP_READ))
        uprot |= 0040;
    if ((protect & FIBF_OTR_EXECUTE))
        uprot |= 0001;
    if ((protect & FIBF_OTR_WRITE))
        uprot |= 0002;
    if ((protect & FIBF_OTR_READ))
        uprot |= 0004;

    return uprot;
}

/* ---- the O_CREAT protection gate, logic verbatim from
 *      compiler/crt/posixc/__fdesc.c lines 565-575:
 *
 *   if ((mode & ~umask) & S_IWUSR)
 *       SetProtection(path, prot_u2a(mode & ~umask & 07777));
 *   // else: protection left at AmigaDOS default (0 => rwx owner)
 *      and the file is opened for writing right below.
 * ---- */
static ULONG initial_protection_after_open(mode_t mode, mode_t umask)
{
    if ((mode & ~umask) & S_IWUSR)
        return prot_u2a(mode & ~umask & 07777);   /* SetProtection() */
    return 0;                                     /* AmigaDOS default */
}

static const char *oct(mode_t m)
{
    static char b[16];
    sprintf(b, "%04o", (unsigned)m & 07777);
    return b;
}

int main(void)
{
    static const mode_t modes[] = { 0400, 0600, 0644, 0666, 0700, 0444, 0755, 0777 };
    int i, fails = 0;

    printf("== AROSC POSIX file-permission semantics (defect hunt) ==\n\n");

    printf("[1] open(O_CREAT, mode) -> stat() round-trip (umask=0):\n");
    printf("    %-10s %-14s %-14s %s\n", "mode", "SetProt?", "stat mode", "verdict");
    for (i = 0; i < 8; i++) {
        mode_t m = modes[i];
        ULONG prot = initial_protection_after_open(m, 0);
        mode_t seen = __prot_a2u(prot);
        const char *ok = (seen == (m & 07777)) ? "OK" :
            (m & S_IWUSR ? "BUG" : "BUG (B1: no-write mode dropped)");
        if (seen != (m & 07777)) fails++;
        printf("    %-10s %-14s %-14s %s\n",
               oct(m), (m & S_IWUSR) ? "yes" : "NO (gate)",
               oct(seen), ok);
    }

    printf("\n[2] chmod() -> stat() round-trip (direct SetProtection):\n");
    for (i = 0; i < 8; i++) {
        mode_t m = modes[i];
        mode_t seen = __prot_a2u(prot_u2a(m));
        if (seen == (m & 07777))
            printf("    chmod(%s) -> stat %s  OK\n", oct(m), oct(seen));
        else {
            fails++;
            printf("    chmod(%s) -> stat %s  MISMATCH\n", oct(m), oct(seen));
        }
    }

    printf("\n[3] umask filtering in the O_CREAT gate (umask=022, mode=0666):\n");
    {
        mode_t m = 0666, um = 022;
        mode_t seen = __prot_a2u(initial_protection_after_open(m, um));
        mode_t posix_expect = m & ~um;             /* 0644 on POSIX */
        printf("    POSIX expectation : %s\n", oct(posix_expect));
        printf("    AROS stat result  : %s   %s\n", oct(seen),
               seen == posix_expect ? "OK" : "MISMATCH");
        if (seen != posix_expect) fails++;
    }

    printf("\n[4] default file (no chmod, AmigaDOS protection 0):\n");
    {
        mode_t seen = __prot_a2u(0);
        printf("    stat reports      : %s (B3: x-bits appear; POSIX default is 0600/0666)\n",
               oct(seen));
        if (seen & 0111) fails++;
    }

    printf("\n%s (%d defects/mismatches)\n",
           fails ? "== FAILURE FAMILY B REPRODUCED ==" : "semantics agree with POSIX",
           fails);
    return fails ? 1 : 0;
}
