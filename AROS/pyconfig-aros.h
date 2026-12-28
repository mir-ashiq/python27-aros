/* Copyright (C) 2026 mir-ashiq. All rights reserved.
 *
 * AROS-specific code of the python27-aros port. Released under the
 * AROS Public License (APL) 1.1 -- see LICENSE-AROS at the repository
 * root. The CPython-derived portions of this tree remain under the
 * Python Software Foundation license (see LICENSE).
 */
#ifndef PYCONFIG_AROS_H
#define PYCONFIG_AROS_H
/*
 * Python 2.7.18 for AROS -- hand-written pyconfig for the AROS port.
 * Targets: i386-aros (ABIv0) and x86_64-aros (ABIv11).
 *
 * Every HAVE_* value below is backed by compile/link probes performed with
 * the real AROS cross toolchains against the real AROS SDK headers and
 * static libraries (probe logs: AROS/port-notes.md).
 *
 * AROS model summary (probe-verified):
 *  - posixc static C library: sigaction, waitpid, system, popen, execv*,
 *    gettimeofday, tzset/tzname, opendir/readdir, getpwuid/getpwnam,
 *    getgrgid/getgrnam, fcntl+flock, termios, resource limits, usleep,
 *    sched_yield, environ, realpath, uname, pathconf, sysconf.
 *  - bsdsocket.library via inline stubs (SocketBase global): socket/bind/
 *    listen/accept/connect/send/recv/shutdown/setsockopt, gethostbyname,
 *    gethostbyaddr, inet_aton, inet_ntoa, IoctlSocket, CloseSocket,
 *    WaitSelect (select()).
 *  - NOT on AROS: fork, chroot, setgroups/initgroups, fpathconf, confstr,
 *    makedev, cuserid, clearenv, poll(), mmap, syslog(), h_errno.
 *  - getaddrinfo/getnameinfo/inet_pton/inet_ntop ARE available on AROS
 *    through the RS_* reentrant inline stubs of bsdsocket.library (mapped
 *    to their plain names by <defines/bsdsocket.h>).  IPv6 structs and
 *    constants exist in the SDK headers; runtime IPv6 depends on the
 *    network stack actually running.
 *
 * This file is copied to Include/pyconfig.h by AROS/build-aros.sh.
 * The stock configure path is NOT used for AROS builds.
 */

/* ---------------------------------------------------------------- */
/* Architecture                                                      */
/* ---------------------------------------------------------------- */
#if defined(__AROS__) && defined(__i386__)
#  define SIZEOF_SHORT        2
#  define SIZEOF_INT          4
#  define SIZEOF_LONG         4
#  define SIZEOF_LONG_LONG    8
#  define SIZEOF_VOID_P       4
#  define SIZEOF_FLOAT        4
#  define SIZEOF_DOUBLE       8
#  define SIZEOF_LONG_DOUBLE  12
#  define SIZEOF_FPOS_T       4
#  define SIZEOF_OFF_T       4
#  define SIZEOF_SIZE_T       4
#  define SIZEOF_PID_T        4
#  define SIZEOF_TIME_T       4
#  define SIZEOF_UINTPTR_T    4
#  define SIZEOF_PTHREAD_T    4
#  define SIZEOF_WCHAR_T      2
#  define WORD_BIT            32
#elif defined(__AROS__) && defined(__x86_64__)
#  define SIZEOF_SHORT        2
#  define SIZEOF_INT          4
#  define SIZEOF_LONG         8
#  define SIZEOF_LONG_LONG    8
#  define SIZEOF_VOID_P       8
#  define SIZEOF_FLOAT        4
#  define SIZEOF_DOUBLE       8
#  define SIZEOF_LONG_DOUBLE  16
#  define SIZEOF_FPOS_T       8
#  define SIZEOF_OFF_T       8
#  define SIZEOF_SIZE_T       8
#  define SIZEOF_PID_T        4
#  define SIZEOF_TIME_T       8
#  define SIZEOF_UINTPTR_T    8
#  define SIZEOF_PTHREAD_T    8
#  define SIZEOF_WCHAR_T      4
#  define WORD_BIT            64
#else
#  error "pyconfig-aros.h: build with an AROS cross compiler (i386-aros-gcc / x86_64-aros-gcc)"
#endif

