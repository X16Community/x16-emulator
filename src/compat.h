// Commander X16 Emulator
// All rights reserved. License: 2-clause BSD

// <unistd.h>, or stand-ins for what the emulator uses from it under MSVC.

#ifndef COMPAT_H
#define COMPAT_H

#ifdef _MSC_VER

#include <direct.h>
#include <errno.h>
#include <io.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <windows.h>

#ifndef PATH_MAX
#define PATH_MAX _MAX_PATH
#endif

#define F_OK 0
#define access _access
#define getcwd _getcwd
#define chdir _chdir

#define sleep(sec) Sleep((DWORD)((sec) * 1000))
#define usleep(usec) Sleep((DWORD)((usec) / 1000))

#ifndef S_ISDIR
#define S_ISDIR(mode) (((mode) & _S_IFMT) == _S_IFDIR)
#endif
#ifndef S_ISREG
#define S_ISREG(mode) (((mode) & _S_IFMT) == _S_IFREG)
#endif

#else

#include <unistd.h>

#endif

#endif
