/* host stub of AROS dos/bptr.h for the printf-engine harness */
#ifndef STUB_BPTR_H
#define STUB_BPTR_H
typedef long BPTR;
typedef unsigned char *UBYTEP;
#define BADDR(x) ((UBYTEP)((x) & ~1))
#endif