/* ---------------------------------------------------------------- */
/* Float representation (failure family A fix)                       */
/*                                                                  */
/* i386-aros and x86_64-aros are little-endian IEEE-754 hosts, so the
 * bundled David Gay dtoa (Python/dtoa.c) compiles with IEEE_8087 and
 * provides repr()/str()/"%f" formatting and float() parsing without
 * touching the AROSC printf engine.  The engine (compiler/fmtprintf/
 * fmtprintf.c in the AROS tree) drops the sign of negative zero
 * (fparg.dbl < 0.0 is FALSE for -0.0 -- observed on-target as
 * test_float's "0" != "-0"), prints "+inf"/"NaN" without the '+'
 * flag, leaves %a unimplemented ("0x0.0p0") and truncates more than
 * 17 significant digits of %e/%f/%g to zeros.  All of this is
 * reproduced by the harnesses in the port repository (evidence/).
 * Do NOT define PY_NO_SHORT_FLOAT_REPR on AROS: the libc-fallback
 * path (_PyOS_ascii_formatd -> PyOS_snprintf) would hit exactly the
 * defects above.  Python/pystrtod.c carries a belt-and-braces guard
 * (#error when DOUBLE_IS_LITTLE_ENDIAN_IEEE754 is missing, plus an
 * #undef of PY_NO_SHORT_FLOAT_REPR under __AROS__).
 * dtoa.c also requires -fno-strict-aliasing (union punning), which
 * AROS/Makefile.aros passes.                                     */
#define DOUBLE_IS_LITTLE_ENDIAN_IEEE754 1
/* #undef DOUBLE_IS_BIG_ENDIAN_IEEE754 */
/* #undef DOUBLE_IS_ARM_MIXED_ENDIAN_IEEE754 */
/* Exact-width types for dtoa.c (ULong/Long are typedef'd from these in
 * Include/pyport.h; AROSC stdint.h provides the C99 types). */
#define HAVE_INT32_T          1
#define HAVE_UINT32_T         1
#define HAVE_INT64_T          1
#define HAVE_UINT64_T         1

#define Py_UNICODE_SIZE     2

/* ---------------------------------------------------------------- */
/* Identification                                                    */
/* ---------------------------------------------------------------- */
#define PLATFORM              "aros"
#define COMPILER              "[AROS GCC]"
#define STDC_HEADERS          1
#define Py_USING_UNICODE     1
#define HAVE_LONG_LONG      1
#define PY_UNICODE_TYPE      unsigned short
#define HAVE_PROTOTYPES       1
#define HAVE_STDARG_PROTOTYPES 1
#define HAVE_STRINGIZE        1
#define WITH_THREAD           1     /* AROS libpthread.a: verified complete */
/* #undef Py_DEBUG */

/* ---------------------------------------------------------------- */
/* Headers present in the AROS SDK                                   */
/* ---------------------------------------------------------------- */
/* #undef HAVE_ALLOCA_H */
#define HAVE_ASSERT_H         1
#define HAVE_CTYPE_H          1
#define HAVE_DIRENT_H         1
#define HAVE_ERRNO_H          1
#define HAVE_FCNTL_H          1
#define HAVE_FLOAT_H          1
#define HAVE_GRP_H            1
#define HAVE_INTTYPES_H       1
#define HAVE_LANGINFO_H       1
#define HAVE_LIMITS_H         1
#define HAVE_LOCALE_H         1
#define HAVE_PWD_H            1
#define HAVE_SIGNAL_H         1
#define HAVE_STDINT_H         1
#define HAVE_STDLIB_H         1
#define HAVE_STRING_H         1
/* #undef HAVE_STRINGS_H */
#define HAVE_SYS_FILE_H       1     /* flock()                             */
#define HAVE_SYS_PARAM_H      1
#define HAVE_SYS_RESOURCE_H   1
#define HAVE_SYS_SELECT_H     1
#define HAVE_SYS_STAT_H       1
#define HAVE_SYS_IOCTL_H     1     /* FIONBIO, SIOCATMARK */
#define HAVE_SYS_TIMES_H     1
#define HAVE_SYS_TIME_H       1
#define HAVE_SYS_TYPES_H      1
/* #undef HAVE_SYS_UTIME_H */
#define HAVE_SYS_UTSNAME_H    1
#define HAVE_TIME_H          1
#define TIME_WITH_SYS_TIME  1     /* struct tm lives in time.h, not sys/time.h */
#define HAVE_SYS_WAIT_H       1
#define HAVE_TERMIOS_H        1
#define HAVE_UNISTD_H         1
#define HAVE_UTIME_H          1
#define HAVE_WCHAR_H          1

/* ---------------------------------------------------------------- */
/* Memory / strings / math                                           */
/* ---------------------------------------------------------------- */
#define HAVE_MEMCPY           1
#define HAVE_MEMMOVE          1
#define HAVE_BCOPY            1
#define HAVE_ALLOCA           1
#define HAVE_BASENAME         1
#define HAVE_STRCASECMP       1
#define HAVE_STRNCASECMP      1
#define HAVE_STRDUP           1
#define HAVE_STRERROR         1
#define HAVE_STRTOL           1
#define HAVE_STRTOUL          1
#define HAVE_STRTOLL          1
#define HAVE_STRTOULL         1
#define HAVE_SNPRINTF         1
#define HAVE_DECL_SNPRINTF    1
#define HAVE_STRFTIME         1
#define HAVE_STRPTIME         1
#define HAVE_DECL_ISINF       1
#define HAVE_DECL_ISNAN       1
#define HAVE_DECL_ISFINITE    1
#define HAVE_ISINF            1
#define HAVE_ISNAN            1
#define HAVE_ISFINITE         1
#define HAVE_INFINITY         1
#define HAVE_NAN              1
#define HAVE_HYPOT            1
#define HAVE_COPYSIGN         1
#define HAVE_ROUND            1
#define HAVE_SIGNBIT          1
/* #undef HAVE_LOG1P */
/* #undef HAVE_ACOSH */
/* #undef HAVE_ASINH */
/* #undef HAVE_ATANH */
/* #undef HAVE_ERF */

/* ---------------------------------------------------------------- */
/* Signals / return conventions                                      */
/* ---------------------------------------------------------------- */
#define RETSIGTYPE            void
#define RETSIGVAL             0
#define HAVE_LC_MESSAGES      1

/* ---------------------------------------------------------------- */
/* POSIX functions -- every 1 below verified in the AROS SDK         */
/* ---------------------------------------------------------------- */
/* #undef HAVE_ALARM */   /* AROS posixc has no alarm() */
#define HAVE_ASCTIME          1
#define HAVE_ACCESS           1
#define HAVE_CHDIR            1
#define HAVE_CHMOD            1
#define HAVE_CHOWN            1
#define HAVE_CLOCK            1
#define HAVE_CTIME            1
#define HAVE_DUP              1
#define HAVE_DUP2             1
#define HAVE_EXECV            1
#define HAVE_FCHDIR           1
#define HAVE_FCHMOD           1
#define HAVE_FCHOWN           1
#define HAVE_FDOPEN           1
/* #undef HAVE_FPATHCONF */
/* #undef HAVE_FORK */
#define HAVE_FSEEKO           1
#define HAVE_FSTAT            1
#define HAVE_FSYNC            1
#define HAVE_FTIME            1
#define HAVE_FTRUNCATE        1
#define HAVE_GETCWD           1
#define HAVE_GETEGID          1
#define HAVE_GETEUID          1
#define HAVE_GETGID           1
/* #undef HAVE_GETGROUPS */
#define HAVE_GETHOSTBYADDR    1
#define HAVE_GETHOSTBYNAME    1
#define HAVE_GETHOSTNAME      1
#define HAVE_GETLOGIN         1
#define HAVE_GETPAGESIZE      1
#define HAVE_GETPEERNAME      1
#define HAVE_GETPID           1
#define HAVE_GETPPID          1
#define HAVE_GETSOCKNAME      1
#define HAVE_GETSOCKOPT       1
#define HAVE_GETTIMEOFDAY     1
#define HAVE_GETUID           1
#define HAVE_KILL             1
/* #undef HAVE_LCHOWN */  /* AROS posixc has no lchown() */
#define HAVE_LINK             1
#define HAVE_LOCALECONV       1
#define HAVE_LOCALTIME_R      1
#define HAVE_GMTIME_R         1
/* #undef HAVE_LOCKF */
#define HAVE_LONG_FILENAMES   1
#define HAVE_LSTAT            1
#define HAVE_MKDIR            1
/* #undef HAVE_MKFIFO */
/* #undef HAVE_MKNOD */
#define HAVE_MKTIME           1
/* #undef HAVE_MMAP */
/* #undef HAVE_NICE */
#define HAVE_OPEN             1
#define HAVE_PATHCONF         1
/* #undef HAVE_PAUSE */
#define HAVE_PIPE             1
#define HAVE_POPEN            1
#define HAVE_PUTENV           1
#define HAVE_READLINK         1
#define HAVE_REALPATH         1
#define HAVE_RMDIR            1
#define HAVE_SELECT           1     /* bsdsocket WaitSelect, see glue       */
#define HAVE_SETENV           1
/* #undef HAVE_SETGID */
/* #undef HAVE_SETUID */
#define HAVE_SETVBUF          1
#define HAVE_SIGACTION        1
/* #undef HAVE_SIGALTSTACK */
#define HAVE_SIGEMPTYSET      1
#define HAVE_SIGPENDING       1
#define HAVE_SIGPROCMASK      1
/* #undef HAVE_SIGWAIT */
#define HAVE_SOCKLEN_T        1
#define HAVE_STAT             1
#define HAVE_SYMLINK          1
#define HAVE_SYSCONF          1
#define HAVE_SYSTEM           1
#define HAVE_TCGETATTR        1
#define HAVE_TCSETATTR        1
#define HAVE_TEMPNAM          1
#define HAVE_TIMES            1
#define HAVE_TMPFILE          1
#define HAVE_TMPNAM           1
#define HAVE_TRUNCATE         1
#define HAVE_UMASK            1
#define HAVE_UNAME            1
#define HAVE_UNSETENV         1
#define HAVE_UTIME            1
#define HAVE_UTIMES           1
#define HAVE_WAITPID          1
/* #undef HAVE_WAIT3 */
/* #undef HAVE_WAIT4 */
#define HAVE_WNOHANG          1

/* struct stat fields (all verified present on AROS) */
#define HAVE_ST_BLKSIZE       1
#define HAVE_ST_BLOCKS        1
#define HAVE_ST_RDEV          1
#define HAVE_ST_DEV           1
#define HAVE_ST_INO           1
#define HAVE_ST_NLINK         1
#define HAVE_ST_UID           1
#define HAVE_ST_GID           1
#define HAVE_ST_ATIME         1
#define HAVE_ST_MTIME         1
#define HAVE_ST_CTIME         1
#define HAVE_SSIZE_T          1

/* time */
#define HAVE_TM_ZONE          1
#define HAVE_STRUCT_TM_TM_ZONE 1
#define HAVE_TZNAME           1
/* #undef HAVE_TIMEZONE */
/* #undef HAVE_ALTZONE */
#define HAVE_SETLOCALE        1
/* #undef HAVE_TIMEGM */

/* pwd/grp (posixc usergroup support is present) */
#define HAVE_ENDPWENT          1
#define HAVE_GETGRENT          1
#define HAVE_GETGRGID          1
#define HAVE_GETGRNAM          1
#define HAVE_GETPWENT          1
#define HAVE_GETPWNAM          1
#define HAVE_GETPWUID          1
/* #undef HAVE_INITGROUPS */

/* ---------------------------------------------------------------- */
/* Sockets -- bsdsocket.library inline stubs                          */
/* ---------------------------------------------------------------- */
#define HAVE_SOCKET           1
#define HAVE_BIND             1
#define HAVE_LISTEN           1
#define HAVE_ACCEPT           1
#define HAVE_CONNECT          1
#define HAVE_SEND             1
#define HAVE_SENDTO           1
#define HAVE_RECV             1
#define HAVE_RECVFROM         1
#define HAVE_SHUTDOWN         1
#define HAVE_SETSOCKOPT       1
/* #undef HAVE_GETHOSTBYNAME_R */
/* #undef HAVE_GETHOSTBYADDR_R */
/* #undef HAVE_H_ERRNO */
#define HAVE_INET_ADDR        1
#define HAVE_INET_ATON        1
#define HAVE_INET_NTOA        1
#define HAVE_INET_PTON        1     /* via RS_inet_pton inline stub */
#define HAVE_INET_NTOP        1     /* via RS_inet_ntop inline stub */
#define HAVE_GETADDRINFO      1     /* via RS_getaddrinfo inline stub */
#define HAVE_GETNAMEINFO      1     /* via RS_getnameinfo inline stub */
#define HAVE_GAI_STRERROR     1     /* via RS_gai_strerror inline stub */
#define HAVE_ADDRINFO         1     /* struct addrinfo in AROS netdb.h */
#define HAVE_SOCKADDR_STORAGE 1     /* sys/_sockaddr_storage.h */
/* #undef HAVE_SOCKADDR_SA_LEN */
/* #undef SUPPORT_IPV6 */
/* #undef HAVE_AF_UNIX */
#define HAVE_CLOSESOCKET      1
#define HAVE_IOCTLSOCKET      1     /* IoctlSocket()                        */
#define HAVE_FIONBIO          1
#define HAVE_FIONREAD         1
#define HAVE_NETDB_H           1
#define HAVE_NETINET_IN_H     1
#define HAVE_ARPA_INET_H      1
#define HAVE_NETINET_TCP_H    1
#define HAVE_BSDSOCKET        1     /* our own marker used by the glue      */

/* ---------------------------------------------------------------- */
/* Threads (AROS libpthread.a, probe-verified complete)               */
/* ---------------------------------------------------------------- */
#define HAVE_PTHREAD          1
/* #undef HAVE_PTHREAD_SIGMASK */
/* #undef HAVE_PTHREAD_ATFORK */
#define HAVE_USLEEP           1
#define HAVE_SCHED_YIELD      1

/* ---------------------------------------------------------------- */
/* Dynamic loading: OFF (static build only on AROS)                   */
/* ---------------------------------------------------------------- */
/* #undef HAVE_DYNAMIC_LOADING */
/* #undef HAVE_LIBDL */
/* #undef HAVE_DLOPEN */

/* ---------------------------------------------------------------- */
/* Library & misc                                                     */
/* ---------------------------------------------------------------- */
#define HAVE_LIBM              1
#define HAVE_ZLIB              1
#define HAVE_REGCOMP           1
#define HAVE_FNMATCH_H         1
#define HAVE_FNMATCH           1
#define HAVE_GETOPT            1
/* #undef HAVE_GETSUBOPT */
#define HAVE_DIRFD             1
/* #undef HAVE_DEVICE_NAMES */
/* #undef HAVE_CUSERID */
/* #undef HAVE_CONFSTR */
/* #undef HAVE_CHROOT */

/* 2.7 core formatting macros */
#define PY_FORMAT_LONG_LONG   "ll"
#define PY_FORMAT_SIZE_T      "z"
#define PY_SSIZE_T_MAX        ((Py_ssize_t)(((size_t)-1)>>1))
#define PY_SSIZE_T_MIN        (-PY_SSIZE_T_MAX-1)

/* ------------------------------------------------------------------ */
/* SDK-generation differences between the two reference toolchains:   */
/*  - x86_64 SDK (current upstream master) has langinfo.h,             */
/*    netinet/tcp.h, sockaddr_storage and struct rusage.               */
/*  - the classic i386 ABIv0 SDK predates those additions.             */
/* The #undefs must come AFTER the #defines above to take effect.     */
/* ------------------------------------------------------------------ */
#if defined(__i386__)
#undef HAVE_LANGINFO_H
#undef HAVE_NETINET_TCP_H
#undef HAVE_SOCKADDR_STORAGE
#undef HAVE_SYS_RESOURCE_H
#undef HAVE_TZNAME        /* i386 SDK time.h declares no tzname variables;
                              struct tm has tm_zone/tm_gmtoff instead      */
#undef HAVE_GETADDRINFO   /* classic SDK has no RS_getaddrinfo inline stubs;
                              socketmodule uses Python's fake_getaddrinfo
                              (gethostbyname-based) instead                  */
#undef HAVE_GETNAMEINFO
#undef HAVE_GAI_STRERROR
#undef HAVE_INET_PTON
#undef HAVE_INET_NTOP
#undef HAVE_FTIME         /* not exported by the classic posixc library      */
#endif

#endif /* PYCONFIG_AROS_H */
